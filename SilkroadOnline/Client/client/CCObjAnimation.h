#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>           // D3DXVECTOR3, D3DXMATRIX
#include "BSLib/PoolStl.h"       // LString (pooled std::string)
#include "ICompoundObj.h"        // the engine model interface wrapped by m_pAnim

struct SObjectDefinition;
struct SCompoundBounds;

// 0xA5B000 (a free function of the model's source file, CObjAnimation.cpp): the distance from pOrigin
// to the point where the segment pOrigin -> pEnd first crosses the box pBounds placed by the row
// matrix pTransform (a D3DXMATRIX); -1.0 when it misses (a bounding-sphere test first, then the 12
// triangles of the box), when there is no box or matrix, or when the box is inverted.
double RayDistanceToBounds(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pEnd,
                           const SCompoundBounds* pBounds, const void* pTransform);

// CCObjAnimation (RTTI .?AVCCObjAnimation@@, vftable 0xDE5BC0, 9 slots). No base. A thin wrapper over
// the engine model object m_pAnim, an ICompoundObj (CCompoundObj / CCompBldg / CCompSimple): every
// operation forwards to an ICompoundObj vtable slot and almost all guard on m_pAnim != 0. The slot
// numbers in the comments are the byte offsets of the forwarders' indirect calls / 4, read from the
// binary; they match ICompoundObj's declaration order. The derived class CCObjCharacter (0xDE5FD8)
// extends it. sizeof 0x30. One container, the resource-name LString at +0x0C.
//
// Animation handles are the void* records ICompoundObj::FindOrCreateAnimation (slot 42) returns. The
// play arguments are the words of the queued geometry commands (ICompoundObj slots 29/30/55): dwMode,
// dwParam5 and dwFlags are command words, fBlend the blend factor and fRange the range (clamped to 1).
class CCObjAnimation
{
public:
    // 0xA5B3A0: vptr; m_pAnim=0, m_dwResKey=0, empty name, m_pResData=0, m_fAnimParam=0.
    CCObjAnimation();
    // slot 0 / body 0xA5B3D0: release the model (if any), tidy the name string. Leaves m_pAnim
    // dangling (quirk 6).
    virtual ~CCObjAnimation();
    // slot 1 (0xA5B480): release the model and clear the name.
    virtual void ResetAnimationResource();
    // slot 2 (0xA5B520): resolve the ref-object record of dwRefObjId and load its model file.
    virtual void LoadCharacterAnimationResource(DWORD dwRefObjId, int nFlags);
    // slot 3 (0xA5B6D0): play the default-named animation (forwards to the fallback player).
    virtual void* PlayDefaultAnimation(int nIndex, DWORD dwMode, DWORD dwParam5, DWORD dwFlags, float fBlend, float fRange);
    // slot 4 (0xA5A9F0): play the default-named animation of kind nChannel on that channel.
    virtual void* PlayAnimationOnChannel(int nChannel, int nIndex, DWORD dwMode, DWORD dwParam5, DWORD dwFlags, float fBlend, float fRange);
    // slot 5 (0xA5ABA0): queue the per-handle command on the default-named animation (with fallback).
    virtual int  FindDefaultAnimation(int nIndex, DWORD dwParam);
    // slot 6 (0xA5ABC0): queue a weight command on the default-named animation.
    virtual void SetDefaultAnimationSpeed(int nIndex, float fWeight);
    // slot 7 (0xA5ABE0, nullsub): empty play hook; CCObjCharacter overrides it. Kept to preserve the
    // vtable slot count so derived overrides land at the right offsets (quirk 8).
    virtual void OnAnimationPlay(LString* pName, int nIndex);
    // slot 8 (0xA5AC60): refresh the model geometry and animation (ICompoundObj slot 27).
    virtual void RefreshAnimation();

