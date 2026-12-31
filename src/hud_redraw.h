#pragma once

void ReinitializeFonts();

auto HookHudRedraw(float frame_time, int arg) -> int;

extern bool reinitialize_fonts;
