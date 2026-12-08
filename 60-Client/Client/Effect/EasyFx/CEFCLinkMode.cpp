#include "CEFCLinkMode.h"

#include "Client/Effect/Engine/IEESaveArchive.h"
#include "GFXFileManager/JArchiveFm.h"

// 0xE0F8EC
const SEERuntimeClass CEFCLinkMode::classCEFCLinkMode =
    { "CEFCLinkMode", sizeof(CEFCLinkMode), &CEFCLinkMode::CreateObject, &CEFController::classCEFController };

// Climb up to nLevels parents (stopping at the root) and return the node reached; nReached counts
// the levels taken (the root counts once more). Inline in ApplyLinks.
static CEFStoredObject* ClimbStoredObject(CEFStoredObject* pNode, int nLevels, int& nReached)
{
    if (nLevels > 0)
    {
        do
        {
            ++nReached;
            if (!pNode->m_pParent)
                break;
            pNode = pNode->m_pParent;
        }
        while (nReached < nLevels);
    }
    return pNode;
}

// 0xCBA590
CEFCLinkMode::CEFCLinkMode()
{
    m_nPositionAnchorLevels = 0;
    m_nPositionLevels = 0;
    m_nMatrixLevels = 0;
    m_nDisplacementLevels = 0;
}

// 0xCBB0D0
CEEObject* CEFCLinkMode::CreateObject()
{
    return new CEFCLinkMode;
}

// 0xCB9360
const SEERuntimeClass* CEFCLinkMode::GetRuntimeClass()
{
    return &classCEFCLinkMode;
}

// 0xCBA5E0
void CEFCLinkMode::Save(IEESaveArchive* pArchive)
{
    pArchive->Write(&m_nPositionAnchorLevels, 4);
    pArchive->Write(&m_nPositionLevels, 4);
    pArchive->Write(&m_nMatrixLevels, 4);
    pArchive->Write(&m_nDisplacementLevels, 4);
}

// 0xCBB0F0
void CEFCLinkMode::Load(CJArchiveFm* pArchive)
{
    pArchive->ReadValue(m_nPositionAnchorLevels);
    pArchive->ReadValue(m_nPositionLevels);
    pArchive->ReadValue(m_nMatrixLevels);
    pArchive->ReadValue(m_nDisplacementLevels);
}

// 0xCB9370
void CEFCLinkMode::ApplyLinks()
{
    int nAnchorDepth = 0;
    if (m_nPositionAnchorLevels)
        ClimbStoredObject(m_pOwner, m_nPositionAnchorLevels, nAnchorDepth)->m_bSavePosition = 1;

    int nPositionDepth = 0;
    if (m_nPositionLevels)
        ClimbStoredObject(m_pOwner, m_nPositionLevels, nPositionDepth)->m_bResolveMatrix = 1;

    int nMatrixDepth = 0;
    if (m_nMatrixLevels == -1)
        nMatrixDepth = -1;
    else if (m_nMatrixLevels)
        ClimbStoredObject(m_pOwner, m_nMatrixLevels, nMatrixDepth)->m_bResolveMatrix = 1;

    int nDisplacementDepth = 0;
    if (m_nDisplacementLevels)
        ClimbStoredObject(m_pOwner, m_nDisplacementLevels, nDisplacementDepth)->m_bResolveMatrix = 1;

    m_pOwner->m_nPositionAnchorDepth = nAnchorDepth;
    m_pOwner->m_nPositionTransformDepth = nPositionDepth;
    m_pOwner->m_nMatrixTransformDepth = nMatrixDepth;
    m_pOwner->m_nDisplacementTransformDepth = nDisplacementDepth;
}
