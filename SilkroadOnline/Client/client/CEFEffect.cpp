#include "CEFEffect.h"

#include <string.h>          // memcmp

#include "BSLib/BSDebug.h"   // BSAssertDialog
#include "CEFRenderSystem.h"
#include "CEFStoredEffect.h"
#include "CEFSystem.h"         // ReleaseEFStoredEffect
#include "EFGlobal.h"          // g_matEFBillboard / g_matEFBillboardUp
#include "CEFUpdater.h"
#include "CRStateMgr.h"
#include "EngineCommon/EngineMath.h"   // Vector4
#include "IEECommand.h"

CEELinkedList<CEFEffect> g_EFEffectList(&CEFEffect::m_pPrevEffect, &CEFEffect::m_pNextEffect);   // 0xEDBC28
int  g_bEFBatchRender = 1;     // 0xEDBD44
BYTE g_byEFAlpha = 0xFF;       // 0xEDBD40


// The view modes of a stored object's view command (its m_nCommandId).
enum
{
    EF_VIEW_NONE            = 0,    // the element's own orientation
    EF_VIEW_BILLBOARD       = 1,    // faces the camera
    EF_VIEW_BILLBOARD_UP    = 2,    // faces the camera, upright
    EF_VIEW_AXIS            = 3     // turned around its moving direction
};

// The world transform of the device and the copy the render-state manager keeps (inline in the
// original).
static void SetWorldTransform(const D3DXMATRIX& matWorld)
{
    g_RStateMgr.m_pTransformCache->matWorld = matWorld;
    g_RStateMgr.m_pDevice->SetTransform(D3DTS_WORLD, &matWorld);
}

// The states every effect draw starts from (inline at the top of Render / RenderUnbatched).
static void BeginEffectStates()
{
    g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_SPECULARENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);
}

// The engine defaults back after an effect (inline at the end of Render / RenderUnbatched); the
// alpha argument 2 of stage 0 is not restored.
static void EndEffectStates()
{
    g_RStateMgr.SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
    g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, TRUE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTexture(0, NULL);

    D3DXMATRIX matIdentity;
    D3DXMatrixIdentity(&matIdentity);
    SetWorldTransform(matIdentity);
}

// The stored object an element runs.
static CEFStoredObject* StoredObjectOf(CEFElement* pElement)
{
    return pElement->m_pGroup->m_pUpdater->m_pStoredObject;
}

// One element by the render command of its stored object (the switch of Render / RenderUnbatched).
static void RenderElement(CEFElement* pElement, IEECommand* pRenderCommand)
{
    if (!pRenderCommand)
        return;
    switch (pRenderCommand->m_nCommandId)
    {
        case CEFElement::EF_RENDER_QUAD:         pElement->RenderQuad();         break;
        case CEFElement::EF_RENDER_MESH:         pElement->RenderMesh();         break;
        case CEFElement::EF_RENDER_RIBBON:       pElement->RenderRibbon();       break;
        case CEFElement::EF_RENDER_SPLINE_RIBBON: pElement->RenderSplineRibbon(); break;
        case CEFElement::EF_RENDER_TRAIL:        pElement->RenderTrail();        break;
        default:                                 break;
    }
}

// 0xCAE8E0
CEFEffect::CEFEffect()
    : m_pSource(NULL),
      m_pUpdater(NULL),
      m_elements(&CEFElement::m_pPrevEffectElement, &CEFElement::m_pNextEffectElement),
      m_nFrameStep(0),
      m_bHidden(0)
{
    // The root group, the effect links and the four state bytes are left to InitializeFromStoredEffect,
    // the effect list and ResetForPool.
}

// 0xCAE770
CEFEffect::~CEFEffect()
{
}

// 0xCAE7C0
char CEFEffect::RequestRetirement()
{
    return 0;   // empty in the original (the return register is not set)
}

// 0xCAE7D0
void CEFEffect::OnRetirementReady()
{
}

// 0xCAEE80
CEFEffect* CEFEffect::Create()
{
    CEFEffect* pEffect = CEFChunkObj<CEFEffect, 128>::Allocate();
    pEffect->m_referenceCount = 0;
    pEffect->m_retirementRequested = 0;
    pEffect->m_retirementDispatched = 0;
    return pEffect;
}

// 0xCA93B0
void CEFEffect::ResetForPool(int bHandOut)
{
    if (bHandOut)
    {
        m_bStarted = 0;
        m_bLoop = 0;
        m_byAlpha = 0xFF;
        m_bTransformDirty = 0;
        m_bHidden = 0;
        m_nFrameStep = 0;
    }
}

