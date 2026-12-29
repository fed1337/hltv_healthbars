#include "pch.h"
#include "CConVars.h"
#include "CFont.h"
#include "CHelpers.h"
#include "CScoreboard.h"
#include "Drawing.h"
#include "MatchRecorder.h"
#include "dllmain.h"
#include "hud_vidinit.h"
#include "snabbmakaroner.h"
#include "striptags.h"

scoreboard_entry_s g_ScoreboardData[SCOREBOARD_MAX_INDEX + 1];
scoreboard_bank_s g_ScoreboardBanked[SCOREBOARD_MAX_INDEX + 1];

static int g_scoreboardMatchReset = 0;

namespace {

    struct score_row_s {
        int slot;
        char name[64];
        int frags;
        int headshots;
        int deaths;
        int ping;
    };

    int compare_by_frags(const void *a, const void *b) {
        const auto *ra = static_cast<const score_row_s *>(a);
        const auto *rb = static_cast<const score_row_s *>(b);
        if (ra->frags != rb->frags) {
            return rb->frags - ra->frags;
        }
        if (ra->deaths != rb->deaths) {
            return ra->deaths - rb->deaths;
        }
        return ra->slot - rb->slot;
    }

    const int kHalfRows = 5;
    const int kHalfCols = 6;
    const int kNickColW = 300;
    const int kStatColW = 80;

    int half_player_side(int index) {
        char *model = CHelpers::szGetPlayerModel(index);
        if (model != nullptr && model[0] != 0) {
            int team = CHelpers::iGetTeam(model);
            if (team == 1 || team == 2) {
                return team;
            }
        }

        int teamId = g_ScoreboardData[index].teamId;
        if (teamId == 1) {
            return 1;
        }
        if (teamId == 2) {
            return 2;
        }
        return 0;
    }

    int half_overlay_slot(int side) {
        int team1Side = MatchRecorder::GetTeam1Side();
        int matchTeam = (team1Side == side) ? 1 : 2;
        if (MatchRecorder::IsOverlaySwapped()) {
            matchTeam = 3 - matchTeam;
        }
        return matchTeam;
    }

    void half_side_color(int side, int *r, int *g, int *b) {
        if (side == 2) {
            *r = 4;
            *g = 24;
            *b = 168;
        } else {
            *r = 168;
            *g = 24;
            *b = 4;
        }
    }

    void half_fill_rect(int x, int y, int w, int h, int r, int g, int b, int a) {
        fillrgba(static_cast<GLfloat>(x), static_cast<GLfloat>(y), w, h, r, g, b, a);
    }

    void half_hline(int x, int y, int w) { half_fill_rect(x, y, w, 1, 255, 255, 255, 255); }

    void half_vline(int x, int y, int h) { half_fill_rect(x, y, 1, h, 255, 255, 255, 255); }

    void half_draw_inner_grid(int x, int y, int rowH, int tableW) {
        int colX[kHalfCols + 1];
        colX[0] = x;
        colX[1] = x + kNickColW;
        for (int i = 2; i <= kHalfCols; i++) {
            colX[i] = colX[1] + ((i - 1) * kStatColW);
        }

        int tableH = rowH * (kHalfRows + 1);
        for (int r = 1; r <= kHalfRows; r++) {
            half_hline(x, y + (r * rowH), tableW);
        }
        for (int c = 1; c < kHalfCols; c++) {
            half_vline(colX[c], y, tableH);
        }
    }

    void half_print_stat(int rightX, int y, char *text) {
        g_fontGeneral.Print(rightX, y, 255, 255, 255, 255, FL_RIGHT | FL_CENTER_Y, 0, text);
    }

