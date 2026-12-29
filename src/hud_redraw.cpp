#include "pch.h"
#include "CConVars.h"
#include "CFont.h"
#include "CHealthBars.h"
#include "CScoreboard.h"
#include "CTopBar.h"
#include "dllmain.h"
#include "hud_redraw.h"
#include "snabbmakaroner.h"
#include "sprite.h"

CTopBar *topbar = new CTopBar();
CHealthBars *healthbars = new CHealthBars();
CScoreboard *scoreboard = new CScoreboard();

void ReinitializeFonts() {
    g_fontGeneral.InitText();
    g_fontHealthBar.InitText();
    g_fontRoundTimer.InitText();
    g_fontTeamScore.InitText();
    g_fontTeamNames.InitText();
    g_bReinitializeFonts = false;

    CONPRINTF("Fonts initialized \r\n");
}

bool g_bReinitializeFonts = true;
auto Hook_HUD_Redraw(float flArg, int iArg) -> int {
    if (g_Sprites != nullptr && g_iSpriteCount > 0 && g_Sprites[0].hspr == 0) {
        InitializeSprites();
    }

    if (g_bReinitializeFonts) {
        ReinitializeFonts();
    }

    // Draw the client HUD first so the sniper scope does not cover the overlay.
    const int result = CLIENT.HUD_Redraw(flArg, iArg);

    CScoreboard::SyncRecordState();

    if (CConVars::getConVarFloat("draw_topbar") == 1.F) {
        CTopBar::Draw();
    }

    if (CConVars::getConVarFloat("draw_healthbars") == 1.F) {
        CHealthBars::Draw();
    }

    if (CConVars::getConVarFloat("draw_half_scoreboard") == 1.F) {
        CScoreboard::DrawHalf();
    }

    if (CConVars::getConVarFloat("draw_total_scoreboard") == 1.F) {
        CScoreboard::DrawTotal();
    }

    if (CConVars::getConVarFloat("draw_half_clutch") == 1.F) {
        CScoreboard::DrawHalfClutch();
    }

    if (CConVars::getConVarFloat("draw_total_clutch") == 1.F) {
        CScoreboard::DrawTotalClutch();
    }

    return result;
}