// 0xCA9410
BOOL CEFEffect::IsBatchOrderKept()
{
    return m_pSource ? (m_pSource->m_dwFlags & 1) : FALSE;
}

// 0xCA9EE0
BOOL CEFEffect::UpdateElements()
{
    ++m_nFrame;
    m_pUpdater->Update();
    for (CEFGroup* pGroup = m_pUpdater->m_groups.GetHead(); pGroup; pGroup = m_pUpdater->m_groups.GetNext(pGroup))
    {
        if (!pGroup->m_bEmissionFinished || pGroup->m_referenceCount)
            return TRUE;
    }
    return FALSE;
}

// 0xCA9FA0
void CEFEffect::RefreshRenderResources()
{
    for (CEFElement* pElement = m_elements.GetHead(); pElement; pElement = m_elements.GetNext(pElement))
        pElement->CacheRenderResource();
}

// 0xCAB250
void CEFEffect::CreateRootGroup()
{
    CEFGroup* pGroup = CEFGroup::Allocate();
    pGroup->m_referenceCount = 0;
    pGroup->m_retirementRequested = 0;
    pGroup->m_retirementDispatched = 0;
    m_pRootGroup = pGroup;
    pGroup->m_pUpdater = m_pUpdater;
    m_pRootGroup->m_pSourceElement = this;
    m_pRootGroup->ResetCursors();
    ++m_referenceCount;
    m_groups.Append(m_pRootGroup);
    m_pUpdater->m_groups.Append(m_pRootGroup);
    m_nFrame = -1;
    m_pUpdater->Update();
}

// 0xCAB470
void CEFEffect::InitializeFromStoredEffect(CEFStoredEffect* pStored)
{
    m_pSource = pStored;
    g_EFEffectList.Append(this);
    m_pUpdater = pStored->InstantiateUpdater(this);
    m_pGroup = NULL;
    D3DXMatrixIdentity(&m_matLocal);
    D3DXMatrixIdentity(&m_matResolved);
    D3DXMatrixIdentity(&m_matRotationVelocity);
    m_vPosition = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_vSavedPosition = m_vPosition;
    m_vDisplacement = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    D3DXMatrixIdentity(&m_matShapeRotation);
    D3DXMatrixIdentity(&m_matShapeRotVelocity);
    m_dwDiffuse = 0xFFFFFFFF;
    m_vScale = D3DXVECTOR3(pStored->m_fScale, pStored->m_fScale, pStored->m_fScale);
    m_bMatrixChanged = 0;
    CreateRootGroup();
}

// 0xCAF550
char CEFEffect::Update(DWORD dwTime)
{
    g_byEFAlpha = m_byAlpha;
    if (!m_bStarted)
    {
        m_matResolved = m_matLocal;
        m_vSavedPosition = m_vPosition;
        m_bTransformDirty = 1;
        m_bMatrixChanged = 1;
        m_bStarted = 1;
    }

    if (dwTime)
    {
        m_nFrameStep = (int)dwTime;
        // The change of the effect's orientation since the last tick, for the elements that follow it.
        D3DXMatrixInverse(&m_matResolved, NULL, &m_matResolved);
        m_matResolved *= m_matLocal;
        if (!UpdateElements())
            return 0;

        // A looping effect re-arms its retired elements instead of letting them go.
        if (m_bLoop)
        {
            CEELinkedList<CEFElement>& retired = m_pUpdater->m_retiredElements;
            for (CEFElement* pElement = retired.GetHead(); pElement; pElement = retired.GetNext(pElement))
            {
                pElement->m_bRetireQueued = 0;
                pElement->m_nFrame = 0;
            }
            retired.Clear();
        }

        m_matResolved = m_matLocal;
        m_vSavedPosition = m_vPosition;
        m_bTransformDirty = 0;
        m_bMatrixChanged = 0;
    }

    if (g_bEFBatchRender)
        BuildRenderBatches();
    return 1;
}

