#pragma once

#include <windows.h>    // BYTE, WORD, DWORD, C_ASSERT
#include <stddef.h>     // offsetof

// SQuestStateRecord (0x14 bytes, a stack record): one quest-state entry of the local character's
// spawn packet (CICPlayer::ReadQuestData 0x9D9830) or of the packets 0x30D6 / 0x30D7, handed to
// CQuestManager::UpdateQuestState (0x8B9B00) through CICPlayer::UpdateQuestState.
struct SQuestStateRecord
{
    // Bits of byFlags.
    enum
    {
        FLAG_HAS_EXTRA = 0x02,  // dwExtra follows in the stream
    };

    BYTE  byFlags;          // +0x00
    BYTE  byState;          // +0x01
    WORD  wValue;           // +0x02
    DWORD adwPosition[3];   // +0x04 outdoors the float position; in a dungeon region (id bit 15) one
                            //       stream WORD in the low half of each dword
    DWORD dwExtra;          // +0x10 FLAG_HAS_EXTRA
};
C_ASSERT(offsetof(SQuestStateRecord, adwPosition) == 0x04);
C_ASSERT(offsetof(SQuestStateRecord, dwExtra)     == 0x10);
C_ASSERT(sizeof(SQuestStateRecord) == 0x14);
