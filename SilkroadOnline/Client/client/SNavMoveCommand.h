#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

class CMsgStreamBuffer;

// SNavMoveCommand: the movement request CNavigationDeadreckon builds on the stack and writes into the
// move packets 0x7021 (the local player) / 0x70C5 (a COS, after its id and kind 1). Either a
// destination (bToPosition: region and whole-unit position) or a heading. No RTTI, name ours.
struct SNavMoveCommand
{
    // 0x9EBBF0 (index SerializeMoveCommand): bToPosition (and byFlag01 with bWriteFlag), then the
    // region and the position - three words in a field region, three dwords in a dungeon (negative
    // region) - or the heading kind and the heading as a word (0..65535 for 0..360 degrees).
    void Serialize(CMsgStreamBuffer* pMsg, int bWriteFlag) const;

    // The heading word of the packets: fRadians in degrees, scaled to 0..65535 (inlined).
    static WORD AngleToWord(float fRadians)
    {
        const float fDegrees = (float)(fRadians * 57.295780181884766);
        return (WORD)(int)(fDegrees / 360.0 * 65535.0);
    }

    BYTE  bToPosition;      // +0x00 1: move to the position, 0: turn to fHeading
    BYTE  byFlag01;         // +0x01 written only with bWriteFlag (never set by the senders)
    WORD  wRegion;          // +0x02 the region of the destination
    int   nX;               // +0x04 the destination in whole units
    int   nY;               // +0x08
    int   nZ;               // +0x0C
    float fHeading;         // +0x10 the heading (radians, already turned by -PI/2)
    BYTE  byHeadingKind;    // +0x14 1 (the senders' only value)
    BYTE  abyPad15[3];
};

C_ASSERT(sizeof(SNavMoveCommand) == 0x18);
C_ASSERT(offsetof(SNavMoveCommand, wRegion)       == 0x02);
C_ASSERT(offsetof(SNavMoveCommand, nX)            == 0x04);
C_ASSERT(offsetof(SNavMoveCommand, fHeading)      == 0x10);
C_ASSERT(offsetof(SNavMoveCommand, byHeadingKind) == 0x14);
