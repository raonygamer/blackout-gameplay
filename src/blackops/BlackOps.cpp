#include "Features.hpp"
#include <blackout/ModAPI.hpp>
#include "mods/services/Providers.hpp"
#include "game/layout.h"
#include <filesystem>
#include <fstream>
namespace kernel { uint8_t* g_base; }
using namespace kernel;
using namespace layout;
namespace {
constexpr uint32_t kDifficulty = 0x2014C;
constexpr uint32_t kBlackOps = 3;
constexpr uint32_t kMissionLevel = 0x2020C;
constexpr uint32_t kStartSelectedMission = 0x124CF0;
bool s_Pending = false;
bool s_Rifle = true;

// The retail mission selector checks this same per-difficulty, per-mission unlock byte.
bool MissionAvailable(uint32_t game) {
    for (uint32_t i = 0; i < 8; ++i)
        if (G<uint8_t>(0x288648 + i) == G<uint8_t>(game + kMissionLevel))
            return G<uint8_t>(0x2D0D9E + (i + kBlackOps * 8) * 32) == 1;
    return false;
}
}

// Called by SelectedDifficulty after it records the choice. Only defer a launch the game would accept.
blackout::GuestFunction s_StartMission;
void StartMission(X86Context* cpu, uint8_t* base) {
    auto& ctx = *cpu;
    uint32_t game = R32(kGame);
    if (R32(ctx.esp) == 0x124F22 && game && R32(game + kDifficulty) == kBlackOps && MissionAvailable(game)) {

        s_Pending = true;
        uint32_t ui = R32(kUi);
        std::strcpy(static_cast<char*>(HostPtr(ui + kTargetPage)), "OptionsMenuXbox");
        W32(ui + kPageAsked, 1);
        Return(ctx, ctx.eax, 0);
        return;
    }
    s_StartMission(cpu, base);
}

// The loader resolves the level resource immediately after it sets its M16A2 loadout flag.
// Clear that flag before both weapon preloading and the player's starting inventory read it.
blackout::GuestFunction s_LoadWeapon;
void LoadWeapon(X86Context* cpu, uint8_t* base) {
    auto& ctx = *cpu;
    if (R32(ctx.esp) == 0x1EE21F && !s_Rifle && R32(R32(kGame) + kDifficulty) == kBlackOps)
        G<uint8_t>(R32(kWorld) + 0x5CB1) = 0;
    s_LoadWeapon(cpu, base);
}


namespace {
std::filesystem::path s_Preference;
const mods::BlackOpsMenu s_Menu{[] { return std::exchange(s_Pending, false); }, [] { return s_Rifle; },
    [] { s_Rifle = !s_Rifle; std::ofstream(s_Preference) << int(s_Rifle); }};
}
bool RegisterBlackOps(const blackout::ModAPI* api, const char* directory) {
    kernel::g_base = api->GuestBase;
    s_Preference = std::filesystem::u8path(directory) / "m16a2.txt";
    int enabled = 1;
    if (std::ifstream(s_Preference) >> enabled) s_Rifle = enabled != 0;
    return api->RegisterHook(api->Owner, 0x124cf0, StartMission, &s_StartMission) &&
           api->RegisterHook(api->Owner, 0x1f3cc0, LoadWeapon, &s_LoadWeapon) &&
           api->PublishService(api->Owner, "mission.blackops.1", &s_Menu);
}
