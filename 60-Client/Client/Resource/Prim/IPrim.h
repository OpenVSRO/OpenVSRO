#pragma once

#include <windows.h>

// IPrim (RTTI .?AVIPrim@@, vftable 0x00E0AE54, 1 slot = the scalar deleting destructor).
// Polymorphic root with no base. The only proven state is the vptr at +0x00 (object extent 0x04);
// no data member is accessed by the lifecycle bodies, so none is declared.
class IPrim
{
public:
    // 0xBC4EE0 (non-deleting ~IPrim) and 0xBC4EF0 (scalar deleting destructor, vftable slot 0): both just
    // reinstall the IPrim vptr; the scalar deleting thunk additionally frees this through j__free when
    // its flags bit 0 is set. Modelled as the single virtual destructor (the compiler emits slot 0).
    virtual ~IPrim();
};

C_ASSERT(sizeof(IPrim) == 0x04);
