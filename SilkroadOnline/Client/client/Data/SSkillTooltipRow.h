#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LWString

// SSkillTooltipRow (0x24): one requirement row of a skill tooltip (SSkillTooltipInfo::listRows),
// written by CSkillData::BuildMasterySummaryRows 0x96D0E0. No RTTI; name ours.
struct SSkillTooltipRow
{
    enum EKind
    {
        KIND_MASTERY       = 1,     // dwValue: the required mastery level
        KIND_STR           = 2,     // dwValue: the required strength
        KIND_INT           = 3,     // dwValue: the required intelligence
        KIND_SP            = 4,     // dwValue: the skill points the skill costs to learn
        KIND_PREVIOUS      = 5      // dwValue: the id of the required previous skill
    };

    DWORD       dwKind;             // +00 EKind
    DWORD       dwValue;            // +04
    LWString    strText;            // +08 the formatted row
};
C_ASSERT(offsetof(SSkillTooltipRow, dwValue) == 0x04);
C_ASSERT(offsetof(SSkillTooltipRow, strText) == 0x08);
C_ASSERT(sizeof(SSkillTooltipRow) == (sizeof(void*) == 8 ? 40 : 0x24));
