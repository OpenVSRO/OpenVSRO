#include "CCameraScenario.h"
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "CCameraWorking.h"
#include "SGFXCamera.h"
#include <stdio.h>                              // swprintf_s
#include <string.h>                             // memset / wcslen

#include "Client/Util/STrackedSizePool.h"                   // g_TrackedSizePool, TrackedSizePool_Allocate

namespace
{
    const float kRegionSize       = 1920.0f;   // the side of a region in world units
    const float kKeyTimeScale     = 100.0f;    // AddEntry: key times are compared in hundredths
    const float kBetweenFrameScale = 0.5f;
    const float kCurrentFrameScale = 1.5f;
    const UINT  kDefaultSubdivisions = 10;
    const int   kScriptLineChars = 0x400;

    // m_matCurrent from the key just made current (the scale of RebuildFrames' end).
    void UpdateCurrentFrameMatrix(CCameraScenario* pScenario)
    {
        D3DXMATRIX matScale;
        D3DXMatrixScaling(&matScale, kCurrentFrameScale, kCurrentFrameScale, kCurrentFrameScale);
        D3DXMatrixMultiply(&pScenario->m_matCurrent, &matScale, &pScenario->m_pCurrentEntry->matFrame);
    }
}

// 0x4E6E30
CCameraScenario::CCameraScenario()
    : m_nSubdivisions(kDefaultSubdivisions)
    , m_pCurrentEntry(NULL)
    , m_pLastEntry(NULL)
{
    m_pPath = new CCameraWorking;
    m_pPreviewPath = new CCameraWorking;
}

// 0x4E7CB0
CCameraScenario::~CCameraScenario()
{
    Clear();
    delete m_pPath;
    delete m_pPreviewPath;
    // The two lists destruct implicitly.
}

// 0x4DF0B0
int CCameraScenario::SetSubdivisions(int nSubdivisions)
{
    m_nSubdivisions = nSubdivisions ? nSubdivisions : kDefaultSubdivisions;
    return nSubdivisions;
}

// 0x4E7000
void CCameraScenario::Clear()
{
    m_pPath->Reset();
    m_pPreviewPath->Reset();
    ClearEntries();
    ClearFrames();
}

// 0x4E6F90
void CCameraScenario::ClearEntries()
{
    for ( LList<SCameraScenarioEntry*>::Type::iterator it = m_lstEntries.begin(); it != m_lstEntries.end(); ++it )
        g_TrackedSizePool.Free(*it);
    m_lstEntries.clear();
}

// 0x4E6F20
void CCameraScenario::ClearFrames()
{
    for ( LList<SCameraScenarioFrame*>::Type::iterator it = m_lstFrames.begin(); it != m_lstFrames.end(); ++it )
        g_TrackedSizePool.Free(*it);
    m_lstFrames.clear();
}

// 0x4E6940
BOOL CCameraScenario::Rebuild()
{
    if ( m_lstEntries.empty() )
        return FALSE;
    m_pPath->Reset();
    for ( LList<SCameraScenarioEntry*>::Type::iterator it = m_lstEntries.begin(); it != m_lstEntries.end(); ++it )
    {
        SCameraScenarioEntry* pEntry = *it;
        m_pPath->AddKeyInRegion(pEntry->fTime, pEntry->wRegionId, pEntry->vPosition, pEntry->afTrack);
    }
    return TRUE;
}

// 0x4E7D60
BOOL CCameraScenario::AddEntry(float fExtra, float fTime, const WORD* pwRegionId, const D3DXVECTOR3* pvPosition,
                               const float* pfTrack)
{
    if ( !m_lstEntries.empty()
         && (int)(__int64)(m_pLastEntry->fTime * kKeyTimeScale) == (int)(__int64)(kKeyTimeScale * fTime) )
        return FALSE;

    SCameraScenarioEntry* pEntry =
        static_cast<SCameraScenarioEntry*>(TrackedSizePool_Allocate(sizeof(SCameraScenarioEntry)));
    pEntry->fExtra = fExtra;
    pEntry->fTime = fTime;
    pEntry->wRegionId = *pwRegionId;
    pEntry->vPosition = *pvPosition;
    for ( int i = 0; i < 4; ++i )
        pEntry->afTrack[i] = pfTrack[i];
    m_lstEntries.push_back(pEntry);
    m_pCurrentEntry = pEntry;
    m_pLastEntry = pEntry;
    RebuildFrames();
    return TRUE;
}

