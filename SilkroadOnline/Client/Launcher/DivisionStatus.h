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