    void draw_half_team(int x, int y, char *teamTitle, score_row_s *rows, int rowCount, int side, int rowH) {
        int titleR = 255;
        int titleG = 255;
        int titleB = 255;
        int rowR = 168;
        int rowG = 24;
        int rowB = 4;
        int yOffset = static_cast<int>(CConVars::getConVarFloat("healthbar_font_yoffset"));
        half_side_color(side, &titleR, &titleG, &titleB);
        rowR = titleR;
        rowG = titleG;
        rowB = titleB;

        g_fontGeneral.Print(x, y + (rowH / 2) + yOffset, titleR, titleG, titleB, 255, FL_CENTER_Y, 0, teamTitle);
        y += rowH;

        int tableW = kNickColW + (5 * kStatColW);
        int textY = y + (rowH / 2) + yOffset;
        g_fontGeneral.Print(x + 6, textY, 255, 255, 255, 255, FL_CENTER_Y, 0, (char *) "NICK");
        half_print_stat(x + kNickColW + kStatColW - 6, textY, (char *) "FRAGS");
        half_print_stat(x + kNickColW + (2 * kStatColW) - 6, textY, (char *) "HS");
        half_print_stat(x + kNickColW + (3 * kStatColW) - 6, textY, (char *) "HS%%");
        half_print_stat(x + kNickColW + (4 * kStatColW) - 6, textY, (char *) "DEATH");
        half_print_stat(x + kNickColW + (5 * kStatColW) - 6, textY, (char *) "PING");

        for (int i = 0; i < kHalfRows; i++) {
            int rowY = y + ((i + 1) * rowH);
            half_fill_rect(x, rowY, tableW, rowH, rowR, rowG, rowB, 192);
            if (i >= rowCount) {
                continue;
            }

            score_row_s *row = &rows[i];
            int hsPercent = 0;
            if (row->frags > 0) {
                hsPercent = (row->headshots * 100) / row->frags;
            }

            char buf[32];
            int rowTextY = rowY + (rowH / 2) + yOffset;
            g_fontGeneral.Print(x + 6, rowTextY, 255, 255, 255, 255, FL_CENTER_Y, kNickColW - 12, row->name);

            sprintf(buf, "%d", row->frags);
            half_print_stat(x + kNickColW + kStatColW - 6, rowTextY, buf);
            sprintf(buf, "%d", row->headshots);
            half_print_stat(x + kNickColW + (2 * kStatColW) - 6, rowTextY, buf);
            sprintf(buf, "%d", hsPercent);
            half_print_stat(x + kNickColW + (3 * kStatColW) - 6, rowTextY, buf);
            sprintf(buf, "%d", row->deaths);
            half_print_stat(x + kNickColW + (4 * kStatColW) - 6, rowTextY, buf);
            sprintf(buf, "%d", row->ping);
            half_print_stat(x + kNickColW + (5 * kStatColW) - 6, rowTextY, buf);
        }

        half_draw_inner_grid(x, y, rowH, tableW);
    }

} // namespace

CScoreboard::CScoreboard() : bIsVisible(false) {}

void CScoreboard::setVisible(bool value) { bIsVisible = value; }

