#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXMATRIX
#include "client/CRTSocket.h" // base (ported)
#include "EngineCommon/MemPool.h" // CMemPool (g_runtimeBonePool)

// CRTBone (RTTI .?AVCRTBone@@, vftable 0xE0DC38, 7 slots) : public CRTSocket. sizeof 0xB4, kind 1.
//
// The animated runtime socket of a skeleton render branch: a bone that accumulates a blended local
// transform from one or more animation layers and resolves it, through its attachment parent, into the
// three pose matrices the skin reads. Allocated only from the per-kind bone pool (CMemPool<...,CRTBone,
// 1000,1> @0x1114468, allocator 0xC51D30 -- see CRTBranch.cpp), never plain-new'd. Source compiland:
// objengine RTSkeleton.cpp. Obj in CRTBone.cpp (ctor 0xC51BA0, scalar deleting dtor 0xC51E60, the five
// CRTSocket slot overrides, and the private pose helpers).
//
// The blend works in two layers held in the inherited local transforms:
//   m_transformB (+0x48) = the pending layer being accumulated this frame (BlendTransform / FlushBlend),
//   m_transformA (+0x2C) = the committed layer the pose is built from (weight m_animWeight).
// FlushBlend folds the pending layer into the committed one; ResetBlend drops both weights to zero.
class CRTBone : public CRTSocket
{
public:
    // 0xC51BA0: CRTSocket() runs first; install the vftable, set kind 1, clear the bracket-name byte
    // (unlike CRTDummy), zero both blend weights and the attach mode, zero the A4/A8/AC triple and set
    // m_fieldB0 to 1.0.
    CRTBone();

    // slot 0 (0xC51E60): the base teardown runs through the virtual CRTSocket destructor; the compiler
    // emits the scalar deleting thunk (free(this) when flags bit0 is set). No own members to release.
    virtual ~CRTBone();

    // slot 2 (0xC48E30): accumulate one animation layer into the pending transform (m_transformB),
    // weighted by `weight`. The first layer of a frame is copied in; later layers are blended toward it
    // (translation lerp, quaternion slerp) by weight/(pending+weight).
    virtual void BlendTransform(float weight, const STransform7* pTransform);

    // slot 3 (0xC4BC20): flush/compute this bone and recurse. When !bOnlyDirty or the dirty bit is set,
    // compute the pose for the current attach mode, optionally apply scale, then recurse into children.
    virtual void UpdateTransformRecursive(char bOnlyDirty);

    // slot 4 (0xC47A10): drop both blend weights to zero (when !bOnlyDirty or the dirty bit is set).
    virtual void ResetBlend(char bOnlyDirty);

    // slot 5 (0xC48EF0): fold the pending layer (m_transformB) into the committed layer (m_transformA),
    // clamping the total committed weight to 1.0 (when !bOnlyDirty or the dirty bit is set).
    virtual void FlushBlend(char bOnlyDirty);

    // slot 6 (0xC4AB50): compute this bone's pose for the current attach mode, then apply scale if the
    // has-scale flag (bit1) is set. Non-recursive.
    virtual void UpdateTransform();

    // 0xC4A180: build the world matrix from the model pose, scaled by m_scale, into m_pWorldMatrix.
    // Only called when the has-scale flag (bit1) is set; asserts m_pWorldMatrix is non-null.
    void ApplyScale();

    // 0xC4BCB0: like UpdateTransformRecursive but the local transform is pre-scaled by `scale` and the
    // normal-mode model pose skips the parent multiply. Only caller is a CRTBranch-side method (0xC4BFF0).
    void UpdateTransformScaled(char bOnlyDirty, float scale, char bRecurse);

private:
    // 0xC49F20: attach mode 0 -- the committed local transform, chained through the attachment parent.
    void ComputePoseNormal();
    // 0xC48FE0: attach mode 1 -- attached to an external socket; chains through the parent's skin pose.
    void ComputePoseAttached();

public:
    float m_animWeight;     // +0x98  committed weight accumulated into m_transformA (ctor 0.0)
    float m_pendingWeight;  // +0x9C  pending weight accumulated into m_transformB (ctor 0.0)
    int   m_attachMode;     // +0xA0  0 = normal (via m_pParent), 1 = attached to external socket (ctor 0)
    float m_fieldA4;        // +0xA4  ctor 0.0; not read in this batch (A4/A8/AC look like a vec3)
    float m_fieldA8;        // +0xA8  ctor 0.0
    float m_fieldAC;        // +0xAC  ctor 0.0
    float m_fieldB0;        // +0xB0  ctor 1.0; unproven (a second scale/multiplier?)
};

#ifdef _WIN64
C_ASSERT(sizeof(void*) == 8);
#else
C_ASSERT(sizeof(void*) == 4);
#endif
C_ASSERT(offsetof(CRTBone, m_animWeight) == (sizeof(void*) == 8 ? 184 : 0x98));
C_ASSERT(offsetof(CRTBone, m_pendingWeight) == (sizeof(void*) == 8 ? 188 : 0x9C));
C_ASSERT(offsetof(CRTBone, m_attachMode) == (sizeof(void*) == 8 ? 192 : 0xA0));
C_ASSERT(offsetof(CRTBone, m_fieldA4) == (sizeof(void*) == 8 ? 196 : 0xA4));
C_ASSERT(offsetof(CRTBone, m_fieldA8) == (sizeof(void*) == 8 ? 200 : 0xA8));
C_ASSERT(offsetof(CRTBone, m_fieldAC) == (sizeof(void*) == 8 ? 204 : 0xAC));
C_ASSERT(offsetof(CRTBone, m_fieldB0) == (sizeof(void*) == 8 ? 208 : 0xB0));
C_ASSERT(sizeof(CRTBone) == (sizeof(void*) == 8 ? 216 : 0xB4));

// 0x1114468 ("S00053"): the pool every runtime bone comes from (New 0xC51D30, Delete 0xC4AEE0).
extern CMemPool<0x5330303035330000ui64, CRTBone, 1000, 1> g_runtimeBonePool;
