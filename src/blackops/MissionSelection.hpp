#pragma once
#include "game/layouts/GameState.hpp"
#include <algorithm>

namespace gameplay {
// US XBE mission selector: eight mission IDs per difficulty, 32-byte unlock records.
struct MissionUnlock {
    std::uint8_t Enabled;
    blackout::Padding<31> Unknown;
};
struct MissionSelection {
    static constexpr unsigned MissionCount = 8;
    static constexpr unsigned BlackOpsDifficulty = 3;
    static constexpr blackout::GPointer<std::uint8_t> MissionIDs{0x288648};
    static constexpr blackout::GPointer<MissionUnlock> Unlocks{0x2D0D9E};
    static constexpr std::uint32_t StartMission = 0x124CF0;
    static constexpr std::uint32_t LoadWeapon = 0x1F3CC0;
    static constexpr std::uint32_t AfterDifficultySelection = 0x124F22;
    static constexpr std::uint32_t AfterLoadoutSelection = 0x1EE21F;
    static bool available(const retail::Game& game) {
        for (unsigned i = 0; i < MissionCount; ++i)
            if (MissionIDs[i] == game.Level) return Unlocks[BlackOpsDifficulty * MissionCount + i].Enabled == 1;
        return false;
    }
};
struct MenuRequest {
    static const blackout::GPointer<blackout::GPointer<MenuRequest>> Current;
    blackout::Padding<0x3820> Unknown;
    char TargetPage[32];
    blackout::Padding<0x3884 - 0x3840> BeforeRequest;
    std::uint32_t Requested;
    void openOptions() {
        constexpr char page[] = "OptionsMenuXbox";
        std::ranges::copy(page, TargetPage);
        Requested = 1;
    }
};
inline constexpr blackout::GPointer<blackout::GPointer<MenuRequest>> MenuRequest::Current{0x2D199C};
static_assert(sizeof(MissionUnlock) == 32);
static_assert(offsetof(MenuRequest, TargetPage) == 0x3820 && offsetof(MenuRequest, Requested) == 0x3884);
}
