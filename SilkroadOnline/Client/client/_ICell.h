#pragma once

#include <windows.h>

// _ICell (RTTI .?AV_ICell@@, primary vftable 0x00E14EF0). Abstract root interface with no base and a
// vptr-only object (sizeof 0x04). G64 proves seven pure-virtual slots; the only two bodies seen
// (0x40AEC0, 0x4101F0) are dead vptr-initialization stubs with no callers, so no concrete member is
// defined here. Descendants such as CRTNavCell override the slots in their own waves. The slot
// signatures are unknown (no override/caller evidence), so each is declared as a nullary pure virtual
// in exact vtable order; a differing argument count does not shift the MSVC vtable slot.
class _ICell
{
public:
    virtual void CellVFunc0() = 0;   // vftable slot 0
    virtual void CellVFunc1() = 0;   // vftable slot 1
    virtual void CellVFunc2() = 0;   // vftable slot 2
    virtual void CellVFunc3() = 0;   // vftable slot 3
    virtual void CellVFunc4() = 0;   // vftable slot 4
    virtual void CellVFunc5() = 0;   // vftable slot 5
    virtual void CellVFunc6() = 0;   // vftable slot 6
};

// Only the vptr is a proven field; the complete-object size is unproven (G64 proves a 4-byte extent).
C_ASSERT(sizeof(_ICell) == (sizeof(void*) == 8 ? 8 : 0x04));
