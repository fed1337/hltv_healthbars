#include "pch.h"
#include "dllmain.h"
#include "hud_globals.h"
#include "round_timer.h"

DWORD currentTick;
DWORD previousTick;
int elapsedTicks;

void Tick() {
    previousTick = currentTick;
    currentTick = GetTickCount();

    int difference = static_cast<int>(currentTick - previousTick);

    elapsedTicks += difference;

    if (elapsedTicks >= 1000) {
        if (g_HUD_Vars.iRoundTime > 0) {
            g_HUD_Vars.iRoundTime--;
        } else {
            g_HUD_Vars.iRoundTime = 0;
        }

        elapsedTicks = 0;
    }
}
