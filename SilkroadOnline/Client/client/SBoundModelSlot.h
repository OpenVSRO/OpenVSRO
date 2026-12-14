#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof

class ICompoundObj;

// SBoundModelSlot: what the world hands the control binder of Game.cpp (BindControl 0x4FF8C0) for a
// placed object with a binding key: the address of the object's model pointer, which is directly
// followed by its animation flag (SIsBig +0x2F pResource / +0x33 dw33, packed). The binder and the
// structure gates (UpdateStructureAnimation 0x531890) read the model and set the flag through it.
// Name ours.
struct SBoundModelSlot
{
    ICompoundObj*   pModel;       // +0x00 the object's model (a CCompoundObj); NULL before it is loaded
    DWORD           bAnimating;   // +0x04 1 while the bound open / close animation runs
};

C_ASSERT(offsetof(SBoundModelSlot, bAnimating) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(SBoundModelSlot) == (sizeof(void*) == 8 ? 16 : 0x08));
