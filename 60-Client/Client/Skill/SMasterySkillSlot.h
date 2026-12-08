#pragma once

#include <windows.h>

// SMasterySkillSlot: one skill button of a mastery's skill window (heap 0x14, no vptr, name ours).
// Built by SMasterySlotTable::AddSlot 0x9447F0 from the skill records (PopulateMasterySkillSlots
// 0x946040 passes the record's UI row +0xF8, column +0xFC, ID, level +0x60 and group ID +4); a copy
// is kept in the table's slot list, the heap original in the row vector.
struct SMasterySkillSlot
{
    DWORD   dwRow;          // +00 UI row of the skill window (255 = not shown)
    DWORD   dwColumn;       // +04 UI column in the row
    DWORD   dwSkillID;      // +08
    BYTE    byLevel;        // +0C required mastery level
    BYTE    _pad0D[3];
    DWORD   dwGroupID;      // +10 skill group; one group per (row, column)
};

C_ASSERT(sizeof(SMasterySkillSlot) == 0x14);
