#include "CEFUpdater.h"

#include "CEFEffect.h"
#include "CEFElement.h"
#include "CEFStoredObject.h"
#include "EasyFx.h"
#include "IEECommand.h"
#include "SEFStaticEmit.h"
#include "SEECFuncP0.h"
#include "SEECFuncP1.h"

// The commands of the emit and user programs that call the updater ("ProgramUpdate", "StaticEmit").
C_ASSERT(sizeof(SEECFuncP0<CEFUpdater>) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(sizeof(SEECFuncP1<CEFUpdater, SEFStaticEmit>) == (sizeof(void*) == 8 ? 32 : 0x14));

// 0xC85D30
CEFUpdater::CEFUpdater()
    : m_children(&CEFUpdater::m_pPrevSibling, &CEFUpdater::m_pNextSibling),
      m_groups(&CEFGroup::m_pPrevUpdaterGroup, &CEFGroup::m_pNextUpdaterGroup),
      m_elements(&CEFElement::m_pPrevElement, &CEFElement::m_pNextElement),
      m_retiredElements(&CEFElement::m_pPrevRetired, &CEFElement::m_pNextRetired),
      m_transformElements(&CEFElement::m_pPrevTransform, &CEFElement::m_pNextTransform)
{
    // The stored object, the effect, the sibling links and the tail snapshots are left to the
    // creator (CEFStoredObject::InstantiateUpdater) and to the parent's child list.
}

// 0xC85E50
CEFUpdater::~CEFUpdater()
{
}

// 0xC85E80
void CEFUpdater::ResetForPool(int bHandOut)
{
    if (bHandOut)
        m_retiredElements.Clear();
}

// 0xC85EA0
// The final Recycle hands this updater back to the pool: it is not touched afterwards.
void CEFUpdater::ReleaseHierarchy()
{
    for (CEFUpdater* pChild = m_children.GetHead(); pChild; )
    {
        CEFUpdater* pNext = m_children.GetNext(pChild);
        pChild->ReleaseHierarchy();
        pChild = pNext;
    }
    m_children.Clear();

    for (CEFElement* pElement = m_elements.GetHead(); pElement; )
    {
        CEFElement* pNext = m_elements.GetNext(pElement);
        pElement->RequestRetirement();
        pElement = pNext;
    }

    for (CEFGroup* pGroup = m_groups.GetHead(); pGroup; )
    {
        CEFGroup* pNext = m_groups.GetNext(pGroup);
        pGroup->RequestRetirement();
        pGroup = pNext;
    }

    Recycle();
}

// 0xC85F20
void CEFUpdater::Update()
{
    CEFStoredObject* pStored = m_pStoredObject;

    // The queued elements retire. The next link is read after the call on purpose (the original
    // order; RequestRetirement leaves the retire-queue links alone).
    for (CEFElement* pRetired = m_retiredElements.GetHead(); pRetired; )
    {
        pRetired->RequestRetirement();
        pRetired = m_retiredElements.GetNext(pRetired);
    }
    m_retiredElements.Clear();

    pStored->m_beginProgram.Execute(this);
    m_pGroupTailSnapshot = m_groups.GetTail();
    m_pElementTailSnapshot = m_elements.GetTail();
    pStored->m_emitProgram.Execute(this);
    pStored->m_updateProgram.Execute(this);

    for (CEFElement* pElement = m_transformElements.GetHead(); pElement; pElement = m_transformElements.GetNext(pElement))
    {
        CEFGroup* pGroup = pElement->m_pGroup;
        pElement->m_bNoZWrite = 0;

        if (pStored->m_bResolveMatrix)
            pElement->m_matResolved = pElement->m_matLocal;
        if (pStored->m_bSavePosition)
            pElement->m_vSavedPosition = pElement->m_vPosition;
        pElement->m_bMatrixChanged = 0;

        // Follow the source of the position: rotate around its position by its change of the frame.
        CEFElement* pPositionSource = pGroup->m_pPositionSource;
        if (pPositionSource && pPositionSource->m_bMatrixChanged)
        {
            pElement->m_vPosition -= pPositionSource->m_vSavedPosition;
            TransformPoint3Affine(&pElement->m_vPosition, &pPositionSource->m_matResolved);
            pElement->m_vPosition += pPositionSource->m_vSavedPosition;
        }

        CEFElement* pMatrixSource = pGroup->m_pMatrixSource;
        if (pMatrixSource && pMatrixSource->m_bMatrixChanged)
        {
            pElement->m_matLocal *= pMatrixSource->m_matResolved;
            pElement->m_bMatrixChanged = 1;
        }

        // The displacement is a direction: only the 3x3 part turns it (the original transforms it as a
        // point, translation included).
        CEFElement* pDisplacementSource = pGroup->m_pDisplacementSource;
        if (pDisplacementSource && pDisplacementSource->m_bMatrixChanged)
        {
            const D3DXVECTOR3 vDisplacement = pElement->m_vDisplacement;
            D3DXVec3TransformNormal(&pElement->m_vDisplacement, &vDisplacement,
                                    &pDisplacementSource->m_matResolved);
        }

        if (pStored->m_bConcatenateExtraMatrix)
        {
            pElement->m_matLocal *= pElement->m_matRotationVelocity;
            pElement->m_bMatrixChanged = 1;
        }

        // Follow the anchor's move of the frame (no changed test).
        if (CEFElement* pAnchor = pGroup->m_pPositionAnchor)
        {
            pElement->m_vPosition -= pAnchor->m_vSavedPosition;
            pElement->m_vPosition += pAnchor->m_vPosition;
        }

        pElement->m_vPosition += pElement->m_vDisplacement;

        if (pStored->m_bComposeMatrix130)
            pElement->m_matShapeRotation = pElement->m_matShapeRotVelocity * pElement->m_matShapeRotation;
    }

    pStored->m_transformProgram.Execute(this);

    // The change of every orientation over the frame: inverse(start) * now. The transform program may
    // have changed the list, so it is walked again.
    if (pStored->m_bResolveMatrix)
    {
        for (CEFElement* pElement = m_transformElements.GetHead(); pElement; pElement = m_transformElements.GetNext(pElement))
        {
            D3DXMatrixInverse(&pElement->m_matResolved, NULL, &pElement->m_matResolved);
            pElement->m_matResolved *= pElement->m_matLocal;
        }
    }

    // The next link is read after the call (the original order).
    for (CEFUpdater* pChild = m_children.GetHead(); pChild; pChild = m_children.GetNext(pChild))
        pChild->Update();

    if (IEECommand* pExtinct = pStored->m_extinctCommand.m_pCommand)
        pExtinct->Execute(this);
}

// 0xC863A0
void CEFUpdater::UpdateElementTransforms()
{
    CEFStoredObject* pStored = m_pStoredObject;
    for (CEFElement* pElement = m_transformElements.GetHead(); pElement; pElement = m_transformElements.GetNext(pElement))
    {
        CEFGroup* pGroup = pElement->m_pGroup;
        if (pStored->m_bResolveMatrix)
            pElement->m_matResolved = pElement->m_matLocal;
        if (pStored->m_bSavePosition)
            pElement->m_vSavedPosition = pElement->m_vPosition;
        pElement->m_bMatrixChanged = 0;

        CEFElement* pPositionSource = pGroup->m_pPositionSource;
        if (pPositionSource && pPositionSource->m_bMatrixChanged)
        {
            pElement->m_vPosition -= pPositionSource->m_vSavedPosition;
            TransformPoint3Affine(&pElement->m_vPosition, &pPositionSource->m_matResolved);
            pElement->m_vPosition += pPositionSource->m_vSavedPosition;
        }

        CEFElement* pMatrixSource = pGroup->m_pMatrixSource;
        if (pMatrixSource && pMatrixSource->m_bMatrixChanged)
        {
            pElement->m_matLocal *= pMatrixSource->m_matResolved;
            pElement->m_bMatrixChanged = 1;
        }

        CEFElement* pDisplacementSource = pGroup->m_pDisplacementSource;
        if (pDisplacementSource && pDisplacementSource->m_bMatrixChanged)
            TransformPoint3Affine(&pElement->m_vDisplacement, &pDisplacementSource->m_matResolved);

        if (CEFElement* pAnchor = pGroup->m_pPositionAnchor)
        {
            pElement->m_vPosition -= pAnchor->m_vSavedPosition;
            pElement->m_vPosition += pAnchor->m_vPosition;
        }

        if (pStored->m_bResolveMatrix)
        {
            D3DXMatrixInverse(&pElement->m_matResolved, NULL, &pElement->m_matResolved);
            pElement->m_matResolved *= pElement->m_matLocal;
        }
    }

    for (CEFUpdater* pChild = m_children.GetHead(); pChild; pChild = m_children.GetNext(pChild))
        pChild->UpdateElementTransforms();
}

// 0xC865A0
void CEFUpdater::TranslateElements(const D3DXVECTOR3* pDelta)
{
    for (CEFElement* pElement = m_transformElements.GetHead(); pElement; pElement = m_transformElements.GetNext(pElement))
    {
        pElement->m_vPosition += *pDelta;
        pElement->m_vSavedPosition += *pDelta;
    }
    for (CEFUpdater* pChild = m_children.GetHead(); pChild; pChild = m_children.GetNext(pChild))
        pChild->TranslateElements(pDelta);
}

// 0xC86CD0
void CEFUpdater::SpawnElements(CEFGroup* pGroup, int nCount)
{
    for (; nCount > 0; --nCount)
    {
        CEFElement* pElement = CEFElement::Allocate();
        pElement->m_pGroup = pGroup;
        pElement->m_referenceCount = 0;
        pElement->m_retirementRequested = 0;
        pElement->m_retirementDispatched = 0;
        pElement->m_pStoredEffect = m_pEffect->m_pSource;
        pElement->Init();

        // Every child node emits from the new element through a group of its own.
        for (CEFUpdater* pChild = m_children.GetHead(); pChild; pChild = m_children.GetNext(pChild))
        {
            CEFGroup* pChildGroup = CEFGroup::Allocate();
            pChildGroup->m_referenceCount = 0;
            pChildGroup->m_retirementRequested = 0;
            pChildGroup->m_retirementDispatched = 0;
            pChildGroup->m_pUpdater = pChild;
            pChildGroup->m_pSourceElement = pElement;
            pChildGroup->ResetCursors();
            ++pElement->m_referenceCount;
            pChild->m_groups.Append(pChildGroup);
            pElement->m_groups.Append(pChildGroup);
        }
    }
}

// The life of an element (rewrite helper): the frame count of the stored object its group emits into.
static int GetElementLife(const CEFElement* pElement)
{
    return pElement->m_pGroup->m_pUpdater->m_pStoredObject->m_globalData.m_nFrameCount;
}

// 0xC84D80
void CEFUpdater::AgeElementsNeverExtinct()
{
    for (CEFElement* pElement = m_elements.GetHead(); pElement; pElement = m_elements.GetNext(pElement))
    {
        // -1 is the inactive frame sentinel; frame 1 is a normal animation frame.
        if (pElement->m_nFrame != -1)
            pElement->m_nFrame += m_pEffect->m_nFrameStep;
        if (!GetElementLife(pElement))
            pElement->QueueRetirement();
    }
}

// 0xC84DD0
void CEFUpdater::AgeElementsLoop()
{
    for (CEFElement* pElement = m_elements.GetHead(); pElement; pElement = m_elements.GetNext(pElement))
    {
        pElement->m_nFrame += m_pEffect->m_nFrameStep;
        int nLife = GetElementLife(pElement);
        if (nLife <= 0)
        {
            pElement->QueueRetirement();
            continue;
        }
        if (pElement->m_nFrame >= nLife)
            pElement->m_nFrame %= nLife;
    }
}

// 0xC84E20
void CEFUpdater::AgeElementsExtinct()
{
    for (CEFElement* pElement = m_elements.GetHead(); pElement; pElement = m_elements.GetNext(pElement))
    {
        pElement->m_nFrame += m_pEffect->m_nFrameStep;
        int nLife = GetElementLife(pElement);
        if (pElement->m_nFrame >= nLife)
        {
            pElement->m_nFrame = nLife - 1;
            pElement->QueueRetirement();
        }
    }
}

// 0xC84E70
void CEFUpdater::StaticEmit(const SEFStaticEmit* pEmit)
{
    for (CEFGroup* pGroup = m_groups.GetHead(); pGroup; pGroup = m_groups.GetNext(pGroup))
    {
        int nFrame = pGroup->m_pSourceElement->m_nFrame - pEmit->nStartFrame;
        if (nFrame >= pEmit->nDuration)
        {
            pGroup->SetEmissionFinished(1);
            continue;
        }
        pGroup->SetEmissionFinished(0);

        if (pEmit->nInterval <= 0 || nFrame < 0)
            continue;

        // The low detail levels (console "effect lod") stretch the interval and halve the count.
        int nInterval = pEmit->nInterval;
        if (g_nForcedLodLevel > 1)
        {
            int nStretched = g_nForcedLodLevel * nInterval;
            if (nStretched < pEmit->nDuration)
                nInterval = nStretched;
        }
        if (nFrame % nInterval)
            continue;

        int nMaxCount = pEmit->nMaxCount;
        if (g_nForcedLodDistance > 0 && (float)g_nForcedLodDistance < pEmit->fCountPerEmit && pEmit->nMaxCount > 0)
        {
            nMaxCount = (int)(nMaxCount * 0.5);
            if (nMaxCount < 1)
                nMaxCount = 1;
        }

        float fEmitted = pEmit->fCountPerEmit + pGroup->m_fEmitted;
        int nBefore = (int)pGroup->m_fEmitted;
        float fMax = (float)nMaxCount;
        pGroup->m_fEmitted = (fMax >= fEmitted) ? fEmitted : fMax;
        int nNew = (int)pGroup->m_fEmitted - nBefore;
        if (nNew)
            SpawnElements(pGroup, nNew);
    }
}

// 0xC84F90
void CEFUpdater::RunUserProgram()
{
    LVector<LList<IEECommand*>::Type>::Type& frames = m_pStoredObject->m_userProgram.m_frameCommands;
    int nFrames = (int)frames.size();
    for (CEFElement* pElement = m_elements.GetHead(); pElement; pElement = m_elements.GetNext(pElement))
    {
        int nFrame = pElement->m_nFrame;
        if (nFrame >= 0 && nFrame < nFrames)
            pElement->ApplyKeyCommands(frames[nFrame]);
    }
}

// 0xCAA820
int CEFUpdater::GetSubtreeElementCount()
{
    int nCount = m_elements.GetCount();
    for (CEFUpdater* pChild = m_children.GetHead(); pChild; pChild = m_children.GetNext(pChild))
        nCount += pChild->GetSubtreeElementCount();
    return nCount;
}
