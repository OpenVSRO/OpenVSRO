#pragma once

#include <windows.h>                // DWORD, C_ASSERT
#include <stddef.h>                 // offsetof

// SAlchemyProcessSlot: one of the nine slot entries of CIFAlchemyProcess (+0x38C, 16 bytes each; no
// RTTI, name ours). The process requests (CInterfaceNetSender 0x821250 / 0x8213B0) send the
// inventory slots of the entries.
struct SAlchemyProcessSlot
{
    enum { NO_SLOT = 0xFFFFFFFF };

    DWORD dwSlot;       // +0x00 the inventory slot of the item (NO_SLOT: empty)
    DWORD dwPerOp;      // +0x04 mode 1: the tablets one dissolve costs (price / 1000 + 1)
    DWORD dwStack;      // +0x08 mode 1: the stack of the material
    DWORD dwUsed;       // +0x0C mode 1: the pieces the remaining tablets can process
};

C_ASSERT(offsetof(SAlchemyProcessSlot, dwPerOp) == 0x04);
C_ASSERT(offsetof(SAlchemyProcessSlot, dwUsed)  == 0x0C);
C_ASSERT(sizeof(SAlchemyProcessSlot) == 0x10);
