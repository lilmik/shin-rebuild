#pragma once

#include "game_rules.hpp"
#include "level_runtime.hpp"
#include <limits>

namespace shin {

enum class CheatForm { Rooster, Cockroach };

// The existing pickup, projectile, companion and ability score paths all
// award one point at a time. Change the rule without replaying past points.
inline bool set_cheat_life_interval(int points) {
    if (points != 5 && points != 20 && points != 50 && points != 100) return false;
    extra_life_score_interval = points;
    return true;
}

inline bool can_grant_cheat_weapons(const LevelRuntime& level) {
    return level.player_control_available();
}

inline bool grant_cheat_weapons(LevelRuntime& level) {
    if (!can_grant_cheat_weapons(level)) return false;
    // The six attack summons (including Shiro), ball and water bomb are
    // contiguous. Leave the following attack latch and collectibles alone.
    for (unsigned offset = 0xc8; offset <= 0xe4; offset += 4) {
        if (level.player.at(offset) > std::numeric_limits<int>::max() - 3) return false;
    }
    for (unsigned offset = 0xc8; offset <= 0xe4; offset += 4)
        level.player.at(offset) += 3;
    return true;
}

inline bool can_transform_cheat_player(const LevelRuntime& level) {
    // The third and fourth levels use FlyingStageMotion and BoosterMotion
    // from their first tick, even while the initial pose still reads idle.
    if (level.stage_index() == 2 || level.stage_index() == 3 ||
        !level.player_control_available()) return false;
    const int state = level.player.at(0x5c);
    // Exclude damage, scripted poses and death transitions.
    return (state >= 0 && state <= 2) || (state >= 5 && state <= 17) || state == 94;
}

inline bool transform_cheat_player(LevelRuntime& level, CheatForm form) {
    if (!can_transform_cheat_player(level)) return false;
    // Dispatch the same transformation pickups as Level1Objects. This keeps
    // the animation tables, pose counters and movement rules in one place.
    game::EntityPayload pickup;
    switch (form) {
    case CheatForm::Rooster:   pickup.kind = 0x52; break;
    case CheatForm::Cockroach: pickup.kind = 0x56; break;
    default: return false;
    }
    game::respond_player_object(level.player, pickup, level);
    return pickup.state == 2;
}

} // namespace shin
