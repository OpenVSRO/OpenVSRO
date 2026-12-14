#pragma once

#include "CEFController.h"

// CEFCNormalTimeLife (RTTI .?AVCEFCNormalTimeLife@@, base CEFController, vftable 0xE0F9D8, 7 slots; sizeof 0x14, no own members;
// registry "NormalTimeLife", category "Basic", order 0). Sets the stored object's extinction rule to
// "NormalTimeExtinct" (replacing the "NeverExtinct" default of ResetPrograms).
class CEFCNormalTimeLife : public CEFController
{
public:
    // 0xCBA4D0 (inline in the factory)
    CEFCNormalTimeLife()
    {
    }

    // 0xCBB060: the runtime-class factory.
    static CEEObject* CreateObject();

    // 0xCB92D0 (vslot 0)
    virtual const SEERuntimeClass* GetRuntimeClass();

    // 0xCB92E0 (vslot 6)
    virtual void Apply();

public:
    // 0xE0F8CC
    static const SEERuntimeClass classCEFCNormalTimeLife;
};

C_ASSERT(sizeof(CEFCNormalTimeLife) == (sizeof(void*) == 8 ? 40 : 0x14));
