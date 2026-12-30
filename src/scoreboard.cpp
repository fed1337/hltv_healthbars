#include "pch.h"
#include "con_vars.h"
#include "font.h"
#include "helpers.h"
#include "scoreboard.h"
#include "drawing.h"
#include "match_recorder.h"
#include "dllmain.h"
#include "hud_vidinit.h"
#include "snabbmakaroner.h"
#include "strip_tags.h"

scoreboard_entry_s g_ScoreboardData[SCOREBOARD_MAX_INDEX + 1];
scoreboard_record_s g_ScoreboardRecord[SCOREBOARD_MAX_INDEX + 1];

static int g_recordWasOn = 0;
static int g_currentHalfSaved = 0;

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
        int slot = (team1Side == side) ? 1 : 2;
        if (MatchRecorder::IsOverlaySwapped() != 0) {
            slot = 3 - slot;
        }
        return slot;
    }

    int recorded_has_row(const scoreboard_record_s *record) {
        return static_cast<int>(record->name[0] != 0 || record->frags != 0 || record->deaths != 0 ||
                                record->headshots != 0 || record->bankFrags != 0 || record->bankDeaths != 0 ||
                                record->bankHeadshots != 0);
    }

    void add_weapon_stat(scoreboard_weapon_s *weapons, int *count, char *name, int kills, int headshots) {
        int i;

        if (name == nullptr || name[0] == 0) {
            return;
        }
        for (i = 0; i < *count; i++) {
            if (strcmp(weapons[i].name, name) == 0) {
                weapons[i].kills += kills;
                weapons[i].headshots += headshots;
                return;
            }
        }
        if (*count >= 32) {
            return;
        }
        strncpy(weapons[*count].name, name, sizeof(weapons[*count].name) - 1);
        weapons[*count].name[sizeof(weapons[*count].name) - 1] = 0;
        weapons[*count].kills = kills;
        weapons[*count].headshots = headshots;
        (*count)++;
    }

    void add_current_half_to_bank(scoreboard_record_s *record) {
        int i;

        record->bankFrags += record->frags;
        record->bankDeaths += record->deaths;
        record->bankHeadshots += record->headshots;
        for (i = 0; i < 4; i++) {
            record->bankMultiKills[i] += record->multiKills[i];
        }
        for (i = 0; i < 5; i++) {
            record->bankClutchWins[i] += record->clutchWins[i];
        }
        for (i = 0; i < record->weaponCount; i++) {
            add_weapon_stat(record->bankWeapons, &record->bankWeaponCount, record->weapons[i].name,
                            record->weapons[i].kills, record->weapons[i].headshots);
        }
    }

    void clear_current_half(scoreboard_record_s *record) {
        record->frags = 0;
        record->deaths = 0;
        record->headshots = 0;
        ZeroMemory(record->multiKills, sizeof(record->multiKills));
        ZeroMemory(record->clutchWins, sizeof(record->clutchWins));
        ZeroMemory(record->weapons, sizeof(record->weapons));
        record->weaponCount = 0;
    }

    void remember_player(int index) {
        hud_player_info_t pi{};
        scoreboard_record_s *record = &g_ScoreboardRecord[index];
        char stripped[64];
        int side;

        ENGINE.pfnGetPlayerInfo(index, &pi);
        if (pi.name == nullptr || pi.name[0] == 0 || pi.spectator != 0) {
            return;
        }

        side = half_player_side(index);
        if (side != 1 && side != 2) {
            return;
        }

        StripTags(stripped, pi.name);
        strncpy(record->name, stripped, sizeof(record->name) - 1);
        record->name[sizeof(record->name) - 1] = 0;
        record->side = side;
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

    void half_print_stat(int centerX, int y, char *text) {
        g_fontGeneral.Print(centerX, y, 255, 255, 255, 255, FL_CENTER_X | FL_CENTER_Y, 0, text);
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
        half_print_stat(x + (kNickColW / 2), textY, (char *) "PLAYER");
        half_print_stat(x + kNickColW + (kStatColW / 2), textY, (char *) "FRAGS");
        half_print_stat(x + kNickColW + kStatColW + (kStatColW / 2), textY, (char *) "HS");
        half_print_stat(x + kNickColW + (2 * kStatColW) + (kStatColW / 2), textY, (char *) "HS%");
        half_print_stat(x + kNickColW + (3 * kStatColW) + (kStatColW / 2), textY, (char *) "DEATH");
        half_print_stat(x + kNickColW + (4 * kStatColW) + (kStatColW / 2), textY, (char *) "PING");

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
            half_print_stat(x + kNickColW + (kStatColW / 2), rowTextY, buf);
            sprintf(buf, "%d", row->headshots);
            half_print_stat(x + kNickColW + kStatColW + (kStatColW / 2), rowTextY, buf);
            sprintf(buf, "%d", hsPercent);
            half_print_stat(x + kNickColW + (2 * kStatColW) + (kStatColW / 2), rowTextY, buf);
            sprintf(buf, "%d", row->deaths);
            half_print_stat(x + kNickColW + (3 * kStatColW) + (kStatColW / 2), rowTextY, buf);
            sprintf(buf, "%d", row->ping);
            half_print_stat(x + kNickColW + (4 * kStatColW) + (kStatColW / 2), rowTextY, buf);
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
    if (MatchRecorder::IsOverlaySwapped() != 0) {
        int tmp = slot1Side;
        slot1Side = slot2Side;
        slot2Side = tmp;
    }

    CScoreboard::SyncRecordState();

    for (int i = 1; i <= SCOREBOARD_MAX_INDEX; i++) {
        hud_player_info_t pi{};
        scoreboard_record_s *record = &g_ScoreboardRecord[i];
        int side;
        int slot;
        int connected = 0;

        if (MatchRecorder::IsRecording() != 0) {
            remember_player(i);
        }

        if (recorded_has_row(record) == 0 || record->name[0] == 0) {
            continue;
        }

        ENGINE.pfnGetPlayerInfo(i, &pi);
        connected = static_cast<int>(pi.name != nullptr && pi.name[0] != 0 && pi.spectator == 0);
        side = record->side;
        if (connected != 0) {
            int liveSide = half_player_side(i);
            if (liveSide == 1 || liveSide == 2) {
                side = liveSide;
            }
        }
        if (side != 1 && side != 2) {
            continue;
        }

        slot = half_overlay_slot(side);

        score_row_s row{};
        row.slot = i;
        strncpy(row.name, record->name, sizeof(row.name) - 1);
        row.name[sizeof(row.name) - 1] = 0;
        row.ping = connected != 0 ? static_cast<int>(pi.ping) : 0;

        row.frags = record->frags;
        row.headshots = record->headshots;
        row.deaths = record->deaths;
        if (matchTotal != 0) {
            row.frags = record->bankFrags;
            row.headshots = record->bankHeadshots;
            row.deaths = record->bankDeaths;
            if (g_currentHalfSaved == 0) {
                row.frags += record->frags;
                row.headshots += record->headshots;
                row.deaths += record->deaths;
            }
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
    n1 = std::min(n1, kHalfRows);
    n2 = std::min(n2, kHalfRows);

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
                        0, matchTotal != 0 ? (char *) "STATS / TOTAL" : (char *) "STATS / CURRENT");
    y += titleH;
    draw_half_team(tableX, y, name1, slot1, n1, slot1Side, rowH);
    y += titleH + tableH + gap;
    draw_half_team(tableX, y, name2, slot2, n2, slot2Side, rowH);
}

void CScoreboard::SyncRecordState() {
    int recording = MatchRecorder::IsRecording();
    int i;

    if (recording != 0 && g_recordWasOn == 0) {
        if (g_currentHalfSaved != 0) {
            for (i = 1; i <= SCOREBOARD_MAX_INDEX; i++) {
                clear_current_half(&g_ScoreboardRecord[i]);
            }
            g_currentHalfSaved = 0;
        }
        for (i = 1; i <= SCOREBOARD_MAX_INDEX; i++) {
            remember_player(i);
        }
    }

    g_recordWasOn = recording;
}

void CScoreboard::OnScoreInfo(int playerID, int frags, int deaths, int teamID) {
    scoreboard_entry_s *live = &g_ScoreboardData[playerID];
    scoreboard_record_s *record = &g_ScoreboardRecord[playerID];
    int recording;

    SyncRecordState();
    recording = MatchRecorder::IsRecording();

    live->id = playerID;
    live->frags = frags;
    live->score = frags;
    live->deaths = deaths;
    live->teamId = teamID;

    if (record->seen != 0 && recording != 0 && g_currentHalfSaved == 0 && (frags != 0 || deaths != 0)) {
        record->frags += frags - record->seenFrags;
        record->deaths += deaths - record->seenDeaths;
        remember_player(playerID);
    }

    record->seenFrags = frags;
    record->seenDeaths = deaths;
    record->seen = 1;
}

void CScoreboard::OnDeath(int killer, int victim, int headshot) {
    SyncRecordState();
    if (MatchRecorder::IsRecording() == 0 || g_currentHalfSaved != 0) {
        return;
    }
    if (killer >= 1 && killer <= SCOREBOARD_MAX_INDEX && killer != victim && headshot == 1) {
        g_ScoreboardRecord[killer].headshots++;
        remember_player(killer);
    }
    if (victim >= 1 && victim <= SCOREBOARD_MAX_INDEX) {
        remember_player(victim);
    }
}

int CScoreboard::SaveTotals() {
    int i;

    if (g_currentHalfSaved != 0) {
        return 0;
    }

    for (i = 1; i <= SCOREBOARD_MAX_INDEX; i++) {
        add_current_half_to_bank(&g_ScoreboardRecord[i]);
    }
    g_currentHalfSaved = 1;
    return 1;
}

void CScoreboard::ClearMatchTotals() {
    ZeroMemory(g_ScoreboardRecord, sizeof(g_ScoreboardRecord));
    g_currentHalfSaved = 0;
    g_recordWasOn = MatchRecorder::IsRecording();
}

void CScoreboard::OnMultiKill(int player, int kills) {
    SyncRecordState();
    if (MatchRecorder::IsRecording() == 0 || g_currentHalfSaved != 0) {
        return;
    }
    if (player < 1 || player > SCOREBOARD_MAX_INDEX || kills < 2 || kills > 5) {
        return;
    }
    g_ScoreboardRecord[player].multiKills[kills - 2]++;
    remember_player(player);
}

void CScoreboard::OnClutchWin(int player, int enemies) {
    SyncRecordState();
    if (MatchRecorder::IsRecording() == 0 || g_currentHalfSaved != 0) {
        return;
    }
    if (player < 1 || player > SCOREBOARD_MAX_INDEX || enemies < 1 || enemies > 5) {
        return;
    }
    g_ScoreboardRecord[player].clutchWins[enemies - 1]++;
    remember_player(player);
}

struct clutch_row_s {
    int slot;
    char name[64];
    int frags;
    int deaths;
    int stats[9];
};

int compare_clutch_rows(const void *a, const void *b) {
    const auto *ra = static_cast<const clutch_row_s *>(a);
    const auto *rb = static_cast<const clutch_row_s *>(b);
    if (ra->frags != rb->frags) {
        return rb->frags - ra->frags;
    }
    if (ra->deaths != rb->deaths) {
        return ra->deaths - rb->deaths;
    }
    return ra->slot - rb->slot;
}

int clutch_stat_value(const scoreboard_record_s *record, int matchTotal, int index) {
    int current = index < 4 ? record->multiKills[index] : record->clutchWins[index - 4];
    int bank = index < 4 ? record->bankMultiKills[index] : record->bankClutchWins[index - 4];

    if (matchTotal == 0) {
        return current;
    }
    if (g_currentHalfSaved != 0) {
        return bank;
    }
    return bank + current;
}

void DrawClutchBoard(int matchTotal) {
    const int clutchCols = 9;
    const int clutchNickW = 240;
    const int clutchStatW = 56;
    clutch_row_s slot1[SCOREBOARD_MAX_INDEX];
    clutch_row_s slot2[SCOREBOARD_MAX_INDEX];
    int n1 = 0;
    int n2 = 0;
    int slot1Side = MatchRecorder::GetTeam1Side();
    int slot2Side = (slot1Side == 1) ? 2 : 1;
    int rowH;
    int tableW;
    int pad;
    int titleH;
    int tableH;
    int gap;
    int panelW;
    int panelH;
    int panelX;
    int panelY;
    int yOffset;
    int tableX;
    int y;
    char *name1;
    char *name2;
    const char *headers[9] = {"2K", "3K", "4K", "5K", "1V1", "1V2", "1V3", "1V4", "1V5"};

    g_ScreenInfo.iSize = sizeof(g_ScreenInfo);
    ENGINE.pfnGetScreenInfo(&g_ScreenInfo);
    if (g_ScreenInfo.iWidth <= 0 || g_ScreenInfo.iHeight <= 0) {
        return;
    }

    if (MatchRecorder::IsOverlaySwapped() != 0) {
        int tmp = slot1Side;
        slot1Side = slot2Side;
        slot2Side = tmp;
    }

    CScoreboard::SyncRecordState();

    for (int i = 1; i <= SCOREBOARD_MAX_INDEX; i++) {
        hud_player_info_t pi{};
        scoreboard_record_s *record = &g_ScoreboardRecord[i];
        int side;
        int slot;
        int connected = 0;
        int col;

        if (MatchRecorder::IsRecording() != 0) {
            remember_player(i);
        }
        if (recorded_has_row(record) == 0 || record->name[0] == 0) {
            continue;
        }

        ENGINE.pfnGetPlayerInfo(i, &pi);
        connected = static_cast<int>(pi.name != nullptr && pi.name[0] != 0 && pi.spectator == 0);
        side = record->side;
        if (connected != 0) {
            int liveSide = half_player_side(i);
            if (liveSide == 1 || liveSide == 2) {
                side = liveSide;
            }
        }
        if (side != 1 && side != 2) {
            continue;
        }

        slot = half_overlay_slot(side);
        clutch_row_s row{};
        row.slot = i;
        strncpy(row.name, record->name, sizeof(row.name) - 1);
        row.name[sizeof(row.name) - 1] = 0;
        row.frags = record->frags;
        row.deaths = record->deaths;
        if (matchTotal != 0) {
            row.frags = record->bankFrags;
            row.deaths = record->bankDeaths;
            if (g_currentHalfSaved == 0) {
                row.frags += record->frags;
                row.deaths += record->deaths;
            }
        }
        for (col = 0; col < 9; col++) {
            row.stats[col] = clutch_stat_value(record, matchTotal, col);
        }

        if (slot == 1 && n1 < SCOREBOARD_MAX_INDEX) {
            slot1[n1++] = row;
        } else if (slot == 2 && n2 < SCOREBOARD_MAX_INDEX) {
            slot2[n2++] = row;
        }
    }

    if (n1 > 1) {
        qsort(slot1, n1, sizeof(clutch_row_s), compare_clutch_rows);
    }
    if (n2 > 1) {
        qsort(slot2, n2, sizeof(clutch_row_s), compare_clutch_rows);
    }

    rowH = static_cast<int>(CConVars::getConVarFloat("general_font_size")) + 10;
    tableW = clutchNickW + (clutchCols * clutchStatW);
    pad = 20;
    titleH = rowH;
    tableH = rowH * (kHalfRows + 1);
    gap = 22;
    panelW = tableW + (pad * 2);
    panelH = pad + titleH + titleH + tableH + gap + titleH + tableH + pad;
    panelX = (g_ScreenInfo.iWidth - panelW) / 2;
    panelY = (g_ScreenInfo.iHeight - panelH) / 2;
    yOffset = static_cast<int>(CConVars::getConVarFloat("healthbar_font_yoffset"));

    half_fill_rect(panelX, panelY, panelW, panelH, 0, 0, 0, 128);
    half_hline(panelX, panelY, panelW);
    half_hline(panelX, panelY + panelH - 1, panelW);
    half_vline(panelX, panelY, panelH);
    half_vline(panelX + panelW - 1, panelY, panelH);

    name1 = CConVars::getConVarString("team_1_name");
    name2 = CConVars::getConVarString("team_2_name");
    if (name1 == nullptr || name1[0] == 0) {
        name1 = (char *) "Team 1";
    }
    if (name2 == nullptr || name2[0] == 0) {
        name2 = (char *) "Team 2";
    }

    tableX = panelX + pad;
    y = panelY + pad;
    g_fontGeneral.Print(panelX + (panelW / 2), y + (rowH / 2) + yOffset, 255, 255, 255, 255, FL_CENTER_X | FL_CENTER_Y,
                        0, matchTotal != 0 ? (char *) "CLUTCH / TOTAL" : (char *) "CLUTCH / CURRENT");
    y += titleH;

    for (int team = 0; team < 2; team++) {
        clutch_row_s *rows = team == 0 ? slot1 : slot2;
        int rowCount = team == 0 ? n1 : n2;
        int side = team == 0 ? slot1Side : slot2Side;
        char *title = team == 0 ? name1 : name2;
        int titleR = 255;
        int titleG = 255;
        int titleB = 255;
        int rowR;
        int rowG;
        int rowB;

        if (n1 > kHalfRows && team == 0) {
            rowCount = kHalfRows;
        }
        if (n2 > kHalfRows && team == 1) {
            rowCount = kHalfRows;
        }

        half_side_color(side, &titleR, &titleG, &titleB);
        rowR = titleR;
        rowG = titleG;
        rowB = titleB;
        g_fontGeneral.Print(tableX, y + (rowH / 2) + yOffset, titleR, titleG, titleB, 255, FL_CENTER_Y, 0, title);
        y += rowH;

        int textY = y + (rowH / 2) + yOffset;
        half_print_stat(tableX + (clutchNickW / 2), textY, (char *) "PLAYER");
        for (int col = 0; col < clutchCols; col++) {
            half_print_stat(tableX + clutchNickW + (col * clutchStatW) + (clutchStatW / 2), textY,
                            (char *) headers[col]);
        }

        for (int rowIndex = 0; rowIndex < kHalfRows; rowIndex++) {
            int rowY = y + ((rowIndex + 1) * rowH);
            half_fill_rect(tableX, rowY, tableW, rowH, rowR, rowG, rowB, 192);
            if (rowIndex >= rowCount) {
                continue;
            }

            int rowTextY = rowY + (rowH / 2) + yOffset;
            g_fontGeneral.Print(tableX + 6, rowTextY, 255, 255, 255, 255, FL_CENTER_Y, clutchNickW - 12,
                                rows[rowIndex].name);
            for (int col = 0; col < clutchCols; col++) {
                char buf[16];
                sprintf(buf, "%d", rows[rowIndex].stats[col]);
                half_print_stat(tableX + clutchNickW + (col * clutchStatW) + (clutchStatW / 2), rowTextY, buf);
            }
        }

        for (int r = 1; r <= kHalfRows; r++) {
            half_hline(tableX, y + (r * rowH), tableW);
        }
        half_vline(tableX + clutchNickW, y, tableH);
        for (int col = 1; col < clutchCols; col++) {
            half_vline(tableX + clutchNickW + (col * clutchStatW), y, tableH);
        }
        y += tableH + gap;
    }
}

void weapon_slice_stat(const scoreboard_record_s *record, int matchTotal, char *name, int *kills, int *headshots) {
    int i;

    *kills = 0;
    *headshots = 0;
    if (matchTotal == 0 || g_currentHalfSaved == 0) {
        for (i = 0; i < record->weaponCount; i++) {
            if (strcmp(record->weapons[i].name, name) == 0) {
                *kills += record->weapons[i].kills;
                *headshots += record->weapons[i].headshots;
            }
        }
    }
    if (matchTotal != 0) {
        for (i = 0; i < record->bankWeaponCount; i++) {
            if (strcmp(record->bankWeapons[i].name, name) == 0) {
                *kills += record->bankWeapons[i].kills;
                *headshots += record->bankWeapons[i].headshots;
            }
        }
    }
}

int compare_weapon_columns(const void *a, const void *b) {
    const auto *wa = static_cast<const scoreboard_weapon_s *>(a);
    const auto *wb = static_cast<const scoreboard_weapon_s *>(b);
    if (wa->kills != wb->kills) {
        return wb->kills - wa->kills;
    }
    return strcmp(wa->name, wb->name);
}

void DrawWeaponBoard(int matchTotal) {
    const int weaponCols = 10;
    const int weaponNickW = 240;
    const int weaponStatW = 64;
    clutch_row_s slot1[SCOREBOARD_MAX_INDEX];
    clutch_row_s slot2[SCOREBOARD_MAX_INDEX];
    scoreboard_weapon_s columns[32];
    int columnCount = 0;
    int n1 = 0;
    int n2 = 0;
    int slot1Side = MatchRecorder::GetTeam1Side();
    int slot2Side = (slot1Side == 1) ? 2 : 1;
    int rowH;
    int tableW;
    int pad;
    int titleH;
    int tableH;
    int gap;
    int panelW;
    int panelH;
    int panelX;
    int panelY;
    int yOffset;
    int tableX;
    int y;
    char *name1;
    char *name2;

    g_ScreenInfo.iSize = sizeof(g_ScreenInfo);
    ENGINE.pfnGetScreenInfo(&g_ScreenInfo);
    if (g_ScreenInfo.iWidth <= 0 || g_ScreenInfo.iHeight <= 0) {
        return;
    }

    if (MatchRecorder::IsOverlaySwapped() != 0) {
        int tmp = slot1Side;
        slot1Side = slot2Side;
        slot2Side = tmp;
    }

    CScoreboard::SyncRecordState();

    for (int i = 1; i <= SCOREBOARD_MAX_INDEX; i++) {
        scoreboard_record_s *record = &g_ScoreboardRecord[i];
        int w;

        if (MatchRecorder::IsRecording() != 0) {
            remember_player(i);
        }
        if (matchTotal == 0 || g_currentHalfSaved == 0) {
            for (w = 0; w < record->weaponCount; w++) {
                add_weapon_stat(columns, &columnCount, record->weapons[w].name, record->weapons[w].kills,
                                record->weapons[w].headshots);
            }
        }
        if (matchTotal != 0) {
            for (w = 0; w < record->bankWeaponCount; w++) {
                add_weapon_stat(columns, &columnCount, record->bankWeapons[w].name, record->bankWeapons[w].kills,
                                record->bankWeapons[w].headshots);
            }
        }
    }

    if (columnCount > 1) {
        qsort(columns, columnCount, sizeof(scoreboard_weapon_s), compare_weapon_columns);
    }
    columnCount = std::min(columnCount, weaponCols);

    for (int i = 1; i <= SCOREBOARD_MAX_INDEX; i++) {
        hud_player_info_t pi{};
        scoreboard_record_s *record = &g_ScoreboardRecord[i];
        int side;
        int slot;
        int connected = 0;

        if (!recorded_has_row(record) || record->name[0] == 0) {
            continue;
        }

        ENGINE.pfnGetPlayerInfo(i, &pi);
        connected = pi.name != nullptr && pi.name[0] != 0 && pi.spectator == 0;
        side = record->side;
        if (connected) {
            int liveSide = half_player_side(i);
            if (liveSide == 1 || liveSide == 2) {
                side = liveSide;
            }
        }
        if (side != 1 && side != 2) {
            continue;
        }

        slot = half_overlay_slot(side);
        clutch_row_s row{};
        row.slot = i;
        strncpy(row.name, record->name, sizeof(row.name) - 1);
        row.name[sizeof(row.name) - 1] = 0;
        row.frags = record->frags;
        row.deaths = record->deaths;
        if (matchTotal != 0) {
            row.frags = record->bankFrags;
            row.deaths = record->bankDeaths;
            if (g_currentHalfSaved == 0) {
                row.frags += record->frags;
                row.deaths += record->deaths;
            }
        }

        if (slot == 1 && n1 < SCOREBOARD_MAX_INDEX) {
            slot1[n1++] = row;
        } else if (slot == 2 && n2 < SCOREBOARD_MAX_INDEX) {
            slot2[n2++] = row;
        }
    }

    if (n1 > 1) {
        qsort(slot1, n1, sizeof(clutch_row_s), compare_clutch_rows);
    }
    if (n2 > 1) {
        qsort(slot2, n2, sizeof(clutch_row_s), compare_clutch_rows);
    }
    n1 = std::min(n1, kHalfRows);
    n2 = std::min(n2, kHalfRows);

    rowH = static_cast<int>(CConVars::getConVarFloat("general_font_size")) + 10;
    tableW = weaponNickW + (weaponCols * weaponStatW);
    pad = 20;
    titleH = rowH;
    tableH = rowH * (kHalfRows + 1);
    gap = 22;
    panelW = tableW + (pad * 2);
    panelH = pad + titleH + titleH + tableH + gap + titleH + tableH + pad;
    panelX = (g_ScreenInfo.iWidth - panelW) / 2;
    panelY = (g_ScreenInfo.iHeight - panelH) / 2;
    yOffset = static_cast<int>(CConVars::getConVarFloat("healthbar_font_yoffset"));

    half_fill_rect(panelX, panelY, panelW, panelH, 0, 0, 0, 128);
    half_hline(panelX, panelY, panelW);
    half_hline(panelX, panelY + panelH - 1, panelW);
    half_vline(panelX, panelY, panelH);
    half_vline(panelX + panelW - 1, panelY, panelH);

    name1 = CConVars::getConVarString("team_1_name");
    name2 = CConVars::getConVarString("team_2_name");
    if (name1 == nullptr || name1[0] == 0) {
        name1 = (char *) "Team 1";
    }
    if (name2 == nullptr || name2[0] == 0) {
        name2 = (char *) "Team 2";
    }

    tableX = panelX + pad;
    y = panelY + pad;
    g_fontGeneral.Print(panelX + (panelW / 2), y + (rowH / 2) + yOffset, 255, 255, 255, 255, FL_CENTER_X | FL_CENTER_Y,
                        0, matchTotal != 0 ? (char *) "WEAPON STATS / TOTAL" : (char *) "WEAPON STATS / CURRENT");
    y += titleH;

    for (int team = 0; team < 2; team++) {
        clutch_row_s *rows = team == 0 ? slot1 : slot2;
        int rowCount = team == 0 ? n1 : n2;
        int side = team == 0 ? slot1Side : slot2Side;
        char *title = team == 0 ? name1 : name2;
        int titleR = 255;
        int titleG = 255;
        int titleB = 255;
        int rowR;
        int rowG;
        int rowB;

        half_side_color(side, &titleR, &titleG, &titleB);
        rowR = titleR;
        rowG = titleG;
        rowB = titleB;
        g_fontGeneral.Print(tableX, y + (rowH / 2) + yOffset, titleR, titleG, titleB, 255, FL_CENTER_Y, 0, title);
        y += rowH;

        int textY = y + (rowH / 2) + yOffset;
        half_print_stat(tableX + (weaponNickW / 2), textY, (char *) "PLAYER");
        for (int col = 0; col < columnCount; col++) {
            int centerX = tableX + weaponNickW + (col * weaponStatW) + (weaponStatW / 2);
            CHelpers::drawSprite(centerX, y + (rowH / 2), columns[col].name, false, nullptr, 255, 255, 255);
        }

        for (int rowIndex = 0; rowIndex < kHalfRows; rowIndex++) {
            int rowY = y + ((rowIndex + 1) * rowH);
            half_fill_rect(tableX, rowY, tableW, rowH, rowR, rowG, rowB, 192);
            if (rowIndex >= rowCount) {
                continue;
            }

            int rowTextY = rowY + (rowH / 2) + yOffset;
            scoreboard_record_s *record = &g_ScoreboardRecord[rows[rowIndex].slot];
            g_fontGeneral.Print(tableX + 6, rowTextY, 255, 255, 255, 255, FL_CENTER_Y, weaponNickW - 12,
                                rows[rowIndex].name);
            for (int col = 0; col < columnCount; col++) {
                char buf[16];
                int kills;
                int headshots;
                weapon_slice_stat(record, matchTotal, columns[col].name, &kills, &headshots);
                sprintf(buf, "%d/%d", kills, headshots);
                half_print_stat(tableX + weaponNickW + (col * weaponStatW) + (weaponStatW / 2), rowTextY, buf);
            }
        }

        for (int r = 1; r <= kHalfRows; r++) {
            half_hline(tableX, y + (r * rowH), tableW);
        }
        half_vline(tableX + weaponNickW, y, tableH);
        for (int col = 1; col < weaponCols; col++) {
            half_vline(tableX + weaponNickW + (col * weaponStatW), y, tableH);
        }
        y += tableH + gap;
    }
}

void CScoreboard::OnWeaponKill(int player, char *weapon, int headshot) {
    SyncRecordState();
    if (MatchRecorder::IsRecording() == 0 || g_currentHalfSaved != 0) {
        return;
    }
    if (player < 1 || player > SCOREBOARD_MAX_INDEX) {
        return;
    }
    add_weapon_stat(g_ScoreboardRecord[player].weapons, &g_ScoreboardRecord[player].weaponCount, weapon, 1,
                    headshot != 0 ? 1 : 0);
    remember_player(player);
}

void CScoreboard::DrawHalf() { DrawBasicBoard(0); }

void CScoreboard::DrawTotal() { DrawBasicBoard(1); }

void CScoreboard::DrawHalfClutch() { DrawClutchBoard(0); }

void CScoreboard::DrawTotalClutch() { DrawClutchBoard(1); }

void CScoreboard::DrawHalfWeapons() { DrawWeaponBoard(0); }

void CScoreboard::DrawTotalWeapons() { DrawWeaponBoard(1); }
