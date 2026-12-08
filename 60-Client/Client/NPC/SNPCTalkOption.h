#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SNPCTalkOption: one menu line of the NPC talk panel (CIF_NPCTalk). The menu builders allocate it
// with operator new (0x18 bytes), the constructor 0x6F7260 (usually inlined) zeroes it and marks it
// enabled; it becomes the row value (SIFListItem::dwData) of the line in the talk list, and
// CIF_NPCTalk::ClearTalkLines frees it (free; operator new maps to malloc in this CRT).
// CIF_NPCTalk::OnSelectOption acts on the selected line's option by its type. Name ours.
struct SNPCTalkOption
{
    // 0x6F7260
    SNPCTalkOption()
        : dwType(0), bySub(0), by05(0), byMinEntrance(0), dwParam(0), dwValue(0), dwKind(0), bEnabled(1)
    {
    }

    DWORD dwType;          // +0x00 the option (CIF_NPCTalk::OPTION_*)
    BYTE  bySub;           // +0x04 the sub kind (job type, arena kind, fortress menu ...)
    BYTE  by05;            // +0x05 (0; not read)
    BYTE  byMinEntrance;   // +0x06 the tomb gate: the entrance number the line needs
    BYTE  pad07;           // +0x07
    DWORD dwParam;         // +0x08 the shop tab group / the arena rule mask / the fortress menu bits
    DWORD dwValue;         // +0x0C the selection value (teleport target, answer, ability bit ...)
    DWORD dwKind;          // +0x10 the step of a two-step option (0: show the sub menu, 1: act)
    BYTE  bEnabled;        // +0x14 1; 0: the line is shown grey and does nothing
    BYTE  pad15[3];        // +0x15
};

C_ASSERT(sizeof(SNPCTalkOption) == 0x18);
C_ASSERT(offsetof(SNPCTalkOption, bySub)         == 0x04);
C_ASSERT(offsetof(SNPCTalkOption, byMinEntrance) == 0x06);
C_ASSERT(offsetof(SNPCTalkOption, dwParam)       == 0x08);
C_ASSERT(offsetof(SNPCTalkOption, dwValue)       == 0x0C);
C_ASSERT(offsetof(SNPCTalkOption, dwKind)        == 0x10);
C_ASSERT(offsetof(SNPCTalkOption, bEnabled)      == 0x14);
