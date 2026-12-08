#pragma once

#include <windows.h>    // DWORD
#include <stddef.h>     // offsetof

class CStringProcessW;
struct STRING_SEPARATORS_W;

// SEventGuideCondition (no RTTI; name is ours). One parsed gameguidedata.txt row: the condition that
// gates a single event-guide entry. Allocated raw with operator new(0x18) by ReadCondition and owned
// by CEventGuideManagerCore's condition map (freed in the manager dtor). POD, size 0x18.
struct SEventGuideCondition
{
    // 0x978140 (GameGuideData.cpp; ecx = this, pStr / pSeparators on the stack): the category, the
    // condition reference, the repeat flag and the guide id of one row, then the guide-id mask.
    // Returns 1, or 0 when the condition reference names no record.
    int  Read(CStringProcessW* pStr, STRING_SEPARATORS_W* pSeparators);
    // 0x977E80: dwCondition by category -- 2: the quest id of a quest code name, 3: the id of a
    // character code name, otherwise a plain number. 0 when the name is unknown.
    int  ReadConditionReference(CStringProcessW* pStr, STRING_SEPARATORS_W* pSeparators);
    // 0x977070: qwMask from dwGuideId.
    void UpdateGuideMask();
    // 0x977040: a category-4 condition needs a non-zero shown-mask (the two halves of
    // it); every other category matches.
    BOOL MatchesContext(DWORD dwShownMaskLow, DWORD dwShownMaskHigh) const
    {
        if ( dwCategory == 4 && !dwShownMaskLow )
            return dwShownMaskHigh != 0;
        return TRUE;
    }
    // 0x977060: a one-time guide (dwRepeatable 0).
    BOOL IsOneTime() const { return dwRepeatable == 0; }

    DWORD            dwCategory;    // +0x00  guide category (outer map key; CheckContext special-cases 4)
    DWORD            dwCondition;   // +0x04  condition id (inner map key)
    DWORD            dwGuideId;     // +0x08  guide id to show (returned by GetGuideForCondition)
    DWORD            dwRepeatable;  // +0x0C  0 = one-time (IsOneTime); non-zero = repeatable
    unsigned __int64 qwMask;        // +0x10  bit of this guide id (UpdateGuideMask)
};

C_ASSERT(offsetof(SEventGuideCondition, dwCategory)   == 0x00);
C_ASSERT(offsetof(SEventGuideCondition, dwCondition)  == 0x04);
C_ASSERT(offsetof(SEventGuideCondition, dwGuideId)    == 0x08);
C_ASSERT(offsetof(SEventGuideCondition, dwRepeatable) == 0x0C);
C_ASSERT(offsetof(SEventGuideCondition, qwMask)       == 0x10);
C_ASSERT(sizeof(SEventGuideCondition) == 0x18);