// 0x4E75F0
BOOL CCameraScenario::RemoveCurrentEntry()
{
    if ( !m_pCurrentEntry )
        return FALSE;
    LList<SCameraScenarioEntry*>::Type::iterator it = m_lstEntries.begin();
    while ( it != m_lstEntries.end() && *it != m_pCurrentEntry )
        ++it;
    // The current key is always in the list (the original does not check).
    g_TrackedSizePool.Free(*it);
    if ( it == m_lstEntries.begin() )
    {
        LList<SCameraScenarioEntry*>::Type::iterator itNext = it;
        ++itNext;
        m_pCurrentEntry = itNext == m_lstEntries.end() ? NULL : *itNext;
    }
    else
    {
        LList<SCameraScenarioEntry*>::Type::iterator itPrev = it;
        --itPrev;
        m_pCurrentEntry = *itPrev;
    }
    m_lstEntries.erase(it);
    RebuildFrames();
    return TRUE;
}

// 0x4E5E00
BOOL CCameraScenario::Evaluate(float fSeconds, WORD* pwRegionId, D3DXVECTOR3* pvLookAt, float* pfTrack)
{
    if ( m_pPath->posTrack.keys.empty() )
        return FALSE;
    m_pPath->Advance(fSeconds);
    *pwRegionId = m_pPath->regionId;
    pvLookAt->x = m_pPath->pos[0];
    pvLookAt->y = m_pPath->pos[1];
    pvLookAt->z = m_pPath->pos[2];
    for ( int i = 0; i < 4; ++i )
        pfTrack[i] = m_pPath->trackValue[i];
    if ( m_lstEntries.empty() )
        return FALSE;
    RelocateRegionPosition(reinterpret_cast<const D3DXVECTOR3*>(m_pPath->pos), &m_lstEntries.front()->wRegionId,
                           pvLookAt, kRegionSize);
    for ( int i = 0; i < 4; ++i )
        pfTrack[i] = m_pPath->trackValue[i];
    return TRUE;
}

// 0x4E7030
D3DXMATRIX* CCameraScenario::BuildFrame(float /*fTime*/, const WORD* /*pwRegionId*/, const D3DXVECTOR3* pvLookAt,
                                        const float* pfTrack, int nKind)
{
    SCameraScenarioFrame* pFrame =
        static_cast<SCameraScenarioFrame*>(TrackedSizePool_Allocate(sizeof(SCameraScenarioFrame)));
    pFrame->vLookAt = *pvLookAt;

    // The eye of a camera with these angles and distance.
    SGFXCamera camera;
    camera.vLookAt = *pvLookAt;
    camera.fPitch = pfTrack[0];
    camera.fYaw = pfTrack[1];
    camera.fRoll = pfTrack[2];
    camera.fDistance = pfTrack[3];
    camera.UpdateMatrices(TRUE);

    D3DXMATRIX matPitch, matYaw, matRoll, matPitchYaw, matRotation;
    D3DXMatrixRotationX(&matPitch, pfTrack[0]);
    D3DXMatrixRotationY(&matYaw, pfTrack[1]);
    D3DXMatrixRotationZ(&matRoll, pfTrack[2]);
    D3DXMatrixMultiply(&matPitchYaw, &matPitch, &matYaw);
    D3DXMatrixMultiply(&matRotation, &matPitchYaw, &matRoll);
    pFrame->matRotation = matRotation;

    // The eye goes in the translation row of the matrix (+0x48).
    pFrame->vToEye = camera.vEye - *pvLookAt;
    D3DXVec3Normalize(&pFrame->vToEye, &pFrame->vToEye);   // Vector3::Normalize 0x410CD0
    pFrame->vToEye *= pfTrack[3];
    pFrame->matRotation._41 = pvLookAt->x + pFrame->vToEye.x;
    pFrame->matRotation._42 = pvLookAt->y + pFrame->vToEye.y;
    pFrame->matRotation._43 = pvLookAt->z + pFrame->vToEye.z;

    if ( nKind == FRAME_BETWEEN )
    {
        D3DXMATRIX matScale;
        D3DXMatrixScaling(&matScale, kBetweenFrameScale, kBetweenFrameScale, kBetweenFrameScale);
        D3DXMatrixMultiply(&pFrame->matRotation, &matScale, &pFrame->matRotation);
    }
    m_lstFrames.push_back(pFrame);
    return &pFrame->matRotation;
}

