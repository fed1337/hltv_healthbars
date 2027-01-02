#include "pch.h"
#include <array>
#include "dllmain.h"
#include "load_png.h"
#include "snabbmakaroner.h"
#include "weapon_icons.h"

namespace {
    // The engine numbers its textures itself and never calls glGenTextures, so generated IDs can be overwritten.
    constexpr GLuint kFirstTextureId = 0x48490000;

    struct Icon {
        const char *name;
        bool can_mirror; // false for icons with text
        int width;
        int height;
    };

    std::array<Icon, 32> icons = {{
            {"glock18", true, 0, 0},    {"usp", true, 0, 0},        {"p228", true, 0, 0},
            {"deagle", true, 0, 0},     {"elite", true, 0, 0},      {"fiveseven", true, 0, 0},
            {"mac10", true, 0, 0},      {"tmp", true, 0, 0},        {"mp5", true, 0, 0},
            {"ump45", true, 0, 0},      {"p90", true, 0, 0},        {"m3", true, 0, 0},
            {"xm1014", true, 0, 0},     {"famas", true, 0, 0},      {"galil", true, 0, 0},
            {"ak47", true, 0, 0},       {"m4a1", true, 0, 0},       {"sg552", true, 0, 0},
            {"aug", true, 0, 0},        {"scout", true, 0, 0},      {"awp", true, 0, 0},
            {"g3sg1", true, 0, 0},      {"sg550", true, 0, 0},      {"m249", true, 0, 0},
            {"hegrenade", false, 0, 0}, {"flashbang", false, 0, 0}, {"smokegrenade", false, 0, 0},
            {"knife", true, 0, 0},      {"shield", true, 0, 0},     {"c4", true, 0, 0},
            {"defuser", true, 0, 0},    {"skull", true, 0, 0},
    }};

    bool icons_loaded = false;

    auto FindIcon(const char *name) -> int {
        for (size_t i = 0; i < icons.size(); i++) {
            if (strcmp(icons[i].name, name) == 0) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }
} // namespace

void LoadWeaponIcons() {
    int loaded = 0;

    glPushAttrib(GL_TEXTURE_BIT);
    for (size_t i = 0; i < icons.size(); i++) {
        Icon &icon = icons[i];
        std::array<char, MAX_PATH> path{};
        snprintf(path.data(), path.size(), "%sicons\\%s.png", plugin_path, icon.name);

        icon.width = 0;
        icon.height = 0;
        if (LoadPngTextureAs(path.data(), &icon.width, &icon.height, kFirstTextureId + static_cast<GLuint>(i))) {
            loaded++;
        }
    }
    glPopAttrib();

    icons_loaded = true;
    CONPRINTF("Weapon icons: %d of %d loaded, stock sprites for the rest\r\n", loaded, static_cast<int>(icons.size()));
}

void EnsureWeaponIconsLoaded() {
    if (!icons_loaded) {
        LoadWeaponIcons();
    }
}

auto ResolveWeaponIcon(const char *name) -> const char * {
    if (strcmp(name, "mp5navy") == 0) {
        return "mp5";
    }
    if (strcmp(name, "grenade") == 0) { // kill message
        return "hegrenade";
    }

    const int index = FindIcon(name);
    return index == -1 ? "skull" : icons[index].name;
}

auto DrawWeaponIcon(const char *icon, int x, int y, int height, bool mirrored, int r, int g, int b) -> bool {
    const int index = FindIcon(icon);
    if (index == -1 || icons[index].height == 0) {
        return false;
    }

    const int width = height * icons[index].width / icons[index].height;
    const int half_width = width / 2;
    const int half_height = height / 2;
    const auto left = static_cast<float>(x - half_width);
    const auto top = static_cast<float>(y - half_height);
    const float right = left + static_cast<float>(width);
    const float bottom = top + static_cast<float>(height);

    const bool flip = mirrored && icons[index].can_mirror;
    const float u_left = flip ? 1.F : 0.F;
    const float u_right = 1.F - u_left;

    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, kFirstTextureId + static_cast<GLuint>(index));
    glDisable(GL_ALPHA_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glColor4ub(static_cast<GLubyte>(r), static_cast<GLubyte>(g), static_cast<GLubyte>(b), 255);

    glBegin(GL_QUADS);
    glTexCoord2f(u_left, 0.F);
    glVertex2f(left, top);
    glTexCoord2f(u_right, 0.F);
    glVertex2f(right, top);
    glTexCoord2f(u_right, 1.F);
    glVertex2f(right, bottom);
    glTexCoord2f(u_left, 1.F);
    glVertex2f(left, bottom);
    glEnd();

    glPopAttrib();
    return true;
}
