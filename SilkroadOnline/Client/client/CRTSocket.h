#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXMATRIX (pose + world matrices)
#include "BSLib/PoolStl.h"   // LList, LMap, LString
#include "client/STransform7.h" // the local transforms

class CRTBranch;
class CPrimNode;             // owning render branch (ported); touched only as an opaque pointer here

// CRTSocket (RTTI .?AVCRTSocket@@, vftable 0xE0DC10, 7 slots). sizeof 0x98, NO base, ABSTRACT: slots
// 2..6 are __purecall, implemented by the derived runtime-socket classes CRTBone (sizeof 0xB4, kind 1)
// and CRTDummy (sizeof 0x98, kind 2). Never plain-new'd: allocated from the per-kind CMemPool.
//
// One node of a skeleton render branch's runtime socket tree. It carries the source primitive, the
// owning branch, the attachment parent, a child-socket list, a per-animation-state map (owned, pooled),
// three local transforms, a pooled pose-matrix triple and a pooled world matrix. Source compiland:
// objengine RTSkeleton.cpp. Obj in CRTSocket.cpp (ctor 0xC50920, dtor body 0xC518B0, scalar deleting
// dtor 0xC51E40, BindPrimitiveSocket 0xC50A40, SetDirty 0xC479F0, ResolveSocketHierarchy 0xC4FB00).

// STransform7 (one local transform: quaternion + translation) lives in its own header.

// One entry of an AniState's own animation-blend map. Its exact fields are not produced by the socket
// obj range (only the destructor walks the map); modelled as a 32-byte record so the map node is the
// observed 52 bytes (12 links + pair<const DWORD, this> + colour/isnil). Name the fields when the
// animation-blend producers are ported. GAP (per PORTING_RULES: sized typed struct for an unknown elem).
struct SAniStateEntry
{
    DWORD field[8];   // 0x20
};
C_ASSERT(sizeof(SAniStateEntry) == 0x20);

// AniState (RTTI .?AUAniState@@, sizeof 0xC): a pooled per-animation state, a single owned map. Freed
// through CMemPool<AniState> (0xC517C0) in the socket destructor; the map is torn down by ~AniState.
struct AniState
{
    LMap<DWORD, SAniStateEntry>::Type m_entries;   // +0x00
};
C_ASSERT(sizeof(AniState) == (sizeof(void*) == 8 ? 16 : 0x0C));


class CRTSocket
{
public:
    // 0xC50920: install the vftable, construct the child list and the ani-state map empty, null the
    // primitive/branch/parent/field28, set the three transforms to identity-quaternion, allocate the
    // 192-byte pose triple (three identity matrices), set flags 0, world matrix NULL, scale 1, kind 0.
    // (m_bracketName is NOT cleared -- it keeps the recycled pool byte until BindPrimitiveSocket.)
    CRTSocket();

    // body 0xC518B0 (scalar deleting dtor 0xC51E40, slot 0): null primitive/branch/parent, clear the
    // child list, free the pose triple and the world matrix back to their pools (both guarded), free each
    // owned AniState to its pool, then tear down the map and list.
    virtual ~CRTSocket();

    // slot 1 (0xC50A40): bind the branch and source primitive, then flag a bracket-name socket when the
    // primitive's name begins with '['. Returns 1.
    virtual int BindPrimitiveSocket(CRTBranch* pBranch, CPrimNode* pPrimitive);

    // slots 2..6 (0xB436FD __purecall): five abstract virtuals implemented by CRTBone (sizeof 0xB4,
    // kind 1) and CRTDummy (sizeof 0x98, kind 2). The signatures below were recovered by those derived
    // batches; both subclasses override all five. CRTBranch.cpp reaches them through vftable-slot casts,
    // not through these C++ names, so the names are the subclasses' concern only.
    virtual void BlendTransform(float weight, const STransform7* pTransform) = 0;  // slot 2
    virtual void UpdateTransformRecursive(char bOnlyDirty) = 0;                    // slot 3
    virtual void ResetBlend(char bOnlyDirty) = 0;                                 // slot 4
    virtual void FlushBlend(char bOnlyDirty) = 0;                                 // slot 5
    virtual void UpdateTransform() = 0;                                          // slot 6

