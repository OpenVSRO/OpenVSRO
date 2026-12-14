#pragma once

#include "CEFController.h"
#include "SEFStaticEmit.h"

// CEFCStaticEmit (RTTI .?AVCEFCStaticEmit@@, base CEFController, vftable 0xE0F9F8, 7 slots; sizeof
// 0x2C; registry "StaticEmit", category "Basic", order 0). Adds the "StaticEmit" source to the stored
// object's emit program and copies its settings into the source's parameter.
class CEFCStaticEmit : public CEFController
{
public:
    // 0xCBA510 (inline in the factory)
    CEFCStaticEmit();

    // 0xCBB090: the runtime-class factory.
    static CEEObject* CreateObject();

    // 0xCB9300 (vslot 0)
    virtual const SEERuntimeClass* GetRuntimeClass();
    // 0xCBA570 (vslot 2)
    virtual void Save(IEESaveArchive* pArchive);
    // 0xCBB0B0 (vslot 3)
    virtual void Load(CJArchiveFm* pArchive);
    // 0xCB9310 (vslot 6)
    virtual void Apply();

public:
    SEFStaticEmit*  m_pSourceSettings;  // +14 the parameter value of the source (set by Apply only)
    SEFStaticEmit   m_settings;         // +18

    // 0xE0F8DC
    static const SEERuntimeClass classCEFCStaticEmit;
};

C_ASSERT(offsetof(CEFCStaticEmit, m_settings) == (sizeof(void*) == 8 ? 48 : 0x18));
C_ASSERT(sizeof(CEFCStaticEmit) == (sizeof(void*) == 8 ? 72 : 0x2C));
