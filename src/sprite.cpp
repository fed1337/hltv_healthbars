#include "pch.h"
#include <array>
#include "helpers.h"
#include "dllmain.h"
#include "snabbmakaroner.h"
#include "sprite.h"

int sprite_count = 0;

void LoadSprites() {
    using namespace std;

    std::array<char, MAX_PATH> sprite_path{};
    snprintf(sprite_path.data(), sprite_path.size(), "%s%s", plugin_path, "sprites.txt");

    if (!Helpers::FileExists(sprite_path.data())) {
        CONPRINTF("Couldn't find sprites.txt. \r\n");
        return;
    }

    ifstream ifs;

    int lines = 0;
    sprite_count = 0;

    ifs.open(sprite_path.data());

    if (!ifs.is_open()) {
        printf("Couldn't open file sprites.txt\r\n");
        return;
    }

    while (ifs.good()) {
        char c = static_cast<char>(ifs.get());
        if (c == '\n') {
            lines++;
        }
    }
    lines++;

    ifs.close();

    FILE *fp = fopen(sprite_path.data(), "r");
    if (fp == nullptr) {
        CONPRINTF("Couldn't open file sprites.txt\r\n");
        return;
    }

    sprites = new SpriteData[lines]();

    int i = 0;
    while (i < lines) {
        SpriteData &sprite = sprites[i];
        // The widths leave room for the terminator in the 64-byte fields.
        if (fscanf(fp, "%63s %d %63s %d %d %d %d", sprite.sprite_name, &sprite.res, sprite.sprite_file, &sprite.rc.left,
                   &sprite.rc.right, &sprite.rc.top, &sprite.rc.bottom) != 7) {
            break;
        }

        /*CONPRINTF("== Sprite loaded ==\r\n");

        CONPRINTF("%s %d %s %d %d %d %d\r\n",
            sprites[i].sprite_name,
            sprites[i].res,
            sprites[i].sprite_file,
            sprites[i].rc.left,
            sprites[i].rc.right,
            sprites[i].rc.top,
            sprites[i].rc.bottom);

        CONPRINTF("===================\r\n");*/

        i++;
    }

    fclose(fp);
    sprite_count = i;
}

void InitializeSprites() {
    if (sprites == nullptr) {
        CONPRINTF("Could not initialize sprites, null pointer \r\n");
        return;
    }
    for (int i = 0; i < sprite_count; i++) {
        // A name too long for the path is cut off, so SPR_Load fails for that entry.
        std::array<char, 64> buffer{};
        snprintf(buffer.data(), buffer.size(), "sprites/%s.spr", sprites[i].sprite_file);
        sprites[i].sprite_handle = ENGINE.pfnSPR_Load(buffer.data());
    }
    CONPRINTF("Sprites initialized \r\n");
}


auto GetSpriteIndex(char *sprite_name) -> int {
    for (int i = 0; i < sprite_count; i++) {
        if (sprites[i].res == 640 && (strstr(sprites[i].sprite_name, sprite_name) != nullptr))
        // note: these don't have the path and .spr added
        {
            return i;
        }
    }

    return -1;
}
