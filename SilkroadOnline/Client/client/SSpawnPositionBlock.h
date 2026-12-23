#pragma once

#include <windows.h>
#include <d3dx9math.h>                  // D3DXVECTOR3

// The 14-byte position block of the spawn and movement packets (CIGIDObject::ReadSpawnPosition and the
// CNetProcessIn stop / skill-position handlers read it; the ghost-user cheat SpawnGhostUsers builds one).
// No RTTI; name ours.
struct SSpawnPositionBlock
{
    D3DXVECTOR3 vPos;       // +0x00
    WORD        wHeading;   // +0x0C  0..65535 = one turn
    WORD        wPad;       // +0x0E  not part of the packet

    enum { PACKET_SIZE = 0x0E };

    // 0x8A67D0 (index SetPositionAndHeading): the position, and the heading fRadians (one turn added when
    // negative) as 16-bit units of a turn.
    void Set(const D3DXVECTOR3* pPos, float fRadians)
    {
        if ( fRadians < 0.0f )
            fRadians = (float)(fRadians + 6.2831854820251465);
        vPos = *pPos;
        const float fDegrees = (float)(fRadians * 57.295780181884766);
        wHeading = (WORD)(int)(fDegrees / 360.0 * 65535.0);
    }
};
C_ASSERT(offsetof(SSpawnPositionBlock, wHeading) == 0x0C);
C_ASSERT(sizeof(SSpawnPositionBlock) == 0x10);
