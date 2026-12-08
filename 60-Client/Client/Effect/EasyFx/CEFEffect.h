#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>

#include "BSLib/PoolStl.h"
#include "Client/Effect/Engine/CEELinkedList.h"
#include "CEFChunkObj.h"
#include "CEFElement.h"
#include "IEasyFxEffect.h"
#include "SEFRenderPass.h"

class CEFEffect;
class CEFStoredEffect;
class CEFUpdater;

// CEELinkedList<CEFEffect> must see CEFEffect incomplete (the 0x30 list form of the original).
C_ASSERT(sizeof(CEELinkedList<CEFEffect>) == 0x30);

// CEFEffect (RTTI .?AVCEFEffect@@; bases CEFElement (+0x000), CEFChunkObj<CEFEffect,128> (+0x23C) and
// IEasyFxEffect (+0x240); vftables 0xE0F5DC (6 slots) / 0xE0F5D4 (CEFElement's chunk) / 0xE0F5CC /
// 0xE0F594 (13 slots); sizeof 0x2A8, pool 0x01114DC0). A running effect: the root element of the
// effect's element tree, the owner of its updater tree (one updater per node of the stored effect),
// and the IEasyFxEffect the game drives (Update / Render / placement). Its elements are kept in emission
// order for drawing; when batching is on (g_bEFBatchRender) Update sorts them into render passes by
// texture and render states.
//
// VTABLE (primary, declaration order == slot order):
//   0 ~CEFEffect (deleting 0xCAE9E0)   1 RequestRetirement 0xCAE7C0 (empty)
//   2 OnRetirementReady 0xCAE7D0 (empty)   3 QueueRetirement / 4 Init (CEFElement's)
//   5 InitializeFromStoredEffect 0xCAB470
// CEFChunkObj<CEFEffect,128> slot 0: Recycle 0xCAAE10. IEasyFxEffect slots 0..12: see below.
class CEFEffect : public CEFElement, public CEFChunkObj<CEFEffect, 128>, public IEasyFxEffect
{
public:
    // 0xCAE8E0 (inlined into the pool's Alloc 0xCAEA40)
    CEFEffect();

    // 0xCAE770 (the scalar deleting destructor 0xCAE9E0 is compiler-generated)
    virtual ~CEFEffect();

    // 0xCAE7C0 / 0xCAE7D0 (vslots 1 / 2): empty - an effect is only released (Release), never retired.
    virtual char RequestRetirement();
    virtual void OnRetirementReady();

    // 0xCAB470 (vslot 5): start the effect file pStored: into the effect list, its updater tree, the
    // root group, identity transform at the origin, the file's scale.
    virtual void InitializeFromStoredEffect(CEFStoredEffect* pStored);

    // IEasyFxEffect
    virtual char Update(DWORD dwTime);                          // 0xCAF550
    virtual void Render();                                      // 0xCAC6A0
    virtual void Release();                                     // 0xCAD560
    virtual void ResetFrame();                                  // 0xCA9440
    virtual int  SetLoop(char bLoop);                           // 0xCA9FD0
    virtual char IsLoop();                                      // 0xCA9450
    virtual void Translate(const D3DXVECTOR3* pDelta);          // 0xCA9F20
    virtual void SetTransform(const D3DXMATRIX* pTransform);    // 0xCAA020
    virtual void SetPosition(const D3DXVECTOR3* pPosition);     // 0xCA9460
    virtual char SetAlpha(char byAlpha);                        // 0xCA94C0
    virtual void SetScale(float fScale);                        // 0xCAA0B0
    virtual char GetAlpha();                                    // 0xCA94D0
    virtual int  SetHidden(int bHidden);                        // 0xCA9430

    // 0xCAEE80: a pooled effect with a fresh reference state.
    static CEFEffect* Create();

    // 0xCA93B0: the pool hook; a handed-out effect has not started, does not loop and is opaque.
    void ResetForPool(int bHandOut);

    // 0xCA9410: the file asks for render batches in strict draw order (only the last pass / batch is
    // merged into).
    BOOL IsBatchOrderKept();

    // 0xCA9EE0: one tick of the updater tree; FALSE once no group emits or holds elements any more.
    BOOL UpdateElements();

    // 0xCA9FA0: every element takes its render resource again (the stored object's shape changed).
    void RefreshRenderResources();

    // 0xCAB250: the group through which the root updater emits from the effect.
    void CreateRootGroup();

    // 0xCAEFF0: sort the elements (newest first) into render passes and batches.
    void BuildRenderBatches();

    // 0xCABDA0: draw element by element, each with its own states (g_bEFBatchRender off).
    void RenderUnbatched();

    // The drawing transform of every element by the view mode of its stored object (inline in
    // Render / RenderUnbatched).
    void ComposeElementWorldMatrices();

public:
    CEFStoredEffect*                m_pSource;          // +0x244 the effect file
    CEFGroup*                       m_pRootGroup;       // +0x248
    CEFEffect*                      m_pPrevEffect;      // +0x24C g_EFEffectList links
    CEFEffect*                      m_pNextEffect;      // +0x250
    CEFUpdater*                     m_pUpdater;         // +0x254 the root of the updater tree
    CEELinkedList<CEFElement>       m_elements;         // +0x258 every element, in emission order
    BYTE                            m_bStarted;         // +0x288 the first Update ran
    BYTE                            m_bLoop;            // +0x289 (holds a reference while set)
    BYTE                            m_byAlpha;          // +0x28A copied to g_byEFAlpha by Update
    BYTE                            m_bTransformDirty;  // +0x28B moved since the last update
    int                             m_nFrameStep;       // +0x28C the frames of the last Update (its dwTime), the age step of the life commands
    LVector<SEFRenderPass>::Type    m_renderPasses;     // +0x290 rebuilt by every Update (batching on)
    int                             m_bHidden;          // +0x2A0 the batched renderer skips the effect
};

C_ASSERT(offsetof(CEFEffect, m_pSource)          == 0x244);
C_ASSERT(offsetof(CEFEffect, m_pRootGroup)       == 0x248);
C_ASSERT(offsetof(CEFEffect, m_pPrevEffect)      == 0x24C);
C_ASSERT(offsetof(CEFEffect, m_pUpdater)         == 0x254);
C_ASSERT(offsetof(CEFEffect, m_elements)         == 0x258);
C_ASSERT(offsetof(CEFEffect, m_bStarted)         == 0x288);
C_ASSERT(offsetof(CEFEffect, m_nFrameStep)       == 0x28C);
C_ASSERT(offsetof(CEFEffect, m_renderPasses)     == 0x290);
C_ASSERT(offsetof(CEFEffect, m_bHidden)          == 0x2A0);
C_ASSERT(sizeof(CEFEffect) == 0x2A8);

// 0xEDBC28 (links 0x24C / 0x250 set by the static initializer 0xD7B4A0): every running effect.
extern CEELinkedList<CEFEffect> g_EFEffectList;

// 0xEDBD44: draw through render passes (CEFEffect::BuildRenderBatches / CEFRenderSystem), default on.
extern int g_bEFBatchRender;

// 0xEDBD40: the alpha of the effect updated last (CEFEffect::Update).
extern BYTE g_byEFAlpha;
