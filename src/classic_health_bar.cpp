#include "pch.h"
#include <array>
#include "classic_health_bar.h"
#include "con_vars.h"
#include "font.h"
#include "helpers.h"
#include "drawing.h"
#include "strip_tags.h"

const BarColors kColorT = {168, 24, 4, 192};
const BarColors kColorCt = {4, 24, 168, 192};
const BarColors kColorBg = {0, 0, 0, 128};
const BarColors kColorAction = {255, 128, 0, 255};

const int kHpSectionWidth = 42;
const int kAccentWidth = 8;
const int kSpriteGap = 36; // bar edge to the center of a 64x32 weapon icon
const int kItemGap = 52; // weapon center to the center of the bomb or kit
const int kSkullHeight = 24;

void ClassicHealthBar::Draw() {
    DrawBackground();
    DrawHPBar();

    BarColors active_color = {255, 255, 255, 255}; // Default White
    bool is_doing_action = false;

    if (info_.sequence == kSequenceReload || info_.sequence == kSequenceArmC4) {
        active_color = kColorAction;
        is_doing_action = true;
    };

    DrawWeapon(active_color, is_doing_action);
    DrawHP();
    DrawPlayerName();
}

void ClassicHealthBar::DrawHPBar() {
    auto percentage = static_cast<float>(info_.hp);
    if (info_.hp > 100) {
        percentage = 100.F;
    }
    if (info_.hp < 0) {
        percentage = 0.F;
    }
    percentage /= 100.F;

    // Bar width is total width minus the reserved HP section
    this->health_width_ =
            static_cast<int>(percentage * (static_cast<float>(this->width_) - static_cast<float>(kHpSectionWidth)));

    if (info_.team == 1) { // T: Fills Left -> Right
        FillRgba(this->x_ + kHpSectionWidth, this->y_, health_width_, this->height_, kColorT.r, kColorT.g, kColorT.b,
                 kColorT.a);
    } else { // CT: Fills Right -> Left
        FillRgba(this->x_ + (this->width_ - kHpSectionWidth - health_width_), this->y_, health_width_, this->height_,
                 kColorCt.r, kColorCt.g, kColorCt.b, kColorCt.a);
    }
}

void ClassicHealthBar::DrawHP() {
    int center_x = (info_.team == 1) ? (this->x_ + (kHpSectionWidth / 2) + 4)
                                     : (this->x_ + this->width_ - (kHpSectionWidth / 2) - 4);

    if (info_.hp > 0) {
        std::array<char, 16> health_text{};
        snprintf(health_text.data(), health_text.size(), "%d", info_.hp);
        float y_offset = static_cast<float>(this->y_) + (static_cast<float>(this->height_) / 2.0F) +
                         ConVars::GetConVarFloat("healthbar_font_yoffset");
        font_health_bar.Print(center_x, static_cast<int>(y_offset), 255, 255, 255, 255,
                              FL_CENTER_X | FL_CENTER_Y | FL_BACKDROP, 0, health_text.data());
    } else {
        int center_y = this->y_ + (this->height_ / 2);
        Helpers::DrawSprite(center_x, center_y, (char *) "smallskull", false, nullptr, 255, 255, 255, kSkullHeight);
    }
}

void ClassicHealthBar::DrawPlayerName() {
    std::array<char, 64> buffer{};
    StripTags(buffer.data(), buffer.size(), info_.name);
    const int half_height = this->height_ / 2;
    float y_offset = static_cast<float>(this->y_ + half_height) + ConVars::GetConVarFloat("healthbar_font_yoffset");

    if (info_.team == 1) {
        font_health_bar.Print(this->x_ + kHpSectionWidth + kAccentWidth, (int) y_offset, 255, 255, 255, 255,
                              FL_CENTER_Y | FL_BACKDROP, 124, buffer.data());
    } else {
        font_health_bar.Print(this->x_ + this->width_ - kHpSectionWidth - kAccentWidth, (int) y_offset, 255, 255, 255,
                              255, FL_RIGHT | FL_CENTER_Y | FL_BACKDROP, 124, buffer.data());
    }
}

void ClassicHealthBar::DrawWeapon(BarColors color, bool is_doing_action) {
    if (info_.hp <= 0) {
        return;
    }

    bool is_holding_c4 = (strcmp(info_.weapon, "c4") == 0);
    color = {255, 255, 255, 255};

    if (info_.sequence == kSequenceReload || info_.sequence == kSequenceArmC4) {
        color = kColorAction;
    }
    if (info_.team == 1) { // T: Left side
        Helpers::DrawSprite(this->x_ + this->width_ + kSpriteGap, this->y_ + (this->height_ / 2), info_.weapon, false,
                            nullptr, color.r, color.g, color.b);
        if (info_.kit_bomb && !is_holding_c4) {
            Helpers::DrawSprite(this->x_ + this->width_ + kSpriteGap + kItemGap, this->y_ + (this->height_ / 2),
                                (char *) "c4", false, nullptr, 255, 255, 255);
        }
    } else { // CT: Right side
        Helpers::DrawSprite(this->x_ - kSpriteGap, this->y_ + (this->height_ / 2), info_.weapon, true, nullptr, color.r,
                            color.g, color.b);
        if (info_.kit_bomb) {
            Helpers::DrawSprite(this->x_ - kSpriteGap - kItemGap, this->y_ + (this->height_ / 2), (char *) "defuser",
                                true, nullptr, 255, 255, 255);
        }
    }
}

void ClassicHealthBar::DrawBackground() {
    if (info_.team == 1) {
        // Vertical Accent Bar
        FillRgba(this->x_, this->y_, kAccentWidth, this->height_, kColorT.r, kColorT.g, kColorT.b, 255);
        // HP BG (The black box behind numbers)
        FillRgba(this->x_ + kAccentWidth, this->y_, kHpSectionWidth - kAccentWidth, this->height_, 0, 0, 0, 192);
        // Main Bar BG
        FillRgba(this->x_ + kHpSectionWidth, this->y_, this->width_ - kHpSectionWidth, this->height_, kColorBg.r,
                 kColorBg.g, kColorBg.b, kColorBg.a);
        // Border
        // DrawBox(this->x_, this->y_, this->width_, this->height_, 1, kColorT.r, kColorT.g, kColorT.b, 255);
    } else {
        // Vertical Accent Bar
        FillRgba(this->x_ + this->width_ - kAccentWidth, this->y_, kAccentWidth, this->height_, kColorCt.r, kColorCt.g,
                 kColorCt.b, 255);
        // HP BG
        FillRgba(this->x_ + this->width_ - kHpSectionWidth, this->y_, kHpSectionWidth - kAccentWidth, this->height_, 0,
                 0, 0, 192);
        // Main Bar BG
        FillRgba(this->x_, this->y_, this->width_ - kHpSectionWidth, this->height_, kColorBg.r, kColorBg.g, kColorBg.b,
                 kColorBg.a);
        // Border
        // DrawBox(this->x_, this->y_, this->width_, this->height_, 1, kColorCt.r, kColorCt.g, kColorCt.b, 255);
    }
}
