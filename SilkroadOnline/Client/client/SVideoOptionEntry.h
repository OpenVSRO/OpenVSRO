#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LWString

// SVideoOptionEntry: one setting of the graphics page of the option window (CNIFOption, an array of 16
// at +0xBD0), shown by a CNIFVideoOptionSlot as a combo box of its choices. 0x50 bytes. The destructor
// (0x5FB0C0) is the members' own.
struct SVideoOptionEntry
{
    // 0x5FD390: kind 0, index 0, choice 0.
    SVideoOptionEntry() : dwKind(0), byIndex(0), bySelection(0) {}

    DWORD                       dwKind;         // +0x00 0 a single setting (the preset turns custom),
                                                //       1 the preset itself
    BYTE                        byIndex;        // +0x04 the entry's index in CNIFOption::m_aVideoOption
    BYTE                        bySelection;    // +0x05 the chosen entry of vecChoices
    BYTE                        abyReserved06[2];
    LWString                    strName;        // +0x08 the label
    LWString                    strTooltip;     // +0x24
    LVector<LWString>::Type     vecChoices;     // +0x40
};
C_ASSERT(sizeof(SVideoOptionEntry) == (sizeof(void*) == 8 ? 96 : 0x50));
C_ASSERT(offsetof(SVideoOptionEntry, bySelection) == 0x05);
C_ASSERT(offsetof(SVideoOptionEntry, strName)     == 0x08);
C_ASSERT(offsetof(SVideoOptionEntry, strTooltip) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(SVideoOptionEntry, vecChoices) == (sizeof(void*) == 8 ? 72 : 0x40));
