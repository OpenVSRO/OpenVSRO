#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString / LVector

class CPrimMesh;

// PrimGroup (RTTI .?AUPrimGroup@@, a struct; no vftable): a named mesh group of a resource object
// (CResObject::m_vecMeshGroups / m_hashMeshGroups). Pool-allocated from g_poolPrimGroup (0x1113370,
// CMemPool<"S00057", PrimGroup, 1000, 1>, element 0x2C); the pool's New / Delete are its only
// constructor and destructor (both inlined).
struct PrimGroup
{
    // 0xBC6A60: append a mesh to the group.
    void AddPrimitive(CPrimMesh* pMesh)
    {
        vecMeshes.push_back(pMesh);
    }

    LString                       strName;     // +0x00 the group name (the key in m_hashMeshGroups)
    LVector<CPrimMesh*>::Type     vecMeshes;   // +0x1C the meshes of the group (borrowed from m_avecPrimitives)
};
C_ASSERT(offsetof(PrimGroup, vecMeshes) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(sizeof(PrimGroup) == (sizeof(void*) == 8 ? 56 : 0x2C));
