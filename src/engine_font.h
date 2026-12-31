#pragma once

#include "pch.h"

class EngineFont {
public:
    static void Print(int x, int y, int r, int g, int b, BYTE flags, int maxlen, char *string);
};