// 0xCAEFF0
void CEFEffect::BuildRenderBatches()
{
    m_renderPasses.clear();
    BOOL bKeepOrder = IsBatchOrderKept();

    for (CEFElement* pElement = m_elements.GetTail(); pElement; pElement = m_elements.GetPrev(pElement))
    {
        CEFStoredObject* pSObj = StoredObjectOf(pElement);
        if (!pSObj && !BSAssertDialog(169, "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\EasyFxComposer\\EASYFXLIB\\EFEffect.cpp", "pSObj"))
            __debugbreak();

        // The pass: a depth-writing mesh joins only the last pass (when it is a mesh pass of its
        // texture); anything else searches the passes backwards to the last mesh pass (only the
        // last one when the order is kept).
        int nPasses = (int)m_renderPasses.size();
        int nPass = -1;
        BYTE bZWrite = 0;
        IEECommand* pRenderCommand = pSObj->m_renderCommand.m_pCommand;
        if (!pElement->m_bNoZWrite && pRenderCommand && pRenderCommand->m_nCommandId == CEFElement::EF_RENDER_MESH)
        {
            bZWrite = 1;
            if (nPasses > 0 && m_renderPasses[nPasses - 1].bZWrite
                && m_renderPasses[nPasses - 1].pTexture == pElement->m_pTexture)
                nPass = nPasses - 1;
        }
        else
        {
            int nLowest = (bKeepOrder && nPasses > 1) ? nPasses - 1 : 0;
            for (int i = nPasses - 1; i >= nLowest; --i)
            {
                if (m_renderPasses[i].bZWrite)
                    break;
                if (m_renderPasses[i].pTexture == pElement->m_pTexture)
                {
                    nPass = i;
                    break;
                }
            }
        }
        if (nPass < 0)
        {
            SEFRenderPass pass;
            pass.pTexture = pElement->m_pTexture;
            pass.bZWrite = bZWrite;
            nPass = (int)m_renderPasses.size();
            m_renderPasses.push_back(pass);
        }

        // The batch: the same render states, searched backwards (only the last one when the order is
        // kept).
        LVector<SEFRenderBatch>::Type& batches = m_renderPasses[nPass].batches;
        int nBatches = (int)batches.size();
        int nLowest = (bKeepOrder && nBatches > 1) ? nBatches - 1 : 0;
        int nBatch = nBatches - 1;
        for (; nBatch >= nLowest; --nBatch)
        {
            if (!memcmp(&batches[nBatch].states, &pSObj->m_renderData.states, sizeof(SEFRenderStates)))
                break;
        }
        if (nBatch >= nLowest)
        {
            batches[nBatch].elements.push_back(pElement);
        }
        else
        {
            SEFRenderBatch batch;
            batch.states = pSObj->m_renderData.states;
            batch.elements.push_back(pElement);
            batches.push_back(batch);
        }
    }
}

// Inline in Render / RenderUnbatched: the drawing transform of every element (newest first) by the
// view mode of its stored object, its position in the translation row.
void CEFEffect::ComposeElementWorldMatrices()
{
    for (CEFElement* pElement = m_elements.GetTail(); pElement; pElement = m_elements.GetPrev(pElement))
    {
        const D3DXMATRIX* pBase;
        switch (StoredObjectOf(pElement)->m_viewCommand.m_pCommand->m_nCommandId)
        {
            case EF_VIEW_NONE:          pBase = &pElement->m_matLocal;  break;
            case EF_VIEW_BILLBOARD:     pBase = &g_matEFBillboard;      break;
            case EF_VIEW_BILLBOARD_UP:  pBase = &g_matEFBillboardUp;    break;
            case EF_VIEW_AXIS:          pBase = NULL;                   break;
            default:                    continue;
        }

        pElement->m_matWorld = pElement->m_matShapeRotation;
        if (pBase)
        {
            pElement->m_matWorld *= *pBase;
        }
        else if (0.0f != pElement->m_vDisplacement.x || 0.0f != pElement->m_vDisplacement.y
                 || 0.0f != pElement->m_vDisplacement.z)
        {
            // The y axis turned onto the moving direction (nothing to do when it already is up).
            D3DXVECTOR3 vAxis = pElement->m_vDisplacement;
            D3DXVec3Normalize(&vAxis, &vAxis);
            if (0.0f != vAxis.x || 1.0f != vAxis.y || 0.0f != vAxis.z)
            {
                D3DXMATRIX matAxis;
                D3DXMatrixIdentity(&matAxis);
                D3DXVECTOR3 vUp(0.0f, 1.0f, 0.0f);
                D3DXVECTOR3 vSide;
                D3DXVec3Cross(&vSide, &vAxis, &vUp);
                matAxis._21 = vAxis.x;
                matAxis._22 = vAxis.y;
                matAxis._23 = vAxis.z;
                matAxis._31 = vSide.x;
                matAxis._32 = vSide.y;
                matAxis._33 = vSide.z;
                matAxis._34 = 0.0f;
                reinterpret_cast<Vector4*>(matAxis.m[2])->Normalize();
                matAxis._11 = matAxis._33 * matAxis._22 - matAxis._32 * matAxis._23;
                matAxis._12 = matAxis._23 * matAxis._31 - matAxis._33 * matAxis._21;
                matAxis._13 = matAxis._21 * matAxis._32 - matAxis._31 * matAxis._22;
                reinterpret_cast<Vector4*>(matAxis.m[0])->Normalize();
                pElement->m_matWorld *= matAxis;
            }
        }
        pElement->m_matWorld._41 = pElement->m_vPosition.x;
        pElement->m_matWorld._42 = pElement->m_vPosition.y;
        pElement->m_matWorld._43 = pElement->m_vPosition.z;
    }
}

