#pragma once

#include "textures.h"

class TopBar {
public:
    static void Draw();

private:
    static void DrawRoundTimer(int time);
    static void DrawTeam1(char *team);
    static void DrawTeam2(char *team);
    static void DrawTeam1Score(int score);
    static void DrawTeam2Score(int score);
    static void DrawTeam1Flag(HudTexture flag);
    static void DrawTeam2Flag(HudTexture flag);
    static void DrawBackground();
};