    // 0xC479F0 (non-virtual): set or clear the dirty bit (flags bit 0).
    void SetDirty(char bDirty);
    // 0xC47A40: mark this socket dirty, then its parents while they belong to the same branch.
    void MarkAncestorsDirty();
    // 0xC4AAF0: the socket scale; flags bit 1 while it is not 1, and the world matrix (64-byte pool block,
    // zeroed) is allocated on the first scale.
    void SetScale(float fScale);
    // 0xC4BFA0 (cdecl): clear the dirty bit of a dirty socket and of its dirty descendants (nothing for
    // NULL or a clean socket).
    static void ClearDirtyRecursive(CRTSocket* pSocket);

    // 0xC4FB00 (non-virtual): rebuild this socket's parent/child links from the source primitive's
    // hierarchy (the branch sockets of the parent bone name and of the child primitives' names),
    // recursing into each child.
    void ResolveSocketHierarchy();

public:
    CPrimNode*       m_pPrimitive;                 // +0x04  source socket primitive (CPrimBone / CPrimDummy)
    CRTBranch*       m_pBranch;                     // +0x08  owning render branch
    CRTSocket*       m_pParent;                     // +0x0C  attachment parent socket
    LList<CRTSocket*>::Type       m_children;       // +0x10  child sockets (non-owning links)
    LMap<DWORD, AniState*>::Type  m_aniStates;      // +0x1C  owned per-animation states (pooled values)
    DWORD            m_field28;                     // +0x28  ctor 0 (role unresolved)
    STransform7      m_transformA;                  // +0x2C
    STransform7      m_transformB;                  // +0x48
    STransform7      m_transformC;                  // +0x64
    D3DXMATRIX*      m_pPose;                        // +0x80  3 identity matrices (192B pool @0x11143C0)
    DWORD            m_flags;                        // +0x84  bit0 = dirty
    float            m_scale;                        // +0x88  ctor 1.0
    D3DXMATRIX*      m_pWorldMatrix;                 // +0x8C  64B pool @0x1112F10 (NULL until set elsewhere)
    DWORD            m_kind;                         // +0x90  1 = bone, 2 = dummy (set by the derived ctor)
    BYTE             m_bracketName;                  // +0x94  1 when the primitive name starts with '['
};

#ifdef _WIN64
C_ASSERT(sizeof(void*) == 8);
#else
C_ASSERT(sizeof(void*) == 4);
#endif
C_ASSERT(sizeof(LList<CRTSocket*>::Type) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(sizeof(LMap<DWORD, AniState*>::Type) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(CRTSocket, m_pPrimitive) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CRTSocket, m_pBranch) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CRTSocket, m_pParent) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CRTSocket, m_children) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(CRTSocket, m_aniStates) == (sizeof(void*) == 8 ? 48 : 0x1C));
C_ASSERT(offsetof(CRTSocket, m_field28) == (sizeof(void*) == 8 ? 64 : 0x28));
C_ASSERT(offsetof(CRTSocket, m_transformA) == (sizeof(void*) == 8 ? 68 : 0x2C));
C_ASSERT(offsetof(CRTSocket, m_transformB) == (sizeof(void*) == 8 ? 96 : 0x48));
C_ASSERT(offsetof(CRTSocket, m_transformC) == (sizeof(void*) == 8 ? 124 : 0x64));
C_ASSERT(offsetof(CRTSocket, m_pPose) == (sizeof(void*) == 8 ? 152 : 0x80));
C_ASSERT(offsetof(CRTSocket, m_flags) == (sizeof(void*) == 8 ? 160 : 0x84));
C_ASSERT(offsetof(CRTSocket, m_scale) == (sizeof(void*) == 8 ? 164 : 0x88));
C_ASSERT(offsetof(CRTSocket, m_pWorldMatrix) == (sizeof(void*) == 8 ? 168 : 0x8C));
C_ASSERT(offsetof(CRTSocket, m_kind) == (sizeof(void*) == 8 ? 176 : 0x90));
C_ASSERT(offsetof(CRTSocket, m_bracketName) == (sizeof(void*) == 8 ? 180 : 0x94));
C_ASSERT(sizeof(CRTSocket) == (sizeof(void*) == 8 ? 184 : 0x98));
