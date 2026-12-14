#include "CEFGroup.h"

#include "CEFElement.h"
#include "CEFStoredObject.h"
#include "CEFUpdater.h"

// The ancestor nDepth levels up from pStart: depth 1 is pStart itself, every further level is the
// source element of the current element's group; depth 0 selects nothing. A negative depth is
// taken as 1 (no climb) by the callers that pass it here.
// A chain shorter than the requested depth selects nothing (the original dereferences NULL).
static CEFElement* SelectAncestor(CEFElement* pStart, int nDepth)
{
    if (nDepth == 0)
        return NULL;
    CEFElement* pElement = pStart;
    for (int nLevel = nDepth - 1; nLevel > 0; --nLevel)
    {
        if (!pElement || !pElement->m_pGroup)
            return NULL;
        pElement = pElement->m_pGroup->m_pSourceElement;
    }
    return pElement;
}

// 0xC88320
CEFGroup::CEFGroup()
    : m_elements(&CEFElement::m_pPrevInGroup, &CEFElement::m_pNextInGroup)
{
}

// 0xC88390
CEFGroup::~CEFGroup()
{
}

// 0xC879B0
char CEFGroup::RequestRetirement()
{
    m_retirementRequested = 1;
    m_pUpdater->m_groups.Remove(this);
    m_pSourceElement->m_groups.Remove(this);

    if (m_referenceCount == 0)
    {
        m_retirementDispatched = 1;
        OnRetirementReady();    // back into the pool: the group is not touched afterwards
    }
    return 1;
}

// 0xC879F0
// The source element's count drops only above 0, and its retirement is dispatched once (the original
// has neither check).
void CEFGroup::OnRetirementReady()
{
    CEFElement* pSource = m_pSourceElement;
    if (pSource->m_referenceCount != 0 && pSource->m_referenceCount-- == 1
        && pSource->m_retirementRequested == 1 && !pSource->m_retirementDispatched)
    {
        pSource->m_retirementDispatched = 1;
        pSource->OnRetirementReady();
    }
    Recycle();
}

// 0xC88380
char CEFGroup::SetEmissionFinished(char bFinished)
{
    m_bEmissionFinished = bFinished;
    return bFinished;
}

// 0xC86DB0
void CEFGroup::ResetCursors()
{
    CEFStoredObject* pStored = m_pUpdater->m_pStoredObject;
    m_bEmissionFinished = 0;

    m_pPositionAnchor = SelectAncestor(m_pSourceElement, pStored->m_nPositionAnchorDepth);
    m_pPositionSource = SelectAncestor(m_pSourceElement, pStored->m_nPositionTransformDepth);

    m_bDetachRotation = 0;
    int nMatrixDepth = pStored->m_nMatrixTransformDepth;
    if (nMatrixDepth <= 0)
    {
        m_pMatrixSource = NULL;
        if (nMatrixDepth < 0)
            m_bDetachRotation = 1;
    }
    else
    {
        m_pMatrixSource = SelectAncestor(m_pSourceElement, nMatrixDepth);
    }

    m_pDisplacementSource = SelectAncestor(m_pSourceElement, pStored->m_nDisplacementTransformDepth);
    m_fEmitted = 0.0f;
}