// 0x4E72A0
void CCameraScenario::RebuildFrames()
{
    ClearFrames();
    m_pPreviewPath->Reset();
    if ( m_lstEntries.empty() )
        return;

    SCameraScenarioEntry* pFirst = m_lstEntries.front();
    const WORD wRegionId = pFirst->wRegionId;
    const float fFirstTime = pFirst->fTime;
    for ( LList<SCameraScenarioEntry*>::Type::iterator it = m_lstEntries.begin(); it != m_lstEntries.end(); ++it )
    {
        SCameraScenarioEntry* pEntry = *it;
        m_pPreviewPath->AddKeyInRegion(pEntry->fTime, pEntry->wRegionId, pEntry->vPosition, pEntry->afTrack);
    }

    D3DXVECTOR3 vLookAt;
    m_pPreviewPath->Advance(fFirstTime);
    RelocateRegionPosition(reinterpret_cast<const D3DXVECTOR3*>(m_pPreviewPath->pos), &wRegionId, &vLookAt,
                           kRegionSize);
    pFirst->matFrame = *BuildFrame(fFirstTime, &wRegionId, &vLookAt, m_pPreviewPath->trackValue, FRAME_KEY);

    LList<SCameraScenarioEntry*>::Type::iterator it = m_lstEntries.begin();
    for ( ;; )
    {
        LList<SCameraScenarioEntry*>::Type::iterator itNext = it;
        ++itNext;
        if ( itNext == m_lstEntries.end() )
            break;
        SCameraScenarioEntry* pEntry = *it;
        SCameraScenarioEntry* pNext = *itNext;
        float fStep = pNext->fTime - pEntry->fTime;
        if ( fStep < 0.0f )
            break;
        fStep /= (float)m_nSubdivisions;
        for ( UINT i = 1; i < m_nSubdivisions; ++i )
        {
            m_pPreviewPath->Advance(fStep);
            RelocateRegionPosition(reinterpret_cast<const D3DXVECTOR3*>(m_pPreviewPath->pos), &wRegionId,
                                   &vLookAt, kRegionSize);
            BuildFrame((float)i * fStep + pEntry->fTime, &wRegionId, &vLookAt, m_pPreviewPath->trackValue,
                       FRAME_BETWEEN);
        }
        m_pPreviewPath->Advance(fStep);
        pNext->matFrame = *BuildFrame(pNext->fTime, &pNext->wRegionId, &pNext->vPosition, pNext->afTrack, FRAME_KEY);
        it = itNext;
    }

    D3DXMATRIX matScale;
    D3DXMatrixScaling(&matScale, kCurrentFrameScale, kCurrentFrameScale, kCurrentFrameScale);
    D3DXMatrixMultiply(&m_matCurrent, &matScale, &m_pCurrentEntry->matFrame);
}

