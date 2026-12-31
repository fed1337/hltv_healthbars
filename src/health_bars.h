#pragma once

struct PlayerInfo {
    char *weapon;
    char *model;
    char *name;
    int team;
    int hp;
    int sequence;
    bool kit_bomb;
};

class HealthBars {
public:
    static void Draw();
};
