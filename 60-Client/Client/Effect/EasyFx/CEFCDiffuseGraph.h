#pragma once

#include <windows.h>
#include <stddef.h>

#include "CEFController.h"
#include "Client/Effect/Engine/CEEBlend.h"
#include "Client/Resource/Animation/defblend.h"
#include "Client/Resource/Animation/diffuseblend.h"

// CEFCDiffuseGraph (RTTI .?AVCEFCDiffuseGraph@@, base CEFController, vftable 0xE0FAA8, 7 slots;
// sizeof 0x48; registry "DiffuseGraph", category "Decoration", order 64). The alpha curve and the
// colour curve of a stored effect node; ApplyLinks merges them into the node's "BlendDiffuseGraph"
// parameter (a key per key time of either curve, the other one sampled there).
class CEFCDiffuseGraph : public CEFController
{
public:
    typedef CEEBlend<unsigned char, defblend<unsigned char> >   AlphaGraph;
    typedef CEEBlend<unsigned long, diffuseblend>               DiffuseGraph;

    // 0xCC0680 (inline in the factory)
    CEFCDiffuseGraph();

    // 0xCC0740 (the scalar deleting destructor 0xCC0B50 is compiler-generated)
    virtual ~CEFCDiffuseGraph();

    // 0xCC0AE0: the runtime-class factory.
    static CEEObject* CreateObject();

    // 0xCB9590 (vslot 0)
    virtual const SEERuntimeClass* GetRuntimeClass();
    // 0xCBC790 (vslot 2)
    virtual void Save(IEESaveArchive* pArchive);
    // 0xCC0140 (vslot 3)
    virtual void Load(CJArchiveFm* pArchive);
    // 0xCBF430 (vslot 5)
    virtual void ApplyLinks();

public:
    DiffuseGraph*   m_pDiffuseGraph;    // +0x14 the node's "BlendDiffuseGraph" (set by ApplyLinks)
    AlphaGraph      m_alphaGraph;       // +0x18
    DiffuseGraph    m_colorGraph;       // +0x30 (only the RGB of its keys is used)

    // 0xE0F91C
    static const SEERuntimeClass classCEFCDiffuseGraph;
};

C_ASSERT(offsetof(CEFCDiffuseGraph, m_pDiffuseGraph) == 0x14);
C_ASSERT(offsetof(CEFCDiffuseGraph, m_alphaGraph)    == 0x18);
C_ASSERT(offsetof(CEFCDiffuseGraph, m_colorGraph)    == 0x30);
C_ASSERT(sizeof(CEFCDiffuseGraph) == 0x48);