// 0x4DFF90
void RelocateRegionPosition(const D3DXVECTOR3* pvPosition, const WORD* pwRegionId, D3DXVECTOR3* pvOut,
                            float fRegionSize)
{
    float x = pvPosition->x;
    float z = pvPosition->z;
    BYTE bySectorX = 0;
    BYTE bySectorZ = 0;
    for ( ; x > fRegionSize; x -= fRegionSize )
        ++bySectorX;
    for ( ; z > fRegionSize; z -= fRegionSize )
        ++bySectorZ;
    for ( ; x < 0.0f; x += fRegionSize )
        --bySectorX;
    for ( ; z < 0.0f; z += fRegionSize )
        --bySectorZ;
    // the sectors relative to the reference region (plain int differences of the sector bytes)
    const int nDeltaX = (int)bySectorX - (int)LOBYTE(*pwRegionId);
    const int nDeltaZ = (int)bySectorZ - (int)HIBYTE(*pwRegionId);
    pvOut->x = x + (float)nDeltaX * fRegionSize;
    pvOut->y = pvPosition->y;
    pvOut->z = z + (float)nDeltaZ * fRegionSize;
}

// 0x4E4CC0
float CCameraScenario::GetLastEntryTime()
{
    if (m_lstEntries.empty())
        return 0.0f;
    return m_lstEntries.back()->fTime;
}

// 0x4E4CF0
void CCameraScenario::SelectNextEntry()
{
    for (LList<SCameraScenarioEntry*>::Type::iterator it = m_lstEntries.begin(); it != m_lstEntries.end(); ++it)
    {
        if (*it != m_pCurrentEntry)
            continue;
        ++it;
        if (it != m_lstEntries.end())
        {
            m_pCurrentEntry = *it;
            D3DXMATRIX matScale;
            D3DXMatrixScaling(&matScale, kCurrentFrameScale, kCurrentFrameScale, kCurrentFrameScale);   // 0xAA4238
            D3DXMatrixMultiply(&m_matCurrent, &matScale, &m_pCurrentEntry->matFrame);                     // 0xAA37F1
        }
        return;
    }
}

// 0x4E4DD0
void CCameraScenario::SelectPrevEntry()
{
    for (LList<SCameraScenarioEntry*>::Type::iterator it = m_lstEntries.begin(); it != m_lstEntries.end(); ++it)
    {
        if (*it != m_pCurrentEntry)
            continue;
        if (it != m_lstEntries.begin())
        {
            --it;
            m_pCurrentEntry = *it;
            D3DXMATRIX matScale;
            D3DXMatrixScaling(&matScale, kCurrentFrameScale, kCurrentFrameScale, kCurrentFrameScale);   // 0xAA4238
            D3DXMatrixMultiply(&m_matCurrent, &matScale, &m_pCurrentEntry->matFrame);                     // 0xAA37F1
        }
        return;
    }
}

// 0x4E4EB0
BOOL CCameraScenario::SaveScript(const LWString* pstrPath)
{
    HANDLE hFile = CreateFileW(pstrPath->c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return FALSE;   // (the original returns INVALID_HANDLE_VALUE; the caller ignores it)

    DWORD dwWritten = 0;
    const WCHAR wByteOrderMark = 0xFEFF;
    WriteFile(hFile, &wByteOrderMark, sizeof(wByteOrderMark), &dwWritten, NULL);
    wchar_t szLine[1024];
    for (LList<SCameraScenarioEntry*>::Type::iterator it = m_lstEntries.begin(); it != m_lstEntries.end(); ++it)
    {
        const SCameraScenarioEntry* pEntry = *it;
        memset(szLine, 0, sizeof(szLine));
        swprintf_s(szLine, 1024, L"%0.1f S_CameraInsert %0.1f %d %d %0.2f %0.2f %0.2f %0.3f %0.3f %0.3f %d\r\n",
                   pEntry->fExtra, pEntry->fTime, LOBYTE(pEntry->wRegionId), HIBYTE(pEntry->wRegionId),
                   pEntry->vPosition.x, pEntry->vPosition.y, pEntry->vPosition.z,
                   pEntry->afTrack[0], pEntry->afTrack[1], pEntry->afTrack[2], (int)pEntry->afTrack[3]);
        WriteFile(hFile, szLine, (DWORD)(2 * wcslen(szLine)), &dwWritten, NULL);
    }
    return CloseHandle(hFile);
}
