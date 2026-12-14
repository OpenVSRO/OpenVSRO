#pragma once
#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LMap<K,V>::Type, LVector<T>::Type, LString
#include "CModDataSet.h"     // CModDataSet (the owned descriptor)

class CJArchiveFm;           // JMX_Library/GFXFileManager/JArchiveFm.h (the real file archive)

// CModPalette (RTTI .?AVCModPalette@@, vftable 0xE0C668, 1 slot; object extent 0x24) — the serialized
// (file) descriptor palette, owning a collection of CModDataSet descriptors indexed by name and by
// geometry slot. It is the descriptor the runtime CRTModPalette is built from
// (CRTModPalette::InitializeRuntimeModPalette). Source: ModPalette.cpp (SimpleViewer objengine).
class CModPalette
{
public:
    typedef LMap<LString, CModDataSet*>::Type NamedMap;     // key = the set's own name; value owned
    typedef LVector<CModDataSet*>::Type       GeometryVec;  // per-geometry-slot sets, value owned

    // 0xC0AD50: empty containers; m_pContext is left for the caller to set.
    CModPalette();

    // 0xC0A2D0 (slot 0, scalar deleting dtor thunk): Clear(), then the members tear down.
    virtual ~CModPalette();

    // 0xC08780 (via thunk 0xC08F80): pool-free every owned descriptor and empty both containers.
    void Clear();

    // 0xC08710: remove and pool-free the named descriptor (no-op when absent).
    void RemoveDataSet(const LString& name);

    // 0xC06B30: write the named set count + each named set, then the geometry set count + each.
    BOOL WriteToArchive(CJArchiveFm* ar);

    // 0xC0B060: the set named name, created (pool-allocated, context m_pContext / dwPendingFlag, flag 2 for
    // the name "ambient" else 0, the name stored) and registered when there is none yet.
    CModDataSet* GetOrCreateSet(const LString& name, DWORD dwPendingFlag);

    // 0xC0B740: read the named sets then the geometry sets, each a pool-allocated CModDataSet.
    BOOL ReadFromArchive(CJArchiveFm* ar);

public:
    CResObject*         m_pContext;      // +0x04  the owning resource object (set by it); handed to each
                                         //        descriptor
    NamedMap            m_named;         // +0x08
    GeometryVec         m_geometrySets;  // +0x14
};

C_ASSERT(sizeof(CModPalette) == (sizeof(void*) == 8 ? 56 : 0x24));
C_ASSERT(offsetof(CModPalette, m_pContext) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CModPalette, m_named) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CModPalette, m_geometrySets) == (sizeof(void*) == 8 ? 32 : 0x14));
