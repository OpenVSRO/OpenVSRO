#pragma once

#include "BSLib/PoolStl.h"
#include "CEFController.h"

// CEFCBAN (RTTI .?AVCEFCBAN@@, base CEFController, vftable 0xE0FA58, 7 slots; sizeof 0x24; registry
// "BAN", category "Position", order 64). The animations (.ban files) the node follows: the links pass
// fills the stored object's "BSAnimation" parameter with the animations acquired by name.
class CEFCBAN : public CEFController
{
public:
    // 0xCBEDA0
    CEFCBAN();

    // (the scalar deleting destructor 0xCBF630 is compiler-generated: the name list, then the base)

    // 0xCBF5C0: the runtime-class factory.
    static CEEObject* CreateObject();

    // 0xCB95A0 (vslot 0)
    virtual const SEERuntimeClass* GetRuntimeClass();
    // 0xCBB780 (vslot 2)
    virtual void Save(IEESaveArchive* pArchive);
    // 0xCC0B70 (vslot 3)
    virtual void Load(CJArchiveFm* pArchive);
    // 0xCBEE10 (vslot 5)
    virtual void ApplyLinks();

public:
    LVector<LString>::Type m_animationNames;   // +14

    // 0xE0F92C
    static const SEERuntimeClass classCEFCBAN;
};

C_ASSERT(offsetof(CEFCBAN, m_animationNames) == (sizeof(void*) == 8 ? 40 : 0x14));
C_ASSERT(sizeof(CEFCBAN) == (sizeof(void*) == 8 ? 64 : 0x24));
