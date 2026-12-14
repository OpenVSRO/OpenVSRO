#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "SBoundModelSlot.h"

// SBoundControl: one entry of the control binder's list (Game.cpp, g_listBoundControls 0xEE75F8; list
// node 0x10). BindControl (0x4FF8C0) appends one for every world object placed with a binding key and
// removes it when the object is released; FindBoundControl (0x4FEA50) looks a key up. Name ours.
//
// The key: bit 31 the side (of a two-sided gate), bits 24..30 the kind (0 an interface action
// binding, 1 a fortress structure), then for kind 1 the fortress id (bits 16..23) and the structure
// id (bits 0..15); for kind 0 the binding side (bits 16..19) and the action id (bits 0..15).
struct SBoundControl
{
    DWORD               dwKey;    // +0x00
    SBoundModelSlot*    pSlot;    // +0x04 the object's model slot
};

C_ASSERT(offsetof(SBoundControl, pSlot) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(SBoundControl) == (sizeof(void*) == 8 ? 16 : 0x08));

// 0x4FEA50 (Game.cpp): the model slot bound under dwKey; NULL when none is.
SBoundModelSlot* FindBoundControl(DWORD dwKey);
