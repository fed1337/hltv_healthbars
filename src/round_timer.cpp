#include "pch.h"
#include "dllmain.h"
#include "hud_globals.h"
#include "round_timer.h"

DWORD current_tick;
DWORD previous_tick;
int elapsed_ticks;

void Tick() {
    previous_tick = current_tick;
    current_tick = GetTickCount();

    int difference = static_cast<int>(current_tick - previous_tick);

    elapsed_ticks += difference;

    if (elapsed_ticks >= 1000) {
        if (hud_vars.round_time > 0) {
            hud_vars.round_time--;
        } else {
            hud_vars.round_time = 0;
        }

        elapsed_ticks = 0;
    }
}
