#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString

class CIFStateSlot;

// SBuffViewerEntry (0x30, no RTTI; name ours): one icon of a CIFBuffViewer (the value of its two
// lists, list node 0x38). Constructor 0x7FB0F0 (the kind is left as it is), destructor 0x7FB070 (the
// name's own).
struct SBuffViewerEntry
{
    enum
    {
        KIND_SKILL    = 1,      // dwId: a skill id (GetStateIconPath / BuildBuffTooltip kinds)
        KIND_ABNORMAL = 2,      // dwId: one abnormal-state bit
        KIND_ITEM     = 3,      // dwId: an item id
        KIND_ITEM2    = 4,
    };

    // 0x7FB0F0
    SBuffViewerEntry()
        : byLevel(0)
        , dwId(0)
        , bBuff(1)
        , dwRemainingSeconds(0)
        , pSlot(NULL)
    {
    }

    BYTE           byKind;              // +0x00 KIND_*
    BYTE           byLevel;             // +0x01 the abnormal state's level (0: none shown)
    BYTE           abyPad02[2];         // +0x02
    DWORD          dwId;                // +0x04 skill id / state bit / item id
    BYTE           bBuff;               // +0x08 1: in the buff list, 0: in the state list
    BYTE           abyPad09[3];         // +0x09
    LString        strTargetName;       // +0x0C the script effect's target (tooltip "targetting" line)
    DWORD          dwRemainingSeconds;  // +0x28 COS buffs: the time left (tooltip)
    CIFStateSlot*  pSlot;               // +0x2C the icon window
};

C_ASSERT(offsetof(SBuffViewerEntry, dwId)               == 0x04);
C_ASSERT(offsetof(SBuffViewerEntry, bBuff)              == 0x08);
C_ASSERT(offsetof(SBuffViewerEntry, strTargetName) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(SBuffViewerEntry, dwRemainingSeconds) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(SBuffViewerEntry, pSlot) == (sizeof(void*) == 8 ? 56 : 0x2C));
C_ASSERT(sizeof(SBuffViewerEntry) == (sizeof(void*) == 8 ? 64 : 0x30));
