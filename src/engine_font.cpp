#include "pch.h"
#include <array>
#include "engine_font.h"
#include "font.h"
#include "snabbmakaroner.h"

void EngineFont::Print(int x, int y, int r, int g, int b, BYTE flags, int maxlen, char *string) {
    int drawlen = 0;
    int cheight = 0;

    std::array<char, 256> buffer{};
    snprintf(buffer.data(), buffer.size(), "%s", string);

    ENGINE.pfnDrawConsoleStringLen(buffer.data(), &drawlen, &cheight);

    y -= cheight; // x & y coordinates specify the bottom, not top

    while (maxlen != 0 && drawlen > 0 && drawlen > maxlen) {
        buffer[strlen(buffer.data()) - 1] = '\0';
        ENGINE.pfnDrawConsoleStringLen(buffer.data(), &drawlen, &cheight);
    }

    if ((flags & FL_CENTER_X) != 0) {
        x -= (drawlen / 2);
    }
    if ((flags & FL_CENTER_Y) != 0) {
        y += cheight / 2;
    }
    if ((flags & FL_RIGHT) != 0) {
        x -= drawlen;
    }

    ENGINE.pfnDrawSetTextColor(static_cast<float>(r) / 255.F, static_cast<float>(g) / 255.F,
                               static_cast<float>(b) / 255.F);
    ENGINE.pfnDrawConsoleString(x, y, buffer.data());
}
