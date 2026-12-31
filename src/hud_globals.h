#pragma once

#include "textures.h"

// globals related to what is shown on the hud
// updated from usermessages or commands
struct HudGlobals {
    int round_time;
    int team_scores[2]; // NOLINT(modernize-avoid-c-arrays)
    char *clan_names[2]; // NOLINT(modernize-avoid-c-arrays)
    int clan_scores[2]; // NOLINT(modernize-avoid-c-arrays)
    bool bomb_planted;
    HudTexture timer_icon;
    HudTexture team1_flag;
    HudTexture team2_flag;
};
