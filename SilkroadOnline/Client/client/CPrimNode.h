#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXMATRIX (pose triple)
#include "BSLib/PoolStl.h"   // LList, LString
#include "client/CSubPrim.h" // base (ported)
#include "client/BoneData.h" // BoneData record pointed to by m_pBoneData

class CPrimBranch;           // owning skeleton primitive (the Load owner); touched only as a pointer

// CPrimNode (RTTI .?AVCPrimNode@@, vftable 0xE0C094, 4 slots) : public CSubPrim. sizeof 0x24.
//
// A bone/dummy node of a skeleton primitive (CPrimBranch). Never plain-new'd: CPrimBone (format 0x10001)
// and CPrimDummy (format 0x10002) derive from it, add no members, and are allocated from their per-format
// CMemPool. The base CSubPrim contributes the format word (+0x04) and the owner pointer (+0x08); this
// class adds a resolved parent, the pooled bone record, a child-node list and a pooled pose-matrix triple.
// Source compiland: objengine PrimSkeleton.cpp. Obj in CPrimNode.cpp (ctor 0xBFAAD0, dtor body 0xBFB890,
// scalar deleting dtor 0xBFB910, Load 0xBFA240, GetName 0xBFAB40, Release 0xBFB500).
class CPrimNode : public CSubPrim
{
public:
    // 0xBFAAD0: CSubPrim() runs first; install the vftable, construct the empty child list, null the bone
    // record / parent / pose, and re-store the base format word 0x1FFFF (redundant with the base ctor).
    CPrimNode();

    // body 0xBFB890 (scalar deleting dtor 0xBFB910, slot 0): Release(), clear the child list, then the
    // list sentinel and the base are torn down by the compiler-emitted member/base destruction.
    virtual ~CPrimNode();

    // slot 1 (0xBFA240) -- overrides CSubPrim::Load (the original's "Init"): store the owner, allocate the
    // 192-byte pose triple (three identity matrices) from the pose pool, and return 1. The archive
    // argument is unused. quirk: a failed pose allocation is not checked.
    virtual int Load(void* pArchive, void* pOwner);

    // slot 2 (0xBFAB40) -- overrides CSubPrim::GetName: the bone record's name (BoneData::name1).
    // quirk: returns (m_pBoneData + 4) even when m_pBoneData is NULL.
    virtual const LString* GetName();

    // slot 3 (0xBFB500) -- overrides CSubPrim::Release: free the bone record back to its pool, then the
    // pose triple back to the pose pool, nulling both.
    virtual void Release();

    // 0xBF9E60 (thiscall on the node; called by CPrimBranch::Load): keep the bone record and build the
    // three pose matrices from its three transforms (rotation from the quaternion, translation copied).
    void SetBoneData(BoneData* pRecord);

public:
    CPrimNode*  m_pParent;                     // +0x0C  resolved parent node (set by the branch loader)
    BoneData*   m_pBoneData;                   // +0x10  pooled bone record (released in Release)
    LList<CPrimNode*>::Type m_children;         // +0x14  child-node links (bone/dummy children)
    D3DXMATRIX* m_pPose;                        // +0x20  3 identity matrices (192B pool @0x1113A70)
};

#ifdef _WIN64
C_ASSERT(sizeof(void*) == 8);
#else
C_ASSERT(sizeof(void*) == 4);
#endif
C_ASSERT(offsetof(CPrimNode, m_pParent) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CPrimNode, m_pBoneData) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(CPrimNode, m_children) == (sizeof(void*) == 8 ? 40 : 0x14));
C_ASSERT(offsetof(CPrimNode, m_pPose) == (sizeof(void*) == 8 ? 56 : 0x20));
C_ASSERT(sizeof(CPrimNode) == (sizeof(void*) == 8 ? 64 : 0x24));
