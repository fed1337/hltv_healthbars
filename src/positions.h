#pragma once

struct Pos {
    int x;
    int y;
};

struct Positions {
    Pos topbar_pos, flag_1_pos, flag_2_pos, round_timer_pos, team_1_team_score_pos, team_2_team_score_pos,
            team_1_name_pos, team_2_name_pos;

    Pos *ct_positions;
    Pos *t_positions;
};

extern Positions positions;
