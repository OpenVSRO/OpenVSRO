#pragma once

#include <windows.h>
#include <stddef.h>                         // offsetof

#include "BSLib/PoolStl.h"                  // LString, LList, LVector
#include "client/SItemOptAbilityInfo.h"

// SItemOptAbilityRecord: the record of CGlobalDataManager's map at +0x66C (refskillbyitemoptleveldata,
// data type 74 of LoadData: operator new(0x8CC), ctor 0x8C0480, SetSlot 0x8BF650; destructor
// 0x8C05D0). One per key of column 3; column 4 picks the slot of the row. No vptr, name ours; the
// head (+0x00..+0xD3) is filled by no ported body.
struct SItemOptAbilityRecord
{
    // A slot of the record: the slot index of the row and its column 2 (copied as one 8-byte pair;
    // the three bytes after byIndex are the loader's stack residue).
    struct SSlot
    {
        BYTE    byIndex;        // +00
        BYTE    abyPad01[3];
        DWORD   dwValue;        // +04
    };

    enum { SLOT_COUNT = 255 };

    // 0x8C0480: the containers and strings empty, the rest zero.
    SItemOptAbilityRecord();

    // 0x8BF650 (index SetSlotPair)
    void SetSlot(const SSlot* pSlot, BYTE byIndex)
    {
        if (byIndex < SLOT_COUNT)
            aSlots[byIndex] = *pSlot;
    }

    // 0x8BF680 (index GetLastNonEmptyEntry): the highest slot at or below byLevel with a value; slot 0
    // when there is none.
    const SSlot* FindSlotAtOrBelow(BYTE byLevel) const
    {
        for ( int byIndex = byLevel < SLOT_COUNT ? byLevel : SLOT_COUNT - 1; byIndex > 0; --byIndex )
            if ( aSlots[byIndex].dwValue )
                return &aSlots[byIndex];
        return &aSlots[0];
    }

    LString                 strText00;      // +00
    LList<void*>::Type      list1C;         // +1C plain pointers (destructor 0x8C05D0)
    LVector<DWORD>::Type    vec28;          // +28
    SItemOptAbilityInfo     info;           // +38
    SSlot                   aSlots[SLOT_COUNT]; // +D4
};

C_ASSERT(sizeof(SItemOptAbilityRecord::SSlot) == 0x08);
C_ASSERT(offsetof(SItemOptAbilityRecord, list1C) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SItemOptAbilityRecord, vec28) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(SItemOptAbilityRecord, info) == (sizeof(void*) == 8 ? 72 : 0x38));
C_ASSERT(offsetof(SItemOptAbilityRecord, aSlots) == (sizeof(void*) == 8 ? 256 : 0xD4));
C_ASSERT(sizeof(SItemOptAbilityRecord) == (sizeof(void*) == 8 ? 2296 : 0x8CC));