// The effect's scale as the device world transform, the transform pass of the elements again when the
// effect moved, then the drawing transforms (inline at the top of Render / RenderUnbatched).
static void PrepareEffectTransforms(CEFEffect* pEffect)
{
    D3DXMATRIX matScale;
    D3DXMatrixIdentity(&matScale);
    matScale._11 = pEffect->m_vScale.x;
    matScale._22 = pEffect->m_vScale.y;
    matScale._33 = pEffect->m_vScale.z;
    SetWorldTransform(matScale);

    if (pEffect->m_bTransformDirty || pEffect->m_bMatrixChanged)
    {
        D3DXMatrixInverse(&pEffect->m_matResolved, NULL, &pEffect->m_matResolved);
        pEffect->m_matResolved *= pEffect->m_matLocal;
        pEffect->m_pUpdater->UpdateElementTransforms();
        pEffect->m_matResolved = pEffect->m_matLocal;
        pEffect->m_vSavedPosition = pEffect->m_vPosition;
        pEffect->m_bTransformDirty = 0;
        pEffect->m_bMatrixChanged = 0;
    }
    pEffect->ComposeElementWorldMatrices();
}

// 0xCAC6A0
void CEFEffect::Render()
{
    // A hidden effect is not drawn by either path (the original tests it only in the batched path,
    // after the effect's states were set).
    if (!m_bStarted || m_bHidden)
        return;
    if (!g_bEFBatchRender)
    {
        RenderUnbatched();
        return;
    }

    g_EFRenderSystem.SetRenderMode(1);
    BeginEffectStates();
    PrepareEffectTransforms(this);

    g_EFRenderSystem.BeginRender();
    g_EFRenderSystem.SetTexture(NULL);
    g_EFRenderSystem.SetRenderStates(NULL);
    for (LVector<SEFRenderPass>::Type::iterator itPass = m_renderPasses.begin(); itPass != m_renderPasses.end(); ++itPass)
    {
        if (itPass->bZWrite)
            g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
        g_EFRenderSystem.SetTexture(itPass->pTexture);
        for (LVector<SEFRenderBatch>::Type::iterator itBatch = itPass->batches.begin(); itBatch != itPass->batches.end(); ++itBatch)
        {
            g_EFRenderSystem.SetRenderStates(&itBatch->states);
            for (LVector<CEFElement*>::Type::iterator it = itBatch->elements.begin(); it != itBatch->elements.end(); ++it)
                RenderElement(*it, StoredObjectOf(*it)->m_renderCommand.m_pCommand);
            g_EFRenderSystem.Flush();
        }
        if (itPass->bZWrite)
            g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    }
    g_EFRenderSystem.SetTexture(NULL);
    g_EFRenderSystem.SetRenderStates(NULL);
    EndEffectStates();
}

// 0xCABDA0
void CEFEffect::RenderUnbatched()
{
    g_EFRenderSystem.SetRenderMode(0);
    BeginEffectStates();
    PrepareEffectTransforms(this);

    g_EFRenderSystem.BeginRender();
    CEFStoredObject* pLastStored = NULL;
    IDirect3DTexture9* pTexture = NULL;
    for (CEFElement* pElement = m_elements.GetTail(); pElement; pElement = m_elements.GetPrev(pElement))
    {
        CEFStoredObject* pStored = StoredObjectOf(pElement);
        if (pStored == pLastStored)
        {
            if (pTexture != pElement->m_pTexture)
            {
                g_EFRenderSystem.Flush();
                pTexture = pElement->m_pTexture;
                g_RStateMgr.SetTexture(0, pTexture);
            }
        }
        else
        {
            // A new stored object: its texture and render states.
            g_EFRenderSystem.Flush();
            pTexture = pElement->m_pTexture;
            pLastStored = pStored;
            g_RStateMgr.SetTexture(0, pTexture);

            const SEFRenderStates& states = pStored->m_renderData.states;
            g_RStateMgr.SetRenderState(D3DRS_CULLMODE, states.dwCullMode);
            g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, states.dwSrcBlend);
            g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, states.dwDestBlend);
            g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, states.dwColorOp);
            g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, states.dwColorArg1);
            g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, states.dwColorArg2);
            g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, states.dwAlphaOp);
            g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, states.dwAlphaArg1);
            g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, states.dwAlphaArg2);
        }
        RenderElement(pElement, pStored->m_renderCommand.m_pCommand);
    }
    g_EFRenderSystem.EndRender();
    EndEffectStates();
}

