#include "pch.h"
#include <array>
#include "con_vars.h"
#include "font.h"
#include "helpers.h"
#include "top_bar.h"
#include "drawing.h"
#include "match_recorder.h"
#include "dllmain.h"
#include "hud_globals.h"
#include "positions.h"
#include "textures.h"

void TopBar::Draw() {
    DrawBackground();
    DrawRoundTimer(hud_vars.round_time);
    DrawTeam1(hud_vars.clan_names[0]);
    DrawTeam2(hud_vars.clan_names[1]);
    DrawTeam1Score(static_cast<int>(ConVars::GetConVarFloat("team_1_score")));
    DrawTeam2Score(static_cast<int>(ConVars::GetConVarFloat("team_2_score")));
    DrawTeam1Flag(hud_vars.team1_flag);
    DrawTeam2Flag(hud_vars.team2_flag);
}

void TopBar::DrawRoundTimer(int time) {
    if (ConVars::GetConVarFloat("enable_roundtimer") != 1) {
        return;
    }

    std::array<char, 32> round_time_text{};
    snprintf(round_time_text.data(), round_time_text.size(), "%d:%02d", time / 60, time % 60);

    int center_x = positions.round_timer_pos.x;
    int center_y = positions.round_timer_pos.y - 18;
    int gap = 54;

    int icon_x = center_x - gap;

    if (hud_vars.bomb_planted) {
        Helpers::DrawSprite(icon_x, positions.round_timer_pos.y - 6, (char *) "c4", false, nullptr, 255, 255, 255);
        font_round_timer.Print(positions.round_timer_pos.x, positions.round_timer_pos.y, 168, 24, 4, 255,
                               FL_CENTER_X | FL_BACKDROP, 0, round_time_text.data());
    } else {
        if (hud_vars.timer_icon.tex_id != 0) {
            DrawTexture(hud_vars.timer_icon, icon_x, center_y, 255, FL_NONE);
        }
        font_round_timer.Print(positions.round_timer_pos.x, positions.round_timer_pos.y, 255, 255, 255, 255,
                               FL_CENTER_X | FL_BACKDROP, 0, round_time_text.data());
    }
}

void TopBar::DrawTeam1(char *team) {
    if (team != nullptr) {
        font_team_names.Print(positions.team_1_name_pos.x, positions.team_1_name_pos.y, 255, 255, 255, 255,
                              FL_CENTER_X | FL_BACKDROP, 0, team);
    }
}
void TopBar::DrawTeam2(char *team) {
    if (team != nullptr) {
        font_team_names.Print(positions.team_2_name_pos.x, positions.team_2_name_pos.y, 255, 255, 255, 255,
                              FL_CENTER_X | FL_BACKDROP, 0, team);
    }
}

void TopBar::DrawTeam1Score(int score) {
    std::array<char, 16> score_text{};
    int color = MatchRecorder::IsRecording() != 0 ? 255 : 160;
    snprintf(score_text.data(), score_text.size(), "%d", score);
    font_team_score.Print(positions.team_1_team_score_pos.x, positions.team_1_team_score_pos.y, color, color, color,
                          255, FL_CENTER_X | FL_BACKDROP, 0, score_text.data());
}
void TopBar::DrawTeam2Score(int score) {
    std::array<char, 16> score_text{};
    int color = MatchRecorder::IsRecording() != 0 ? 255 : 160;
    snprintf(score_text.data(), score_text.size(), "%d", score);
    font_team_score.Print(positions.team_2_team_score_pos.x, positions.team_2_team_score_pos.y, color, color, color,
                          255, FL_CENTER_X | FL_BACKDROP, 0, score_text.data());
}
void TopBar::DrawTeam1Flag(HudTexture flag) {
    if (flag.tex_id != 0) {
        DrawTexture(flag, positions.flag_1_pos.x, positions.flag_1_pos.y, 255.F, FL_NONE);
    }
}
void TopBar::DrawTeam2Flag(HudTexture flag) {
    if (flag.tex_id != 0) {
        DrawTexture(flag, positions.flag_2_pos.x, positions.flag_2_pos.y, 255.F, FL_NONE);
    }
}
void TopBar::DrawBackground() {
    FillRgba(positions.topbar_pos.x, positions.topbar_pos.y, (int) ConVars::GetConVarFloat("topbar_width"),
             (int) ConVars::GetConVarFloat("topbar_height"), 0, 0, 0, 128);
}
