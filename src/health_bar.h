#pragma once

#include "health_bars.h"

// Move shared UI structs to the base class
struct BarColors {
    int r, g, b, a;
};

class HealthBar {
public:
    HealthBar(int x, int y, int width, int height, PlayerInfo info) :
        x_(x), y_(y), width_(width), height_(height), info_(info), health_width_(0) {}
    virtual ~HealthBar() = default;
    virtual void Draw() = 0;

protected:
    int x_, y_, width_, height_;
    int health_width_;
    PlayerInfo info_;
    virtual void DrawHPBar() = 0;
    virtual void DrawHP() = 0;
    virtual void DrawPlayerName() = 0;
    virtual void DrawBackground() = 0;
    virtual void DrawWeapon(BarColors dye, bool is_doing_action) = 0;
};
