#include "SMasterySlotTable.h"

#include "BSLib/BSDebug.h"                  // BSAssertDialog
#include "Client/CGlobalDataManager.h"      // g_GlobalDataManager.GetSkillData
#include "Client/Data/CSkillData.h"         // SSkillRecord

namespace
{
    // The skill window rows: no slot for a row of 255; the skills above this mastery level stay out.
    const DWORD SLOT_ROW_NONE      = 255;
    const BYTE  SLOT_MAX_MASTERY_LEVEL = 110;
}

// 0x93E9C0. The slots of the rows were allocated one by one by AddSlot; the list holds copies.
void SMasterySlotTable::Reset()
{
    dwMasteryID = 0;
    nSlotCount = 0;
    listSlots.clear();
    for (size_t i = 0; i < vecRows.size(); ++i)
    {
        SlotRow* pRow = vecRows[i];
        for (size_t j = 0; j < pRow->size(); ++j)
            delete (*pRow)[j];
        delete pRow;
    }
    vecRows.clear();
}

// 0x944710
void SMasterySlotTable::AllocateSlotGroups(int nRows)
{
    for (int i = 0; i < nRows; ++i)
        vecRows.push_back(new SlotRow);
}

// 0x9447F0. The heap slot goes to its row, a copy to the slot list.
void SMasterySlotTable::AddSlot(DWORD dwRow, DWORD dwColumn, DWORD dwSkillID, BYTE byLevel, DWORD dwGroupID)
{
    if (dwRow == SLOT_ROW_NONE)
        return;
    SlotRow* pRow = vecRows[dwRow];
    for (SlotRow::iterator it = pRow->begin(); it != pRow->end(); ++it)
    {
        if ((*it)->dwColumn == dwColumn)
        {
            if ((*it)->dwGroupID != dwGroupID
                && !BSAssertDialog(__LINE__, __FILE__, "slot->dwGroupID == dwGroupID"))
                __debugbreak();
            return;
        }
    }
    if (g_GlobalDataManager.GetSkillData(dwSkillID)->abyReqCommonMasteryLevel[0] > SLOT_MAX_MASTERY_LEVEL)
        return;

    SMasterySkillSlot* pSlot = new SMasterySkillSlot;
    pSlot->dwRow = dwRow;
    pSlot->dwColumn = dwColumn;
    pSlot->dwSkillID = dwSkillID;
    pSlot->byLevel = byLevel;
    pSlot->dwGroupID = dwGroupID;
    listSlots.push_back(*pSlot);
    pRow->push_back(pSlot);
    ++nSlotCount;
}

// 0x944940. The row is the skill record's dwUISkillColumn.
bool SMasterySlotTable::ContainsSkill(DWORD dwSkillID)
{
    SlotRow* pRow = vecRows[g_GlobalDataManager.GetSkillData(dwSkillID)->dwUISkillColumn];
    for (SlotRow::iterator it = pRow->begin(); it != pRow->end(); ++it)
    {
        if ((*it)->dwSkillID == dwSkillID)
            return true;
    }
    return false;
}
