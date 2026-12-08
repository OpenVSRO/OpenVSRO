#pragma once

#include "BSLib/PoolStl.h"

// Entry of the division window: one per division, shown by a CDivisionInfoButton (0x40 bytes;
// the copy constructor is 0x450f70). The division window owns the vector of entries and fills
// it; this is the layout CDivisionInfoButton::DrawItem reads.
struct DIVISION_STATUS
{
    BYTE    byID;           // +0
    LString strName;        // +4
    LString str20;          // +20  copied, not drawn
    float   fPing;          // +3C  ms; 100000 or more: no answer ("N/A")
};

C_ASSERT(FIELD_OFFSET(DIVISION_STATUS, strName) == 0x04);
C_ASSERT(FIELD_OFFSET(DIVISION_STATUS, str20) == 0x20);
C_ASSERT(FIELD_OFFSET(DIVISION_STATUS, fPing) == 0x3C);
C_ASSERT(sizeof(DIVISION_STATUS) == 0x40);
