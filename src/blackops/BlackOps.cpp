#include "BlackOps.hpp"
#include "MissionSelection.hpp"
#include "mods/services/Providers.hpp"
#include "cpu/x86_context.h"
#include <fstream>
#include <utility>

namespace gameplay {
BlackOps BlackOps::s_Instance;

void BlackOps::startMission(X86Context& cpu, std::uint8_t* base) {
    auto game = *retail::Game::Current;
    blackout::GPointer<std::uint32_t> returnAddress(cpu.esp);
    if (*returnAddress == MissionSelection::AfterDifficultySelection && game &&
        game->Difficulty == MissionSelection::BlackOpsDifficulty && MissionSelection::available(*game)) {
        if (auto menu = *MenuRequest::Current) {
            m_Pending = true;
            menu->openOptions();
            cpu.esp += sizeof(std::uint32_t);
            return;
        }
    }
    m_StartMission(&cpu, base);
}

void BlackOps::loadWeapon(X86Context& cpu, std::uint8_t* base) {
    blackout::GPointer<std::uint32_t> returnAddress(cpu.esp);
    if (*returnAddress == MissionSelection::AfterLoadoutSelection && !m_Rifle) {
        auto game = *retail::Game::Current;
        auto world = *retail::World::Current;
        if (game && world && game->Difficulty == MissionSelection::BlackOpsDifficulty) world->M16A2Enabled = 0;
    }
    m_LoadWeapon(&cpu, base);
}

void BlackOps::toggle() {
    m_Rifle = !m_Rifle;
    std::ofstream(m_Preference) << int(m_Rifle);
}

bool BlackOps::publish(const blackout::ModAPI& api, const char* directory) {
    if (!blackout::BindGuestMemory(api)) return false;
    auto& self = s_Instance;
    self.m_Preference = std::filesystem::u8path(directory) / "m16a2.txt";
    int enabled;
    if (std::ifstream(self.m_Preference) >> enabled) self.m_Rifle = enabled != 0;
    static constexpr mods::BlackOpsMenu s_Menu{
        [] { return std::exchange(s_Instance.m_Pending, false); },
        [] { return s_Instance.m_Rifle; },
        [] { s_Instance.toggle(); }
    };
    return api.registerHook(MissionSelection::StartMission,
               [](X86Context* cpu, std::uint8_t* base) { s_Instance.startMission(*cpu, base); }, &self.m_StartMission) &&
           api.registerHook(MissionSelection::LoadWeapon,
               [](X86Context* cpu, std::uint8_t* base) { s_Instance.loadWeapon(*cpu, base); }, &self.m_LoadWeapon) &&
           api.publishService("mission.blackops.1", &s_Menu);
}
}
