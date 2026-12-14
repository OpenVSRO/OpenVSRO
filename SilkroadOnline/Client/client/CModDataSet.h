#pragma once
#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LMap<K,V>::Type, LString
#include "IModData.h"        // IModData (the owned modifier), SModDataArchive view

class CJArchiveFm;           // JMX_Library/GFXFileManager/JArchiveFm.h (the real file archive)
class CResObject;            // the palette's owner (its m_dwFileVersion is the modifiers' stream tag)

// CModDataSet (RTTI .?AVCModDataSet@@, vftable 0xE0C5F4, 1 slot; object extent 0x3C; pool-allocated).
// The per-set descriptor: an ordered map of modifier class-id -> owned IModData*, plus the set's flags,
// geometry key and name. Source: ModPalette.cpp (SimpleViewer objengine).
class CModDataSet
{
public:
    // class id (IModData::m_header) -> owned modifier. Signed key: the binary's lookups use signed
    // compares, so std::less<int> (not unsigned) reproduces the ordering.
    typedef LMap<int, IModData*>::Type ModMap;

    // 0xC0ACE0: empty map/name, m_flags = 0, m_dwKey = -1. (The caller fills the context right after.)
    CModDataSet();

    // 0xC0A0A0 (slot 0, scalar deleting dtor 0xC0AD30): destroy every owned modifier, then the members.
    virtual ~CModDataSet();

    // 0xC060C0: write the set (flags, key, name, modifier count, then each modifier) to the archive.
    BOOL WriteToArchive(CJArchiveFm* ar);

    // 0xC06980: find a modifier by class id; NULL when absent.
    IModData* FindModifier(int classId);

    // 0xC0A200: stamp the pending flag onto the modifier and insert it; reject (assert) a duplicate id.
    BOOL AddModifier(IModData* pMod);

    // 0xC0B5A0: for every modifier of pSource a new one of the same class id (factory 0xC0B460) is built,
    // gets its payload copied and is added to this set (AddModifier).
    void CloneModifiersFrom(const CModDataSet* pSource);
    // 0xC0B640: read the set (flags, key, name, modifier count, then per modifier its class id and payload)
    // from the archive; each modifier comes from the factory 0xC0B460 and replaces the map entry of its
    // class id. Always returns TRUE.
    BOOL ReadFromArchive(CJArchiveFm* ar);

    // 0xC02D50: set the palette context and the flag stamped onto modifiers added afterwards.
    void SetContext(CResObject* pContext, DWORD pendingFlag);

public:
    ModMap              m_mods;         // +0x04
    DWORD               m_pendingFlag;  // +0x10  stamped onto each added modifier's m_word4 (always 0 from callers)
    CResObject*         m_pContext;     // +0x14  the owning resource object
    DWORD               m_flags;        // +0x18  &2 is the context flag; ==2 selects the program set
    DWORD               m_dwKey;        // +0x1C  geometry-cache key (ctor default -1)
    LString             m_name;         // +0x20
};

C_ASSERT(sizeof(CModDataSet) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(offsetof(CModDataSet, m_mods) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CModDataSet, m_pendingFlag) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CModDataSet, m_pContext) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(CModDataSet, m_flags) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(offsetof(CModDataSet, m_dwKey) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(offsetof(CModDataSet, m_name) == (sizeof(void*) == 8 ? 48 : 0x20));
