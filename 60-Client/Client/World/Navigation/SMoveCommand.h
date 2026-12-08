#pragma once

#include <windows.h>
#include <stddef.h>      // offsetof
#include <d3dx9math.h>   // D3DXVECTOR3

// SMoveCommand: one queued walk of a script character (CICScriptObj::m_moveCommands). POD, 0x14 bytes,
// from the pool g_poolMoveCommand (CMemPool<"S10003", SMoveCommand, 100, 1> at 0xEF1D38): filled by
// QueueMoveCommand (0x9E4C20), run by ExecuteNextMoveCommand (0x9E4B70).
struct SMoveCommand
{
    // Bits of byFlags.
    enum
    {
        MOVE_REPEAT = 0x01,       // back to the end of the queue once started (a patrol loop)
    };

    BYTE         byFlags;         // +0x00 MOVE_*
    BYTE         byPad01;         // +0x01
    WORD         wRegionId;       // +0x02 region of vPos
    D3DXVECTOR3  vPos;            // +0x04 region-local destination
    DWORD        dwDelayMs;       // +0x10 wait before this command runs (SetMovementState)
};

C_ASSERT(offsetof(SMoveCommand, wRegionId) == 0x02);
C_ASSERT(offsetof(SMoveCommand, vPos)      == 0x04);
C_ASSERT(offsetof(SMoveCommand, dwDelayMs) == 0x10);
C_ASSERT(sizeof(SMoveCommand) == 0x14);
