#pragma once

#include "CEFController.h"

// CEFCNormalTimeLoopLife (RTTI .?AVCEFCNormalTimeLoopLife@@, base CEFController, vftable 0xE0F9B8, 7 slots; sizeof 0x14, no own members;
// registry "NormalTimeLoopLife", category "Basic", order 0). Sets the stored object's extinction rule to
// "NormalTimeLoop" (replacing the "NeverExtinct" default of ResetPrograms).
class CEFCNormalTimeLoopLife : public CEFController
{
public:
    // 0xCBA490 (inline in the factory)
    CEFCNormalTimeLoopLife()
    {
    }

    // 0xCBB030: the runtime-class factory.
    static CEEObject* CreateObject();

    // 0xCB92A0 (vslot 0)
    virtual const SEERuntimeClass* GetRuntimeClass();

    // 0xCB92B0 (vslot 6)
    virtual void Apply();

public:
    // 0xE0F8BC
    static const SEERuntimeClass classCEFCNormalTimeLoopLife;
};

C_ASSERT(sizeof(CEFCNormalTimeLoopLife) == (sizeof(void*) == 8 ? 40 : 0x14));