void DrawBasicBoard(int matchTotal) {
    g_ScreenInfo.iSize = sizeof(g_ScreenInfo);
    ENGINE.pfnGetScreenInfo(&g_ScreenInfo);

    if (g_ScreenInfo.iWidth <= 0 || g_ScreenInfo.iHeight <= 0) {
        return;
    }

    score_row_s slot1[SCOREBOARD_MAX_INDEX];
    score_row_s slot2[SCOREBOARD_MAX_INDEX];
    int n1 = 0;
    int n2 = 0;
    int slot1Side = MatchRecorder::GetTeam1Side();
    int slot2Side = (slot1Side == 1) ? 2 : 1;
    if (MatchRecorder::IsOverlaySwapped()) {
        int tmp = slot1Side;
        slot1Side = slot2Side;
        slot2Side = tmp;
    }

    for (int i = 1; i <= SCOREBOARD_MAX_INDEX; i++) {
        hud_player_info_t pi{};
        ENGINE.pfnGetPlayerInfo(i, &pi);
        if (pi.name == nullptr || pi.name[0] == 0) {
            continue;
        }
        if (pi.spectator != 0) {
            continue;
        }

        int side = half_player_side(i);
        if (side != 1 && side != 2) {
            continue;
        }

        int slot = half_overlay_slot(side);
        char stripped[64];
        StripTags(stripped, pi.name);

        score_row_s row{};
        row.slot = i;
        strncpy(row.name, stripped, sizeof(row.name) - 1);
        row.name[sizeof(row.name) - 1] = 0;
        row.ping = static_cast<int>(pi.ping);

        row.frags = g_ScoreboardData[i].frags;
        row.headshots = g_ScoreboardData[i].headshots;
        row.deaths = g_ScoreboardData[i].deaths;
        if (matchTotal != 0) {
            row.frags += g_ScoreboardBanked[i].frags;
            row.headshots += g_ScoreboardBanked[i].headshots;
            row.deaths += g_ScoreboardBanked[i].deaths;
        }

        if (slot == 1 && n1 < SCOREBOARD_MAX_INDEX) {
            slot1[n1++] = row;
        } else if (slot == 2 && n2 < SCOREBOARD_MAX_INDEX) {
            slot2[n2++] = row;
        }
    }

    if (n1 > 1) {
        qsort(slot1, n1, sizeof(score_row_s), compare_by_frags);
    }
    if (n2 > 1) {
        qsort(slot2, n2, sizeof(score_row_s), compare_by_frags);
    }
    if (n1 > kHalfRows) {
        n1 = kHalfRows;
    }
    if (n2 > kHalfRows) {
        n2 = kHalfRows;
    }

    const int rowH = static_cast<int>(CConVars::getConVarFloat("general_font_size")) + 10;
    const int tableW = kNickColW + (5 * kStatColW);
    const int pad = 20;
    const int titleH = rowH;
    const int tableH = rowH * (kHalfRows + 1);
    const int gap = 22;
    const int panelW = tableW + (pad * 2);
    const int panelH = pad + titleH + titleH + tableH + gap + titleH + tableH + pad;
    const int panelX = (g_ScreenInfo.iWidth - panelW) / 2;
    const int panelY = (g_ScreenInfo.iHeight - panelH) / 2;
    const int yOffset = static_cast<int>(CConVars::getConVarFloat("healthbar_font_yoffset"));

    half_fill_rect(panelX, panelY, panelW, panelH, 0, 0, 0, 128);
    half_hline(panelX, panelY, panelW);
    half_hline(panelX, panelY + panelH - 1, panelW);
    half_vline(panelX, panelY, panelH);
    half_vline(panelX + panelW - 1, panelY, panelH);

    char *name1 = CConVars::getConVarString("team_1_name");
    char *name2 = CConVars::getConVarString("team_2_name");
    if (name1 == nullptr || name1[0] == 0) {
        name1 = (char *) "Team 1";
    }
    if (name2 == nullptr || name2[0] == 0) {
        name2 = (char *) "Team 2";
    }

    int tableX = panelX + pad;
    int y = panelY + pad;
    g_fontGeneral.Print(panelX + (panelW / 2), y + (rowH / 2) + yOffset, 255, 255, 255, 255, FL_CENTER_X | FL_CENTER_Y,
                        0, matchTotal != 0 ? (char *) "MATCH TOTAL" : (char *) "CURRENT HALF");
    y += titleH;
    draw_half_team(tableX, y, name1, slot1, n1, slot1Side, rowH);
    y += titleH + tableH + gap;
    draw_half_team(tableX, y, name2, slot2, n2, slot2Side, rowH);
}

void CScoreboard::OnScoreInfo(int playerID, int frags, int deaths, int teamID) {
    scoreboard_entry_s *live = &g_ScoreboardData[playerID];
    scoreboard_bank_s *bank = &g_ScoreboardBanked[playerID];
    bool hadStats = live->frags != 0 || live->deaths != 0 || live->headshots != 0;
    bool reset = frags == 0 && deaths == 0;

    if (reset) {
        if (hadStats && g_scoreboardMatchReset == 0) {
            bank->frags += live->frags;
            bank->deaths += live->deaths;
            bank->headshots += live->headshots;
        } else if (g_scoreboardMatchReset != 0) {
            bank->frags = 0;
            bank->deaths = 0;
            bank->headshots = 0;
        }
        live->headshots = 0;
    } else {
        g_scoreboardMatchReset = 0;
    }

    live->id = playerID;
    live->frags = frags;
    live->score = frags;
    live->deaths = deaths;
    live->teamId = teamID;
}

void CScoreboard::OnMatchReset() {
    ZeroMemory(g_ScoreboardBanked, sizeof(g_ScoreboardBanked));
    g_scoreboardMatchReset = 1;
}

void CScoreboard::ClearMatchTotals() { ZeroMemory(g_ScoreboardBanked, sizeof(g_ScoreboardBanked)); }

void CScoreboard::DrawHalf() { DrawBasicBoard(0); }

void CScoreboard::DrawTotal() { DrawBasicBoard(1); }
