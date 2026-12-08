#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include <d3dx9math.h>        // D3DXVECTOR3

// SConsoleWaypoint: a GM waypoint of the debug console ("AddWP" / "DelWP" / "WP"), kept by name in
// CIFConsole::m_mapWaypoints (hash node 56 bytes: the LWString key, then these 20 bytes) and stored
// as is (fwrite of the 20 bytes) in <GamePath>\Setting\gmwpfort.dat. The old gmwp.dat file held
// only the first 16 bytes (the area id then reads as 1). "WP" sends the three fields as the GM warp
// command. No RTTI; the name is ours.
struct SConsoleWaypoint
{
    WORD        wRegionId;      // +0x00
    WORD        wPad02;         // +0x02
    D3DXVECTOR3 vPos;           // +0x04 position inside the region
    WORD        wAreaId;        // +0x10 CICPlayer::GetAreaId when added
    WORD        wPad12;         // +0x12
};
C_ASSERT(sizeof(SConsoleWaypoint) == 0x14);
C_ASSERT(offsetof(SConsoleWaypoint, vPos)    == 0x04);
C_ASSERT(offsetof(SConsoleWaypoint, wAreaId) == 0x10);
