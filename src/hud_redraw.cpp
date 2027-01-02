#include "pch.h"
#include "con_vars.h"
#include "font.h"
#include "health_bars.h"
#include "match_recorder.h"
#include "scoreboard.h"
#include "top_bar.h"
#include "dllmain.h"
#include "hud_redraw.h"
#include "snabbmakaroner.h"
#include "sprite.h"
#include "weapon_icons.h"

void ReinitializeFonts() {
    font_general.InitText();
    font_health_bar.InitText();
    font_round_timer.InitText();
    font_team_score.InitText();
    font_team_names.InitText();
    reinitialize_fonts = false;

    CONPRINTF("Fonts initialized \r\n");
}

bool reinitialize_fonts = true;
auto HookHudRedraw(float frame_time, int arg) -> int {
    if (sprites != nullptr && sprite_count > 0 && sprites[0].sprite_handle == 0) {
        InitializeSprites();
    }

    EnsureWeaponIconsLoaded();

    if (reinitialize_fonts) {
        ReinitializeFonts();
    }

    // Draw the client HUD first so the sniper scope does not cover the overlay.
    const int result = CLIENT.HUD_Redraw(frame_time, arg);

    MatchRecorder::SyncRecordState();

    if (ConVars::GetConVarFloat("draw_topbar") == 1.F) {
        TopBar::Draw();
    }

    if (ConVars::GetConVarFloat("draw_healthbars") == 1.F) {
        HealthBars::Draw();
    }

    if (ConVars::GetConVarFloat("draw_half_scoreboard") == 1.F) {
        Scoreboard::DrawHalf();
    }

    if (ConVars::GetConVarFloat("draw_total_scoreboard") == 1.F) {
        Scoreboard::DrawTotal();
    }

    if (ConVars::GetConVarFloat("draw_half_clutch") == 1.F) {
        Scoreboard::DrawHalfClutch();
    }

    if (ConVars::GetConVarFloat("draw_total_clutch") == 1.F) {
        Scoreboard::DrawTotalClutch();
    }

    if (ConVars::GetConVarFloat("draw_half_weapons") == 1.F) {
        Scoreboard::DrawHalfWeapons();
    }

    if (ConVars::GetConVarFloat("draw_total_weapons") == 1.F) {
        Scoreboard::DrawTotalWeapons();
    }

    if (ConVars::GetConVarFloat("draw_half_dominance") == 1.F) {
        Scoreboard::DrawHalfDominance();
    }

    if (ConVars::GetConVarFloat("draw_total_dominance") == 1.F) {
        Scoreboard::DrawTotalDominance();
    }

    return result;
}
