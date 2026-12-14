#pragma once

#include "CEFController.h"

class CEESourceList;

// CEFCProgram (RTTI .?AVCEFCProgram@@, base CEFController, vftable 0xE0F998, 7 slots; sizeof 0x18;
// registry "Program", category "Basic", order 128). The node's authored per-frame program: Apply adds
// the "ProgramUpdate" source to the transform program, flags the rotation-velocity sources and copies
// the sources into the stored object's user program.
class CEFCProgram : public CEFController
{
public:
    // 0xCBA630 (inline in the factory)
    CEFCProgram();

    // 0xCB9460 (the scalar deleting destructor 0xCBA650 is compiler-generated)
    virtual ~CEFCProgram();

    // 0xCBB1A0: the runtime-class factory.
    static CEEObject* CreateObject();

    // 0xCB9450 (vslot 0)
    virtual const SEERuntimeClass* GetRuntimeClass();
    // 0xCB9540 (vslot 2)
    virtual void Save(IEESaveArchive* pArchive);
    // 0xCB9560 (vslot 3)
    virtual void Load(CJArchiveFm* pArchive);
    // 0xCB94C0 (vslot 4)
    virtual void Init();
    // 0xCBC240 (vslot 6)
    virtual void Apply();

public:
    CEESourceList*  m_pSources;     // +14 the authored sources (owner's global data)

    // 0xE0F8FC
    static const SEERuntimeClass classCEFCProgram;
};

C_ASSERT(sizeof(CEFCProgram) == (sizeof(void*) == 8 ? 48 : 0x18));
