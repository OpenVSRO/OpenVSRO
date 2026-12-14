#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LVector, LString

class CJArchiveFm;

// CLayerEntity (no RTTI, no vftable; name from the index): one layer of the model editor's scene: the ids of
// the objects it holds, one dword of the layer record and the layer name. sizeof 0x30 (the constructor 0xC72650
// clears the id list, the dword and the name; the layer is read from the model archive by Load).
class CLayerEntity
{
public:
    // 0xC72650: empty id list, id 0, empty name.
    CLayerEntity();

    // 0xC72150 (`retn 4`): add nObjectId to the list unless it is negative or already in it.
    void AddObject(int nObjectId);
    // 0xC71010 (`retn 4`): remove the first entry equal to nObjectId (nothing for a negative id).
    void RemoveObject(int nObjectId);
    // 0xC71090 (`retn 4`): nObjectId is in the list (a negative id never is).
    BOOL ContainsObject(int nObjectId) const;
    // 0xC72180 (`retn 4`): read the layer record: the dword, then the object count and that many ids. The name is
    // not part of the record.
    void Load(CJArchiveFm& ar);

public:
    LVector<DWORD>::Type  m_objectIds;   // +0x00 ids of the objects in the layer
    DWORD                 m_dwId;        // +0x10 the first dword of the record (Load; 0 after the constructor)
    LString               m_strName;     // +0x14 the layer name (empty after the constructor)
};

C_ASSERT(sizeof(LVector<DWORD>::Type) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(sizeof(CLayerEntity) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(offsetof(CLayerEntity, m_dwId) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CLayerEntity, m_strName) == (sizeof(void*) == 8 ? 32 : 0x14));
