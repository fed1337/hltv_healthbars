#pragma once

#include "health_bar.h"

class ClassicHealthBar final : public HealthBar {
public:
    ClassicHealthBar(int x, int y, int width, int height, PlayerInfo info) : HealthBar(x, y, width, height, info) {}
    void Draw() override;

private:
    void DrawHPBar() override;
    void DrawHP() override;
    void DrawPlayerName() override;
    void DrawWeapon(BarColors color, bool is_doing_action) override;
    void DrawBackground() override;
};
