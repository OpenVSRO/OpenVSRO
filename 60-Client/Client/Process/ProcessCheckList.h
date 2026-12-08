#pragma once

#include "BSLib/PoolStl.h"        // LVector
#include "SProcessCheckEntry.h"

// The client's process check list (globals of a free module; names ours). Nothing in the binary fills
// it; the game process empties it when it starts (ClearProcessCheckList).

// 0x0110D640: the entries (the vector's first / last / end at 0x0110D644 / 648 / 64C).
extern LVector<SProcessCheckEntry>::Type g_vecProcessCheckEntries;
// 0x0110D63C: the entry the next check looks at.
extern DWORD g_dwProcessCheckCursor;

// 0xB3FAF0 (index ResetMissionEntries): empty the list and restart the cursor. The original takes two
// unused arguments (CPSMission::OnCreate pushes its media file manager).
void ClearProcessCheckList();