    // ---- non-virtual members (forwarders / helpers) ----
    // 0xA5B4B0: Reset, then acquire the model for pPath and remember the name if it ends 'D'/'d'.
    void LoadAnimationByName(LString* pPath, int nFlags);
    // 0xA5B550: find pName (falling back to the default name), fire the hook, dispatch by handle kind.
    void* PlayNamedAnimationWithFallback(LString* pName, int nIndex, DWORD dwMode, DWORD dwParam5, DWORD dwFlags, float fBlend, float fRange);
    // 0xA5A930: like the above but no fallback and no local name copy.
    void* PlayNamedAnimation(LString* pName, int nIndex, DWORD dwMode, DWORD dwParam5, DWORD dwFlags, float fBlend, float fRange);
    // 0xA5AAA0: find pName (fallback unless bNoFallback), then queue a type-2 / type-5 command on it.
    int  SetAnimationOnHandle(LString* pName, int nIndex, DWORD dwParam, int bNoFallback);
    // 0xA5AB40: find pName, queue its weight command (ICompoundObj slot 48).
    void* SetNamedAnimationSpeed(LString* pName, int nIndex, float fWeight);
    // 0xA5A8E0: forward to ICompoundObj::FindOrCreateAnimation (no null guard - quirk 2).
    void* FindAnimation(LString* pName, int nIndex, int nKind);
    // 0xA5A900: whether FindAnimation returns a non-null handle.
    bool HasAnimation(LString* pName, int nIndex, int nKind);
    // 0xA5ABF0: add a resource to the model (ICompoundObj slot 15, guarded).
    int  AttachResource(void* pResource);
    // 0xA5AC40: remove the resource of key dwKey (ICompoundObj slot 61; guarded; quirk 1 on the null
    // path).
    void DetachResource(DWORD dwKey);
    // 0xA5A880 / 0xA5A8C0 / 0xA5A8A0: guarded single-argument forwarders (quirk 1 on the null path).
    void SetModelPosition(const D3DXVECTOR3* pPosition);   // ICompoundObj slot 10
    void SetModelYaw(float fYaw);                          // ICompoundObj slot 12
    void SetModelTransform(const D3DXMATRIX* pMatrix);     // ICompoundObj slot 3
    // 0xA5ACE0: transform of the model node strName, or NULL (slot 17; no null guard - quirk 2).
    void* FindNodeTransform(const LString& strName);
    // 0xA5AC80 / 0xA5ACB0: run the model's per-frame update (ICompoundObj slot 14) with this frame's
    // time (or nElapsedMs); the returned double is kept in m_fAnimParam.
    void SetAnimationBlendTime(int bActive, float fEmissionScale);
    void SetAnimationBlendTimeEx(int bActive, int nElapsedMs, float fEmissionScale);
    // 0xA5B280: ray distance to the model bounds (-1.0 when there is no model).
    double ComputeAnimationMetric(float* pRayOrigin, float* pRayEnd);
    // 0xA5B2C0: build a ray from a screen point then measure to the bounds.
    double ComputeAnimationMetricFromPosition(int* pScreenXY);

public:
    ICompoundObj*      m_pAnim;       // +0x04  engine model (0 when unloaded)
    DWORD              m_dwResKey;    // +0x08  resource key (2nd arg to the acquire helper)
    LString            m_strResName;  // +0x0C  (0x1C) remembered resource/animation-set name
    SObjectDefinition* m_pResData;    // +0x28  ref-object record of the model loaded by slot 2
    float              m_fAnimParam;  // +0x2C  last model-update result
};

C_ASSERT(sizeof(CCObjAnimation) == (sizeof(void*) == 8 ? 72 : 0x30));
C_ASSERT(offsetof(CCObjAnimation, m_pAnim) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CCObjAnimation, m_dwResKey) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CCObjAnimation, m_strResName) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CCObjAnimation, m_pResData) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(offsetof(CCObjAnimation, m_fAnimParam) == (sizeof(void*) == 8 ? 64 : 0x2C));

// 0xA5ADE0 (free, defined in CCObjAnimation.cpp): the world ray under the screen point (nScreenX, nScreenY):
// *pOrigin the eye, *pFar 5000 units along the ray. Returns pOrigin.
float* ScreenToWorldRay(int nScreenX, int nScreenY, float* pOrigin, float* pFar);
