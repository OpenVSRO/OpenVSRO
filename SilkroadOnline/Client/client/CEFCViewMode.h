#pragma once

#include "BSLib/PoolStl.h"
#include "CEFController.h"

// CEFCViewMode (RTTI .?AVCEFCViewMode@@, base CEFController, vftable 0xE0FA38, 7 slots; sizeof 0x30;
// registry "ViewMode", category "Decoration", order 256). Points the stored object's view command at
// the chosen command ("ViewNone", "ViewBillboard", "ViewYBillboard", "ViewVBillboard").
class CEFCViewMode : public CEFController
{
public:
    // 0xCBE190
    CEFCViewMode();

    // 0xCBE750: the runtime-class factory.
    static CEEObject* CreateObject();

    // 0xCB95B0 (vslot 0)
    virtual const SEERuntimeClass* GetRuntimeClass();
    // 0xCBB850 (vslot 2)
    virtual void Save(IEESaveArchive* pArchive);
    // 0xCBE290 (vslot 3)
    virtual void Load(CJArchiveFm* pArchive);
    // 0xCBB1C0 (vslot 6)
    virtual void Apply();

public:
    LString m_viewName;     // +14

    // 0xE0F93C
    static const SEERuntimeClass classCEFCViewMode;
};

C_ASSERT(offsetof(CEFCViewMode, m_viewName) == (sizeof(void*) == 8 ? 40 : 0x14));
C_ASSERT(sizeof(CEFCViewMode) == (sizeof(void*) == 8 ? 72 : 0x30));
