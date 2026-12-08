#include "CCompChar.h"
#include "Client/Resource/CResObject.h"
#include "Client/Object/VisualChange/SAttachmentInfo.h"

namespace
{
    // The resource kind CCompChar tests: the low word of the packed resource type.
    WORD ResourceKind(const CResObject* pResource)
    {
        return (WORD)pResource->m_generalInfo.packedType;
    }

    // Disable the meshes of pBody whose attachment slots an entry of pCover names.
    void HideCoveredBodyMeshes(CRTGeometry* pBody, const SAttachmentInfo* pBodyInfo, const SAttachmentInfo* pCover)
    {
        const LVector<SAttachmentEntry>::Type& vecCover = pCover->vecEntries;
        const LVector<SAttachmentEntry>::Type& vecBody  = pBodyInfo->vecEntries;
        for (LVector<SAttachmentEntry>::Type::const_iterator c = vecCover.begin(); c != vecCover.end(); ++c)
        {
            for (LVector<SAttachmentEntry>::Type::const_iterator b = vecBody.begin(); b != vecBody.end(); ++b)
            {
                if (c->nSlot == b->nSlot)
                    pBody->SetMeshState(b->nPrimitiveKey, 0);
            }
        }
    }
}

// 0xC1F080
CCompChar::CCompChar()
{
}

// 0xC1F170
CCompChar::~CCompChar()
{
    CCompoundObj::Clear();
}

// slot 15 (0xC1F1D0)
int CCompChar::DispatchResourceOperation(void* resource, int lod, int flags)
{
    return AddResource(static_cast<CResObject*>(resource), lod, flags);
}

// slot 59 (0xC1F560)
int CCompChar::FindResourceKeyByKind(int nAttachKind)
{
    for (LMap<DWORD, CResObject*>::Type::iterator it = m_resources.begin(); it != m_resources.end(); ++it)
    {
        if (it->second->GetAttachmentInfo()->nAttachKind == nAttachKind)
            return (int)it->first;
    }
    return -1;
}

// slot 60 (0xC1F600)
int CCompChar::RemoveResourceByKind(int nAttachKind)
{
    for (LMap<DWORD, CRTGeometry*>::Type::iterator it = m_geometry.begin(); it != m_geometry.end(); ++it)
    {
        if (it->second->m_resource->GetAttachmentInfo()->nAttachKind == nAttachKind)
            return RemoveResourceByKey(it->first);
    }
    return 0;
}

// slot 61 (0xC1FA00). The afterimage channel of a first / second attachment kind is cleared first.
int CCompChar::RemoveResourceByKey(DWORD dwKey)
{
    CRTGeometry* pGeometry = FindRuntimeGeometry(dwKey);
    if (!pGeometry)
        return 0;

    CResObject* pResource = pGeometry->m_resource;
    const SAttachmentInfo* pInfo = pResource->GetAttachmentInfo();
    if (pInfo->nAttachKind == ATTACHKIND_FIRST)
        ClearFirstAfterimagePosition();
    else if (pInfo->nAttachKind == ATTACHKIND_SECOND)
        ClearSecondAfterimagePosition();

    BOOL bCoveredBody = ResourceKind(pResource) == RESKIND_ATTACHABLE && pInfo->dwFlags == 1;
    RemoveResource(dwKey);
    if (bCoveredBody)
        UpdateMeshVisibility();
    return 1;
}

// slot 64 (0xC1FA80)
void CCompChar::RefreshResourceAnimations()
{
    CCompoundObj::RefreshResourceAnimations();
    UpdateMeshVisibility();
}

// slot 67 (0xC1FA90)
int CCompChar::AddResource(CResObject* resource, int lod, int flags)
{
    WORD wKind = ResourceKind(resource);
    if (wKind && wKind != RESKIND_ATTACHABLE)
        return -1;

    int nKey = CCompoundObj::AddResource(resource, lod, flags);
    if (nKey < 0)
        return nKey;

    if (ResourceKind(resource) == RESKIND_ATTACHABLE)
        HideOverlappingMeshes(resource);
    if ((m_flags & 1) && m_pSkeleton
        && resource->GetAttachmentInfo()->nAttachKind == ATTACHKIND_FIRST)
    {
        LString strSocket("ai_end");
        m_pSkeleton->InvalidateSocketChain(strSocket, nKey);
    }
    return nKey;
}

// 0xC1F790
void CCompChar::HideOverlappingMeshes(CResObject* pResource)
{
    const SAttachmentInfo* pInfo = pResource->GetAttachmentInfo();
    if (pInfo->dwFlags != 1)
        return;
    CRTGeometry* pBody = FindRuntimeGeometry(RESKEY_BODY);
    HideCoveredBodyMeshes(pBody, pBody->m_resource->GetAttachmentInfo(), pInfo);
}

// 0xC1F890
void CCompChar::UpdateMeshVisibility()
{
    CRTGeometry* pBody = FindRuntimeGeometry(RESKEY_BODY);
    pBody->ApplyMeshState(1);
    const SAttachmentInfo* pBodyInfo = pBody->m_resource->GetAttachmentInfo();
    for (LMap<DWORD, CRTGeometry*>::Type::iterator it = m_geometry.begin(); it != m_geometry.end(); ++it)
    {
        if (it->first == RESKEY_BODY)
            continue;
        const SAttachmentInfo* pInfo = it->second->m_resource->GetAttachmentInfo();
        if (pInfo->dwFlags == 1)
            HideCoveredBodyMeshes(pBody, pBodyInfo, pInfo);
    }
}
