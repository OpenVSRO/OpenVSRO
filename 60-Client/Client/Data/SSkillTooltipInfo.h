#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LWString, LVector, LList
#include "SSkillTooltipRow.h"

// SSkillTooltipInfo (0x74): the text blocks of a skill tooltip, filled by
// CSkillData::BuildSkillTooltip 0x96E480 and read by the slot / skill window tooltips. No RTTI;
// name ours. Constructor 0x67A3F0, destructor 0x677100 (the members' own; both inlined into the
// callers in the original).
struct SSkillTooltipInfo
{
    // 0x67A3F0
    SSkillTooltipInfo() : bEssentialItem(0) {}

    LWString                        strRequirements;    // +00 consumed HP / MP, required weapon type
                                                        //     (AppendSkillRequirementText)
    LWString                        strItemRequirements;// +1C the required / essential items line
    LWString                        strEffect;          // +38 the effect lines (BuildSkillTooltip)
    LVector<WORD>::Type             vecRequiredItems;   // +54 per required item (TypeID3 << 8) | TypeID4
    LList<SSkillTooltipRow>::Type   listRows;           // +64 mastery / stat / previous skill / SP rows
                                                        //     (BuildMasterySummaryRows)
    BYTE                            bEssentialItem;     // +70 1: the items are all required ('reqn')
    BYTE                            abyPad71[3];
};
C_ASSERT(offsetof(SSkillTooltipInfo, strItemRequirements) == 0x1C);
C_ASSERT(offsetof(SSkillTooltipInfo, strEffect)           == 0x38);
C_ASSERT(offsetof(SSkillTooltipInfo, vecRequiredItems)    == 0x54);
C_ASSERT(offsetof(SSkillTooltipInfo, listRows)            == 0x64);
C_ASSERT(offsetof(SSkillTooltipInfo, bEssentialItem)      == 0x70);
C_ASSERT(sizeof(SSkillTooltipInfo) == 0x74);
