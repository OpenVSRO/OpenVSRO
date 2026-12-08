#pragma once

#include <windows.h>
#include <stddef.h>                         // offsetof

#include "BSLib/PoolStl.h"                  // LList / LVector
#include "SMasterySkillSlot.h"

// SMasterySlotTable: the skill-window slots of one mastery (0x24, no vptr, name ours). CGlobalDataManager
// keeps one per skillmasterydata.txt row in a new[] array (m_pMasterySlotTables, +0x4E0), built by
// AllocateMasterySlotTables 0x945EE0 and filled by PopulateMasterySkillSlots 0x946040; FindEntryById
// 0x8D83A0 finds a mastery's table. Array element ctor 0x937440 (the containers only: the two DWORDs
// stay uninitialised until Reset), dtor 0x8F2A20 (the containers only: the rows are freed by Reset).
struct SMasterySlotTable
{
    typedef LVector<SMasterySkillSlot*>::Type SlotRow;

    DWORD                               dwMasteryID;    // +00
    DWORD                               nSlotCount;     // +04 slots added (AddSlot)
    LList<SMasterySkillSlot>::Type      listSlots;      // +08 copies of the slots, in add order
    LVector<SlotRow*>::Type             vecRows;        // +14 one row per UI line of the window

    // 0x93E9C0 (index name ClearSlotGroups): empty the table (frees the slots and the rows).
    void Reset();
    // 0x944710: append nRows empty rows.
    void AllocateSlotGroups(int nRows);
    // 0x9447F0: add a slot at (dwRow, dwColumn) unless dwRow is 255, that cell holds one (whose
    // group must be dwGroupID) or the skill needs a mastery level above 110.
    void AddSlot(DWORD dwRow, DWORD dwColumn, DWORD dwSkillID, BYTE byLevel, DWORD dwGroupID);
    // 0x944940: whether the row of dwSkillID's window line holds that skill.
    bool ContainsSkill(DWORD dwSkillID);
};

C_ASSERT(offsetof(SMasterySlotTable, nSlotCount) == 0x04);
C_ASSERT(offsetof(SMasterySlotTable, listSlots)  == 0x08);
C_ASSERT(offsetof(SMasterySlotTable, vecRows)    == 0x14);
C_ASSERT(sizeof(SMasterySlotTable) == 0x24);
