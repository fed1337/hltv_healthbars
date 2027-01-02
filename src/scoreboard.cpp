#include "pch.h"
#include <array>
#include "con_vars.h"
#include "font.h"
#include "helpers.h"
#include "scoreboard.h"
#include "drawing.h"
#include "match_recorder.h"
#include "dllmain.h"
#include "hud_vidinit.h"
#include "snabbmakaroner.h"

namespace {

    struct ScoreRow {
        int slot;
        char name[64]; // NOLINT(modernize-avoid-c-arrays)
        int frags;
        int headshots;
        int deaths;
        int ping;
    };

    const int kHalfRows = 5;
    const int kHalfCols = 6;
    const int kNickColW = 300;
    const int kStatColW = 80;

    int HalfOverlaySlot(int side) {
        int team1_side = MatchRecorder::GetTeam1Side();
        int slot = (team1_side == side) ? 1 : 2;
        if (MatchRecorder::IsOverlaySwapped() != 0) {
            slot = 3 - slot;
        }
        return slot;
    }

    void HalfSideColor(int side, int *r, int *g, int *b) {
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

    void HalfFillRect(int x, int y, int w, int h, int r, int g, int b, int a) { FillRgba(x, y, w, h, r, g, b, a); }

    void HalfHLine(int x, int y, int w) { HalfFillRect(x, y, w, 1, 255, 255, 255, 255); }

    void HalfVLine(int x, int y, int h) { HalfFillRect(x, y, 1, h, 255, 255, 255, 255); }

    void HalfDrawInnerGrid(int x, int y, int row_h, int table_w) {
        int col_x[kHalfCols + 1]; // NOLINT(modernize-avoid-c-arrays)
        col_x[0] = x;
        col_x[1] = x + kNickColW;
        for (int i = 2; i <= kHalfCols; i++) {
            col_x[i] = col_x[1] + ((i - 1) * kStatColW);
        }

        int table_h = row_h * (kHalfRows + 1);
        for (int r = 1; r <= kHalfRows; r++) {
            HalfHLine(x, y + (r * row_h), table_w);
        }
        for (int c = 1; c < kHalfCols; c++) {
            HalfVLine(col_x[c], y, table_h);
        }
    }

    void HalfPrintStat(int center_x, int y, char *text) {
        font_general.Print(center_x, y, 255, 255, 255, 255, FL_CENTER_X | FL_CENTER_Y, 0, text);
    }

    void DrawHalfTeam(int x, int y, char *team_title, ScoreRow *rows, int row_count, int side, int row_h) {
        int title_r = 255;
        int title_g = 255;
        int title_b = 255;
        int row_r = 168;
        int row_g = 24;
        int row_b = 4;
        int y_offset = static_cast<int>(ConVars::GetConVarFloat("healthbar_font_yoffset"));
        HalfSideColor(side, &title_r, &title_g, &title_b);
        row_r = title_r;
        row_g = title_g;
        row_b = title_b;

        font_general.Print(x, y + (row_h / 2) + y_offset, title_r, title_g, title_b, 255, FL_CENTER_Y, 0, team_title);
        y += row_h;

        int table_w = kNickColW + (5 * kStatColW);
        int text_y = y + (row_h / 2) + y_offset;
        HalfPrintStat(x + (kNickColW / 2), text_y, (char *) "PLAYER");
        HalfPrintStat(x + kNickColW + (kStatColW / 2), text_y, (char *) "FRAGS");
        HalfPrintStat(x + kNickColW + kStatColW + (kStatColW / 2), text_y, (char *) "HS");
        HalfPrintStat(x + kNickColW + (2 * kStatColW) + (kStatColW / 2), text_y, (char *) "HS%");
        HalfPrintStat(x + kNickColW + (3 * kStatColW) + (kStatColW / 2), text_y, (char *) "DEATH");
        HalfPrintStat(x + kNickColW + (4 * kStatColW) + (kStatColW / 2), text_y, (char *) "PING");

        for (int i = 0; i < kHalfRows; i++) {
            int row_y = y + ((i + 1) * row_h);
            HalfFillRect(x, row_y, table_w, row_h, row_r, row_g, row_b, 192);
            if (i >= row_count) {
                continue;
            }

            ScoreRow *row = &rows[i];
            int hs_percent = 0;
            if (row->frags > 0) {
                hs_percent = (row->headshots * 100) / row->frags;
            }

            std::array<char, 32> buf{};
            int row_text_y = row_y + (row_h / 2) + y_offset;
            font_general.Print(x + 6, row_text_y, 255, 255, 255, 255, FL_CENTER_Y, kNickColW - 12, row->name);

            snprintf(buf.data(), buf.size(), "%d", row->frags);
            HalfPrintStat(x + kNickColW + (kStatColW / 2), row_text_y, buf.data());
            snprintf(buf.data(), buf.size(), "%d", row->headshots);
            HalfPrintStat(x + kNickColW + kStatColW + (kStatColW / 2), row_text_y, buf.data());
            snprintf(buf.data(), buf.size(), "%d", hs_percent);
            HalfPrintStat(x + kNickColW + (2 * kStatColW) + (kStatColW / 2), row_text_y, buf.data());
            snprintf(buf.data(), buf.size(), "%d", row->deaths);
            HalfPrintStat(x + kNickColW + (3 * kStatColW) + (kStatColW / 2), row_text_y, buf.data());
            snprintf(buf.data(), buf.size(), "%d", row->ping);
            HalfPrintStat(x + kNickColW + (4 * kStatColW) + (kStatColW / 2), row_text_y, buf.data());
        }

        HalfDrawInnerGrid(x, y, row_h, table_w);
    }

} // namespace

void DrawBasicBoard(int match_total) { // NOLINT(readability-function-cognitive-complexity)
    screen_info.iSize = sizeof(screen_info);
    ENGINE.pfnGetScreenInfo(&screen_info);

    if (screen_info.iWidth <= 0 || screen_info.iHeight <= 0) {
        return;
    }

    ScoreRow slot1[kMaxPlayers]; // NOLINT(modernize-avoid-c-arrays)
    ScoreRow slot2[kMaxPlayers]; // NOLINT(modernize-avoid-c-arrays)
    int n1 = 0;
    int n2 = 0;
    int slot1_side = MatchRecorder::GetTeam1Side();
    int slot2_side = (slot1_side == 1) ? 2 : 1;
    if (MatchRecorder::IsOverlaySwapped() != 0) {
        int tmp = slot1_side;
        slot1_side = slot2_side;
        slot2_side = tmp;
    }

    MatchRecorder::RefreshPlayers();

    for (int i = 1; i <= kMaxPlayers; i++) {
        hud_player_info_t pi{};
        const PlayerRecord &record = MatchRecorder::GetPlayer(i);
        int side;
        int slot;
        int connected = 0;

        if (record.name[0] == 0) {
            continue;
        }

        ENGINE.pfnGetPlayerInfo(i, &pi);
        connected = static_cast<int>(pi.name != nullptr && pi.name[0] != 0 && pi.spectator == 0);
        side = record.side;
        if (connected != 0) {
            int live_side = MatchRecorder::GetPlayerSide(i);
            if (live_side == 1 || live_side == 2) {
                side = live_side;
            }
        }
        if (side != 1 && side != 2) {
            continue;
        }

        slot = HalfOverlaySlot(side);

        ScoreRow row{};
        row.slot = i;
        strncpy(row.name, record.name, sizeof(row.name) - 1);
        row.name[sizeof(row.name) - 1] = 0;
        row.ping = connected != 0 ? static_cast<int>(pi.ping) : 0;

        const StatBucket slice = MatchRecorder::GetSlice(i, match_total);
        row.frags = slice.kills;
        row.headshots = slice.headshots;
        row.deaths = slice.deaths;

        if (slot == 1 && n1 < kMaxPlayers) {
            slot1[n1++] = row;
        } else if (slot == 2 && n2 < kMaxPlayers) {
            slot2[n2++] = row;
        }
    }

    n1 = std::min(n1, kHalfRows);
    n2 = std::min(n2, kHalfRows);

    const int row_h = static_cast<int>(ConVars::GetConVarFloat("general_font_size")) + 10;
    const int table_w = kNickColW + (5 * kStatColW);
    const int pad = 20;
    const int title_h = row_h;
    const int table_h = row_h * (kHalfRows + 1);
    const int gap = 22;
    const int panel_w = table_w + (pad * 2);
    const int panel_h = pad + title_h + title_h + table_h + gap + title_h + table_h + pad;
    const int panel_x = (screen_info.iWidth - panel_w) / 2;
    const int panel_y = (screen_info.iHeight - panel_h) / 2;
    const int y_offset = static_cast<int>(ConVars::GetConVarFloat("healthbar_font_yoffset"));

    HalfFillRect(panel_x, panel_y, panel_w, panel_h, 0, 0, 0, 128);
    HalfHLine(panel_x, panel_y, panel_w);
    HalfHLine(panel_x, panel_y + panel_h - 1, panel_w);
    HalfVLine(panel_x, panel_y, panel_h);
    HalfVLine(panel_x + panel_w - 1, panel_y, panel_h);

    char *name1 = ConVars::GetConVarString("team_1_name");
    char *name2 = ConVars::GetConVarString("team_2_name");
    if (name1 == nullptr || name1[0] == 0) {
        name1 = (char *) "Team 1";
    }
    if (name2 == nullptr || name2[0] == 0) {
        name2 = (char *) "Team 2";
    }

    int table_x = panel_x + pad;
    int y = panel_y + pad;
    font_general.Print(panel_x + (panel_w / 2), y + (row_h / 2) + y_offset, 255, 255, 255, 255,
                       FL_CENTER_X | FL_CENTER_Y, 0,
                       match_total != 0 ? (char *) "STATS / TOTAL" : (char *) "STATS / CURRENT");
    y += title_h;
    DrawHalfTeam(table_x, y, name1, slot1, n1, slot1_side, row_h);
    y += title_h + table_h + gap;
    DrawHalfTeam(table_x, y, name2, slot2, n2, slot2_side, row_h);
}

struct ClutchRow {
    int slot;
    char name[64]; // NOLINT(modernize-avoid-c-arrays)
    int stats[9]; // NOLINT(modernize-avoid-c-arrays)
};

void DrawClutchBoard(int match_total) { // NOLINT(readability-function-cognitive-complexity)
    const int clutch_cols = 9;
    const int clutch_nick_w = 240;
    const int clutch_stat_w = 56;
    ClutchRow slot1[kMaxPlayers]; // NOLINT(modernize-avoid-c-arrays)
    ClutchRow slot2[kMaxPlayers]; // NOLINT(modernize-avoid-c-arrays)
    int n1 = 0;
    int n2 = 0;
    int slot1_side = MatchRecorder::GetTeam1Side();
    int slot2_side = (slot1_side == 1) ? 2 : 1;
    int row_h;
    int table_w;
    int pad;
    int title_h;
    int table_h;
    int gap;
    int panel_w;
    int panel_h;
    int panel_x;
    int panel_y;
    int y_offset;
    int table_x;
    int y;
    char *name1;
    char *name2;
    const char *headers[9] = {"2K",  "3K",  "4K",  "5K", "1V1", // NOLINT(modernize-avoid-c-arrays)
                              "1V2", "1V3", "1V4", "1V5"};

    screen_info.iSize = sizeof(screen_info);
    ENGINE.pfnGetScreenInfo(&screen_info);
    if (screen_info.iWidth <= 0 || screen_info.iHeight <= 0) {
        return;
    }

    if (MatchRecorder::IsOverlaySwapped() != 0) {
        int tmp = slot1_side;
        slot1_side = slot2_side;
        slot2_side = tmp;
    }

    MatchRecorder::RefreshPlayers();

    for (int i = 1; i <= kMaxPlayers; i++) {
        hud_player_info_t pi{};
        const PlayerRecord &record = MatchRecorder::GetPlayer(i);
        int side;
        int slot;
        int connected = 0;
        int col;

        if (record.name[0] == 0) {
            continue;
        }

        ENGINE.pfnGetPlayerInfo(i, &pi);
        connected = static_cast<int>(pi.name != nullptr && pi.name[0] != 0 && pi.spectator == 0);
        side = record.side;
        if (connected != 0) {
            int live_side = MatchRecorder::GetPlayerSide(i);
            if (live_side == 1 || live_side == 2) {
                side = live_side;
            }
        }
        if (side != 1 && side != 2) {
            continue;
        }

        slot = HalfOverlaySlot(side);
        ClutchRow row{};
        row.slot = i;
        strncpy(row.name, record.name, sizeof(row.name) - 1);
        row.name[sizeof(row.name) - 1] = 0;
        const StatBucket slice = MatchRecorder::GetSlice(i, match_total);
        for (col = 0; col < 9; col++) {
            row.stats[col] = col < 4 ? slice.multi_kills[col] : slice.clutch_wins[col - 4];
        }

        if (slot == 1 && n1 < kMaxPlayers) {
            slot1[n1++] = row;
        } else if (slot == 2 && n2 < kMaxPlayers) {
            slot2[n2++] = row;
        }
    }

    row_h = static_cast<int>(ConVars::GetConVarFloat("general_font_size")) + 10;
    table_w = clutch_nick_w + (clutch_cols * clutch_stat_w);
    pad = 20;
    title_h = row_h;
    table_h = row_h * (kHalfRows + 1);
    gap = 22;
    panel_w = table_w + (pad * 2);
    panel_h = pad + title_h + title_h + table_h + gap + title_h + table_h + pad;
    panel_x = (screen_info.iWidth - panel_w) / 2;
    panel_y = (screen_info.iHeight - panel_h) / 2;
    y_offset = static_cast<int>(ConVars::GetConVarFloat("healthbar_font_yoffset"));

    HalfFillRect(panel_x, panel_y, panel_w, panel_h, 0, 0, 0, 128);
    HalfHLine(panel_x, panel_y, panel_w);
    HalfHLine(panel_x, panel_y + panel_h - 1, panel_w);
    HalfVLine(panel_x, panel_y, panel_h);
    HalfVLine(panel_x + panel_w - 1, panel_y, panel_h);

    name1 = ConVars::GetConVarString("team_1_name");
    name2 = ConVars::GetConVarString("team_2_name");
    if (name1 == nullptr || name1[0] == 0) {
        name1 = (char *) "Team 1";
    }
    if (name2 == nullptr || name2[0] == 0) {
        name2 = (char *) "Team 2";
    }

    table_x = panel_x + pad;
    y = panel_y + pad;
    font_general.Print(panel_x + (panel_w / 2), y + (row_h / 2) + y_offset, 255, 255, 255, 255,
                       FL_CENTER_X | FL_CENTER_Y, 0,
                       match_total != 0 ? (char *) "CLUTCH / TOTAL" : (char *) "CLUTCH / CURRENT");
    y += title_h;

    for (int team = 0; team < 2; team++) {
        ClutchRow *rows = team == 0 ? slot1 : slot2;
        int row_count = team == 0 ? n1 : n2;
        int side = team == 0 ? slot1_side : slot2_side;
        char *title = team == 0 ? name1 : name2;
        int title_r = 255;
        int title_g = 255;
        int title_b = 255;
        int row_r;
        int row_g;
        int row_b;

        if (n1 > kHalfRows && team == 0) {
            row_count = kHalfRows;
        }
        if (n2 > kHalfRows && team == 1) {
            row_count = kHalfRows;
        }

        HalfSideColor(side, &title_r, &title_g, &title_b);
        row_r = title_r;
        row_g = title_g;
        row_b = title_b;
        font_general.Print(table_x, y + (row_h / 2) + y_offset, title_r, title_g, title_b, 255, FL_CENTER_Y, 0, title);
        y += row_h;

        int text_y = y + (row_h / 2) + y_offset;
        HalfPrintStat(table_x + (clutch_nick_w / 2), text_y, (char *) "PLAYER");
        for (int col = 0; col < clutch_cols; col++) {
            HalfPrintStat(table_x + clutch_nick_w + (col * clutch_stat_w) + (clutch_stat_w / 2), text_y,
                          (char *) headers[col]);
        }

        for (int row_index = 0; row_index < kHalfRows; row_index++) {
            int row_y = y + ((row_index + 1) * row_h);
            HalfFillRect(table_x, row_y, table_w, row_h, row_r, row_g, row_b, 192);
            if (row_index >= row_count) {
                continue;
            }

            int row_text_y = row_y + (row_h / 2) + y_offset;
            font_general.Print(table_x + 6, row_text_y, 255, 255, 255, 255, FL_CENTER_Y, clutch_nick_w - 12,
                               rows[row_index].name);
            for (int col = 0; col < clutch_cols; col++) {
                std::array<char, 16> buf{};
                snprintf(buf.data(), buf.size(), "%d", rows[row_index].stats[col]);
                HalfPrintStat(table_x + clutch_nick_w + (col * clutch_stat_w) + (clutch_stat_w / 2), row_text_y,
                              buf.data());
            }
        }

        for (int r = 1; r <= kHalfRows; r++) {
            HalfHLine(table_x, y + (r * row_h), table_w);
        }
        HalfVLine(table_x + clutch_nick_w, y, table_h);
        for (int col = 1; col < clutch_cols; col++) {
            HalfVLine(table_x + clutch_nick_w + (col * clutch_stat_w), y, table_h);
        }
        y += table_h + gap;
    }
}

void WeaponSliceStat(const StatBucket &slice, const char *name, int *kills, int *headshots) {
    int i;

    *kills = 0;
    *headshots = 0;
    for (i = 0; i < slice.weapon_count; i++) {
        if (strcmp(slice.weapons[i].name, name) == 0) {
            *kills += slice.weapons[i].kills;
            *headshots += slice.weapons[i].headshots;
        }
    }
}

int CompareWeaponColumns(const void *a, const void *b) {
    const auto *wa = static_cast<const WeaponStat *>(a);
    const auto *wb = static_cast<const WeaponStat *>(b);
    if (wa->kills != wb->kills) {
        return wb->kills - wa->kills;
    }
    return strcmp(wa->name, wb->name);
}

void DrawWeaponBoard(int match_total) { // NOLINT(readability-function-cognitive-complexity)
    const int weapon_cols = 10;
    const int weapon_nick_w = 240;
    const int weapon_stat_w = 64;
    const int weapon_icon_h = 28;
    ClutchRow slot1[kMaxPlayers]; // NOLINT(modernize-avoid-c-arrays)
    ClutchRow slot2[kMaxPlayers]; // NOLINT(modernize-avoid-c-arrays)
    StatBucket all_players{};
    WeaponStat *columns = all_players.weapons;
    int column_count;
    int n1 = 0;
    int n2 = 0;
    int slot1_side = MatchRecorder::GetTeam1Side();
    int slot2_side = (slot1_side == 1) ? 2 : 1;
    int row_h;
    int table_w;
    int pad;
    int title_h;
    int table_h;
    int gap;
    int panel_w;
    int panel_h;
    int panel_x;
    int panel_y;
    int y_offset;
    int table_x;
    int y;
    char *name1;
    char *name2;

    screen_info.iSize = sizeof(screen_info);
    ENGINE.pfnGetScreenInfo(&screen_info);
    if (screen_info.iWidth <= 0 || screen_info.iHeight <= 0) {
        return;
    }

    if (MatchRecorder::IsOverlaySwapped() != 0) {
        int tmp = slot1_side;
        slot1_side = slot2_side;
        slot2_side = tmp;
    }

    MatchRecorder::RefreshPlayers();

    for (int i = 1; i <= kMaxPlayers; i++) {
        MatchRecorder::AddStats(&all_players, MatchRecorder::GetSlice(i, match_total));
    }
    column_count = all_players.weapon_count;

    if (column_count > 1) {
        qsort(columns, column_count, sizeof(WeaponStat), CompareWeaponColumns);
    }
    column_count = std::min(column_count, weapon_cols);

    for (int i = 1; i <= kMaxPlayers; i++) {
        hud_player_info_t pi{};
        const PlayerRecord &record = MatchRecorder::GetPlayer(i);
        int side;
        int slot;
        int connected = 0;

        if (record.name[0] == 0) {
            continue;
        }

        ENGINE.pfnGetPlayerInfo(i, &pi);
        connected = static_cast<int>(pi.name != nullptr && pi.name[0] != 0 && pi.spectator == 0);
        side = record.side;
        if (connected != 0) {
            int live_side = MatchRecorder::GetPlayerSide(i);
            if (live_side == 1 || live_side == 2) {
                side = live_side;
            }
        }
        if (side != 1 && side != 2) {
            continue;
        }

        slot = HalfOverlaySlot(side);
        ClutchRow row{};
        row.slot = i;
        strncpy(row.name, record.name, sizeof(row.name) - 1);
        row.name[sizeof(row.name) - 1] = 0;
        if (slot == 1 && n1 < kMaxPlayers) {
            slot1[n1++] = row;
        } else if (slot == 2 && n2 < kMaxPlayers) {
            slot2[n2++] = row;
        }
    }

    n1 = std::min(n1, kHalfRows);
    n2 = std::min(n2, kHalfRows);

    row_h = static_cast<int>(ConVars::GetConVarFloat("general_font_size")) + 10;
    table_w = weapon_nick_w + (weapon_cols * weapon_stat_w);
    pad = 20;
    title_h = row_h;
    table_h = row_h * (kHalfRows + 1);
    gap = 22;
    panel_w = table_w + (pad * 2);
    panel_h = pad + title_h + title_h + table_h + gap + title_h + table_h + pad;
    panel_x = (screen_info.iWidth - panel_w) / 2;
    panel_y = (screen_info.iHeight - panel_h) / 2;
    y_offset = static_cast<int>(ConVars::GetConVarFloat("healthbar_font_yoffset"));

    HalfFillRect(panel_x, panel_y, panel_w, panel_h, 0, 0, 0, 128);
    HalfHLine(panel_x, panel_y, panel_w);
    HalfHLine(panel_x, panel_y + panel_h - 1, panel_w);
    HalfVLine(panel_x, panel_y, panel_h);
    HalfVLine(panel_x + panel_w - 1, panel_y, panel_h);

    name1 = ConVars::GetConVarString("team_1_name");
    name2 = ConVars::GetConVarString("team_2_name");
    if (name1 == nullptr || name1[0] == 0) {
        name1 = (char *) "Team 1";
    }
    if (name2 == nullptr || name2[0] == 0) {
        name2 = (char *) "Team 2";
    }

    table_x = panel_x + pad;
    y = panel_y + pad;
    font_general.Print(panel_x + (panel_w / 2), y + (row_h / 2) + y_offset, 255, 255, 255, 255,
                       FL_CENTER_X | FL_CENTER_Y, 0,
                       match_total != 0 ? (char *) "WEAPON STATS / TOTAL" : (char *) "WEAPON STATS / CURRENT");
    y += title_h;

    for (int team = 0; team < 2; team++) {
        ClutchRow *rows = team == 0 ? slot1 : slot2;
        int row_count = team == 0 ? n1 : n2;
        int side = team == 0 ? slot1_side : slot2_side;
        char *title = team == 0 ? name1 : name2;
        int title_r = 255;
        int title_g = 255;
        int title_b = 255;
        int row_r;
        int row_g;
        int row_b;

        HalfSideColor(side, &title_r, &title_g, &title_b);
        row_r = title_r;
        row_g = title_g;
        row_b = title_b;
        font_general.Print(table_x, y + (row_h / 2) + y_offset, title_r, title_g, title_b, 255, FL_CENTER_Y, 0, title);
        y += row_h;

        int text_y = y + (row_h / 2) + y_offset;
        HalfPrintStat(table_x + (weapon_nick_w / 2), text_y, (char *) "PLAYER");
        for (int col = 0; col < column_count; col++) {
            int center_x = table_x + weapon_nick_w + (col * weapon_stat_w) + (weapon_stat_w / 2);
            Helpers::DrawSprite(center_x, y + (row_h / 2), columns[col].name, false, nullptr, 255, 255, 255,
                                weapon_icon_h);
        }

        for (int row_index = 0; row_index < kHalfRows; row_index++) {
            int row_y = y + ((row_index + 1) * row_h);
            HalfFillRect(table_x, row_y, table_w, row_h, row_r, row_g, row_b, 192);
            if (row_index >= row_count) {
                continue;
            }

            int row_text_y = row_y + (row_h / 2) + y_offset;
            const StatBucket slice = MatchRecorder::GetSlice(rows[row_index].slot, match_total);
            font_general.Print(table_x + 6, row_text_y, 255, 255, 255, 255, FL_CENTER_Y, weapon_nick_w - 12,
                               rows[row_index].name);
            for (int col = 0; col < column_count; col++) {
                std::array<char, 16> buf{};
                int kills;
                int headshots;
                WeaponSliceStat(slice, columns[col].name, &kills, &headshots);
                snprintf(buf.data(), buf.size(), "%d/%d", kills, headshots);
                HalfPrintStat(table_x + weapon_nick_w + (col * weapon_stat_w) + (weapon_stat_w / 2), row_text_y,
                              buf.data());
            }
        }

        for (int r = 1; r <= kHalfRows; r++) {
            HalfHLine(table_x, y + (r * row_h), table_w);
        }
        HalfVLine(table_x + weapon_nick_w, y, table_h);
        for (int col = 1; col < weapon_cols; col++) {
            HalfVLine(table_x + weapon_nick_w + (col * weapon_stat_w), y, table_h);
        }
        y += table_h + gap;
    }
}

int RatioBeats(int left_high, int left_low, int right_high, int right_low) {
    return static_cast<int>(left_high * right_low > right_high * left_low);
}

void DrawDominanceBoard(int match_total) { // NOLINT(readability-function-cognitive-complexity)
    const int dom_rows = 5;
    const int dom_cols = 5;
    const int dom_nick_w = 180;
    const int dom_col_w = 96;
    ClutchRow t_rows[kMaxPlayers]; // NOLINT(modernize-avoid-c-arrays)
    ClutchRow ct_rows[kMaxPlayers]; // NOLINT(modernize-avoid-c-arrays)
    int t_count = 0;
    int ct_count = 0;
    int row_h;
    int table_w;
    int pad;
    int title_h;
    int table_h;
    int panel_w;
    int panel_h;
    int panel_x;
    int panel_y;
    int y_offset;
    int table_x;
    int y;
    int best_dom_row = -1;
    int best_dom_high = 0;
    int best_dom_low = 1;
    int best_dom_kills = 0;
    int best_bal_row = -1;
    int best_bal_diff = 0;
    int best_bal_low = 1;
    int best_bal_kills = 0;

    screen_info.iSize = sizeof(screen_info);
    ENGINE.pfnGetScreenInfo(&screen_info);
    if (screen_info.iWidth <= 0 || screen_info.iHeight <= 0) {
        return;
    }

    MatchRecorder::RefreshPlayers();

    for (int i = 1; i <= kMaxPlayers; i++) {
        hud_player_info_t pi{};
        const PlayerRecord &record = MatchRecorder::GetPlayer(i);
        int side;
        int connected = 0;

        if (record.name[0] == 0) {
            continue;
        }

        ENGINE.pfnGetPlayerInfo(i, &pi);
        connected = static_cast<int>(pi.name != nullptr && pi.name[0] != 0 && pi.spectator == 0);
        side = record.side;
        if (connected != 0) {
            int live_side = MatchRecorder::GetPlayerSide(i);
            if (live_side == 1 || live_side == 2) {
                side = live_side;
            }
        }

        ClutchRow row{};
        row.slot = i;
        strncpy(row.name, record.name, sizeof(row.name) - 1);
        row.name[sizeof(row.name) - 1] = 0;
        if (side == 1 && t_count < kMaxPlayers) {
            t_rows[t_count++] = row;
        } else if (side == 2 && ct_count < kMaxPlayers) {
            ct_rows[ct_count++] = row;
        }
    }

    t_count = std::min(t_count, dom_rows);
    ct_count = std::min(ct_count, dom_cols);

    for (int row_index = 0; row_index < t_count; row_index++) {
        for (int col = 0; col < ct_count; col++) {
            int row_kills = MatchRecorder::GetPairKills(t_rows[row_index].slot, ct_rows[col].slot, match_total);
            int col_kills = MatchRecorder::GetPairKills(ct_rows[col].slot, t_rows[row_index].slot, match_total);
            int high = std::max(row_kills, col_kills);
            int low = std::max(std::min(row_kills, col_kills), 1);
            int kills = row_kills + col_kills;

            if (kills == 0) {
                continue;
            }
            if (best_dom_row < 0 || RatioBeats(high, low, best_dom_high, best_dom_low) != 0 ||
                (high * best_dom_low == best_dom_high * low && kills > best_dom_kills)) {
                best_dom_row = row_index;
                best_dom_high = high;
                best_dom_low = low;
                best_dom_kills = kills;
            }
            if (row_kills > 0 && col_kills > 0) {
                int diff = high - std::min(row_kills, col_kills);
                int bal_low = std::min(row_kills, col_kills);
                if (best_bal_row < 0 || RatioBeats(best_bal_diff, best_bal_low, diff, bal_low) != 0 ||
                    (diff * best_bal_low == best_bal_diff * bal_low && kills > best_bal_kills)) {
                    best_bal_row = row_index;
                    best_bal_diff = diff;
                    best_bal_low = bal_low;
                    best_bal_kills = kills;
                }
            }
        }
    }

    row_h = static_cast<int>(ConVars::GetConVarFloat("general_font_size")) + 10;
    table_w = dom_nick_w + (dom_cols * dom_col_w);
    pad = 20;
    title_h = row_h;
    table_h = row_h * (dom_rows + 1);
    panel_w = table_w + (pad * 2);
    panel_h = pad + title_h + table_h + pad;
    panel_x = (screen_info.iWidth - panel_w) / 2;
    panel_y = (screen_info.iHeight - panel_h) / 2;
    y_offset = static_cast<int>(ConVars::GetConVarFloat("healthbar_font_yoffset"));

    HalfFillRect(panel_x, panel_y, panel_w, panel_h, 0, 0, 0, 128);
    HalfHLine(panel_x, panel_y, panel_w);
    HalfHLine(panel_x, panel_y + panel_h - 1, panel_w);
    HalfVLine(panel_x, panel_y, panel_h);
    HalfVLine(panel_x + panel_w - 1, panel_y, panel_h);

    table_x = panel_x + pad;
    y = panel_y + pad;
    font_general.Print(panel_x + (panel_w / 2), y + (row_h / 2) + y_offset, 255, 255, 255, 255,
                       FL_CENTER_X | FL_CENTER_Y, 0,
                       match_total != 0 ? (char *) "DOMINANCE / TOTAL" : (char *) "DOMINANCE / CURRENT");
    y += title_h;

    int text_y = y + (row_h / 2) + y_offset;
    for (int col = 0; col < ct_count; col++) {
        font_general.Print(table_x + dom_nick_w + (col * dom_col_w) + (dom_col_w / 2), text_y, 255, 255, 255, 255,
                           FL_CENTER_X | FL_CENTER_Y, dom_col_w - 8, ct_rows[col].name);
    }

    for (int row_index = 0; row_index < dom_rows; row_index++) {
        int row_y = y + ((row_index + 1) * row_h);
        int row_text_y = row_y + (row_h / 2) + y_offset;
        if (row_index < t_count) {
            font_general.Print(table_x + 6, row_text_y, 255, 255, 255, 255, FL_CENTER_Y, dom_nick_w - 12,
                               t_rows[row_index].name);
        }
        for (int col = 0; col < dom_cols; col++) {
            int cell_x = table_x + dom_nick_w + (col * dom_col_w);
            if (row_index < t_count && col < ct_count) {
                std::array<char, 16> buf{};
                int row_kills = MatchRecorder::GetPairKills(t_rows[row_index].slot, ct_rows[col].slot, match_total);
                int col_kills = MatchRecorder::GetPairKills(ct_rows[col].slot, t_rows[row_index].slot, match_total);
                int high = std::max(row_kills, col_kills);
                int low = std::max(std::min(row_kills, col_kills), 1);
                int kills = row_kills + col_kills;
                int is_balance = 0;
                int is_dominance = 0;

                if (best_bal_row >= 0 && row_kills > 0 && col_kills > 0) {
                    int diff = high - std::min(row_kills, col_kills);
                    int bal_low = std::min(row_kills, col_kills);
                    is_balance =
                            static_cast<int>(diff * best_bal_low == best_bal_diff * bal_low && kills == best_bal_kills);
                }
                if (best_dom_row >= 0 && kills > 0) {
                    is_dominance =
                            static_cast<int>(high * best_dom_low == best_dom_high * low && kills == best_dom_kills);
                }
                if (is_balance != 0) {
                    HalfFillRect(cell_x, row_y, dom_col_w, row_h, 0, 128, 0, 192);
                } else if (is_dominance != 0) {
                    HalfFillRect(cell_x, row_y, dom_col_w, row_h, 168, 24, 4, 192);
                }

                snprintf(buf.data(), buf.size(), "%d/%d", row_kills, col_kills);
                HalfPrintStat(cell_x + (dom_col_w / 2), row_text_y, buf.data());
            }
        }
    }

    for (int r = 1; r <= dom_rows; r++) {
        HalfHLine(table_x, y + (r * row_h), table_w);
    }
    HalfVLine(table_x + dom_nick_w, y, table_h);
    for (int col = 1; col < dom_cols; col++) {
        HalfVLine(table_x + dom_nick_w + (col * dom_col_w), y, table_h);
    }
}

void Scoreboard::DrawHalf() { DrawBasicBoard(0); }

void Scoreboard::DrawTotal() { DrawBasicBoard(1); }

void Scoreboard::DrawHalfClutch() { DrawClutchBoard(0); }

void Scoreboard::DrawTotalClutch() { DrawClutchBoard(1); }

void Scoreboard::DrawHalfWeapons() { DrawWeaponBoard(0); }

void Scoreboard::DrawTotalWeapons() { DrawWeaponBoard(1); }

void Scoreboard::DrawHalfDominance() { DrawDominanceBoard(0); }

void Scoreboard::DrawTotalDominance() { DrawDominanceBoard(1); }