// 0xCAD560
// (The original zeroes the reference count here; Create sets it for the next user.)
void CEFEffect::Release()
{
    if (m_pUpdater)
    {
        m_pUpdater->ReleaseHierarchy();
        m_pUpdater = NULL;
    }
    g_EFEffectList.Remove(this);
    ReleaseEFStoredEffect(m_pSource);
    CEFChunkObj<CEFEffect, 128>::ms_pool.Free(this);
}

// 0xCA9440
void CEFEffect::ResetFrame()
{
    m_nFrame = -1;
}

// 0xCA9FD0
int CEFEffect::SetLoop(char bLoop)
{
    if (!m_bLoop && bLoop)
        ++m_referenceCount;
    if (m_bLoop && !bLoop)
    {
        if (m_referenceCount-- == 1 && m_retirementRequested == 1)
        {
            m_retirementDispatched = 1;
            OnRetirementReady();    // empty for an effect
        }
    }
    m_bLoop = bLoop;
    return 1;
}

// 0xCA9450
char CEFEffect::IsLoop()
{
    return m_bLoop;
}

// 0xCA9F20
void CEFEffect::Translate(const D3DXVECTOR3* pDelta)
{
    if (!m_bStarted)
        return;
    m_vPosition += *pDelta;
    m_vSavedPosition += *pDelta;
    m_pUpdater->TranslateElements(pDelta);
}

// 0xCAA020
// SetTransform / SetPosition keep the previous position for a zero scale (the original divides by it).
void CEFEffect::SetTransform(const D3DXMATRIX* pTransform)
{
    m_matLocal = *pTransform;
    m_matLocal._41 = 0.0f;
    m_matLocal._42 = 0.0f;
    m_matLocal._43 = 0.0f;
    m_bMatrixChanged = 1;
    m_bTransformDirty = 1;
    if (m_vScale.x == 0.0f || m_vScale.y == 0.0f || m_vScale.z == 0.0f)
        return;
    m_vPosition = D3DXVECTOR3(pTransform->_41, pTransform->_42, pTransform->_43);
    m_vPosition.x /= m_vScale.x;
    m_vPosition.y /= m_vScale.y;
    m_vPosition.z /= m_vScale.z;
}

// 0xCA9460
void CEFEffect::SetPosition(const D3DXVECTOR3* pPosition)
{
    if (m_vScale.x == 0.0f || m_vScale.y == 0.0f || m_vScale.z == 0.0f)
        return;
    m_vPosition = *pPosition;
    m_bTransformDirty = 1;
    m_vPosition.x /= m_vScale.x;
    m_vPosition.y /= m_vScale.y;
    m_vPosition.z /= m_vScale.z;
}

// 0xCA94C0
char CEFEffect::SetAlpha(char byAlpha)
{
    m_byAlpha = byAlpha;
    return byAlpha;
}

// 0xCAA0B0: the positions are kept in units of the scale, so the effect is moved back to where it was
// (no started check, unlike Translate).
void CEFEffect::SetScale(float fScale)
{
    D3DXVECTOR3 vOld = m_vPosition;
    m_vPosition.x *= m_vScale.x;
    m_vPosition.y *= m_vScale.y;
    m_vPosition.z *= m_vScale.z;

    float fNewScale = m_pSource->m_fScale * fScale;
    m_vScale = D3DXVECTOR3(fNewScale, fNewScale, fNewScale);
    m_vPosition.x /= m_vScale.x;
    m_vPosition.y /= m_vScale.y;
    m_vPosition.z /= m_vScale.z;

    D3DXVECTOR3 vDelta = m_vPosition - vOld;
    m_vSavedPosition = m_vPosition;
    m_pUpdater->TranslateElements(&vDelta);
}

// 0xCA94D0
char CEFEffect::GetAlpha()
{
    return m_byAlpha;
}

// 0xCA9430
int CEFEffect::SetHidden(int bHidden)
{
    m_bHidden = bHidden;
    return bHidden;
}
