#pragma once

#include <windows.h>

// 0x9E18F0 (free, cdecl; index FindNearestItemId): the GID of the nearest dropped item (CIItem) within
// 50 world units of the local player that nobody is picking up; 0 when there is none (CGInterface's
// pick-up hotkey).
DWORD FindNearestItemId();
