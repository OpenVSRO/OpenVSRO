#pragma once

#include <stddef.h>

#include "CEFController.h"
#include "CEEBlend.h"
#include "defblend.h"
#include "Vector.h"

// CEFCScaleGraph (RTTI .?AVCEFCScaleGraph@@, base CEFController, vftable 0xE0FA88, 7 slots; sizeof
// 0x68; registry "ScaleGraph", category "Decoration", order 64). The scale curves of a stored effect
// node, one per axis; ApplyLinks merges them into the node's "BlendScaleGraph" parameter (a key per
// key time of every axis, the other two axes sampled there).
class CEFCScaleGraph : public CEFController
{
public:
    typedef CEEBlend<float, defblend<float> >   AxisGraph;
    typedef CEEBlend<Vector, defblend<Vector> > ScaleGraph;

    // 0xCC0470 (inline in the factory)
    CEFCScaleGraph();

    // 0xCC0580 (the scalar deleting destructor 0xCC0AC0 is compiler-generated)
    virtual ~CEFCScaleGraph();

    // 0xCC0A50: the runtime-class factory.
    static CEEObject* CreateObject();

    // 0xCB9580 (vslot 0)
    virtual const SEERuntimeClass* GetRuntimeClass();
    // 0xCBC730 (vslot 2)
    virtual void Save(IEESaveArchive* pArchive);
    // 0xCC00B0 (vslot 3)
    virtual void Load(CJArchiveFm* pArchive);
    // 0xCBFE40 (vslot 5)
    virtual void ApplyLinks();

public:
    ScaleGraph* m_pScaleGraph;  // +0x14 the node's "BlendScaleGraph" (set by ApplyLinks)
    AxisGraph   m_graphX;       // +0x18
    AxisGraph   m_graphY;       // +0x30
    AxisGraph   m_graphZ;       // +0x48
    float       m_fValue60;     // +0x60 0; saved and loaded, not read by the client
    float       m_fValue64;     // +0x64 1.0; saved and loaded, not read by the client

    // 0xE0F90C
    static const SEERuntimeClass classCEFCScaleGraph;
};

C_ASSERT(sizeof(CEFCScaleGraph::AxisGraph) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(offsetof(CEFCScaleGraph, m_pScaleGraph) == (sizeof(void*) == 8 ? 40 : 0x14));
C_ASSERT(offsetof(CEFCScaleGraph, m_graphX) == (sizeof(void*) == 8 ? 48 : 0x18));
C_ASSERT(offsetof(CEFCScaleGraph, m_graphY) == (sizeof(void*) == 8 ? 80 : 0x30));
C_ASSERT(offsetof(CEFCScaleGraph, m_graphZ) == (sizeof(void*) == 8 ? 112 : 0x48));
C_ASSERT(offsetof(CEFCScaleGraph, m_fValue60) == (sizeof(void*) == 8 ? 144 : 0x60));
C_ASSERT(sizeof(CEFCScaleGraph) == (sizeof(void*) == 8 ? 152 : 0x68));
