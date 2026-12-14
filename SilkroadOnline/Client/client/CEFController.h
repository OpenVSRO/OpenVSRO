#pragma once

#include <stddef.h>

#include "CEEObject.h"
// First: its CEELinkedList<CEFController> must be instantiated while CEFController is incomplete.
#include "CEFStoredObject.h"

class IEESaveArchive;
class CJArchiveFm;

// CEFController (RTTI .?AVCEFController@@, vftable 0x00E0F978, 7 slots; runtime-class record 0xE0F8AC
// {"CEFController", 0x14, no factory (abstract), base CEEObject}). Abstract base of the CEFC* effect
// controllers (life time, link mode, program, static emit, view mode, graphs, shape, ...). A stored
// effect node (CEFStoredObject) keeps its controllers in a CEELinkedList<CEFController> threaded through
// m_pPrev / m_pNext, sorted by m_sortKey (the registry "order" of the controller class). Applying a
// stored object runs every controller's ApplyLinks, then every Apply, then every Init.
//
// The four fields are never set by a constructor: m_sortKey is written by the creating stored object
// from the registry entry, m_pOwner by LoadController / FindOrCreateController, the links by the list.
//
// VTABLE (declaration order == slot order):
//   0 GetRuntimeClass 0xCB9270   1 ~CEFController (deleting 0xCBA470)   2 Save 0xCB9D70
//   3 Load 0xCB9D80   4 Init 0xCB9D90   5 ApplyLinks 0xCB9DA0   6 Apply 0xCB9DB0 (2..6 empty here)
class CEFController : public CEEObject
{
public:
    // 0xCBA460: installs the vftable only.
    CEFController();

    // 0xCB9290 (the 0xCBA470 scalar deleting destructor is compiler-generated)
    virtual ~CEFController();

    // 0xCB9270 (vslot 0)
    virtual const SEERuntimeClass* GetRuntimeClass();

    // 0xCB9D70 (vslot 2): write the controller's settings (stored-object SaveTree path).
    virtual void Save(IEESaveArchive* pArchive);

    // 0xCB9D80 (vslot 3): read the controller's settings (CEFStoredObject::LoadController).
    virtual void Load(CJArchiveFm* pArchive);

    // 0xCB9D90 (vslot 4): called after creation, before Load, and again at the end of ApplyControllers.
    virtual void Init();

    // 0xCB9DA0 (vslot 5): first apply pass (only CEFCLinkMode overrides it).
    virtual void ApplyLinks();

    // 0xCB9DB0 (vslot 6): second apply pass; the controllers build the owner's programs here.
    virtual void Apply();

public:
    DWORD               m_sortKey;  // +04 registry order of the class (0 / 64 / 128 / 256)
    CEFStoredObject*    m_pOwner;   // +08 the stored object the controller belongs to
    CEFController*      m_pPrev;    // +0C CEELinkedList<CEFController> links of the owner
    CEFController*      m_pNext;    // +10

public:
    // 0x00E0F8AC
    static const SEERuntimeClass classCEFController;
};

C_ASSERT(offsetof(CEFController, m_sortKey) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CEFController, m_pOwner) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CEFController, m_pPrev) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CEFController, m_pNext) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(sizeof(CEFController) == (sizeof(void*) == 8 ? 40 : 0x14));
