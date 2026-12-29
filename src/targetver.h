#pragma once

// Keep the Windows target aligned with CMake: WINVER / _WIN32_WINNT = 0x0601.
#include <WinSDKVer.h>

#ifndef WINVER
#define WINVER 0x0601
#endif

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif

#include <SDKDDKVer.h>
