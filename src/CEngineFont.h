#pragma once

#include "pch.h"

class CEngineFont {
public:
    static void Print(int x, int y, int r, int g, int b, BYTE flags, int maxlen, char *string);
};
