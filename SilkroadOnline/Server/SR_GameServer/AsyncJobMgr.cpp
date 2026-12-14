#include "ServerFramework/ServerDataExtern.h"
#include "SR_GameServer/AsyncJobMgr.h"

#include <stdlib.h>

#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GObjChar.h"

// Named "AJStateChanger" (the SetName clone 0x406B80 of the initializer sub_406850).
CChunkAllocatorST<AJStateChanger> g_AJStateChangerPool(NULL, 0, 500, "AJStateChanger");

// ---------------------------------------------------------------------------------------------
// CAsyncJobMgr

CAsyncJobMgr::CAsyncJobMgr()
{
    m_dwLastTick = GetTickCount();
}

CAsyncJobMgr::~CAsyncJobMgr()
{
    Clear();
}

void CAsyncJobMgr::Clear()
{
    for (std::list<AsyncJob*>::iterator it = m_listJob.begin(); it != m_listJob.end(); ++it)
        (*it)->ReturnToPool();
    m_listJob.clear();
    m_dwLastTick = 0;
}

void CAsyncJobMgr::Update()
{
    if (m_listJob.empty())
        return;
    DWORD dwNow = GetTickCount();
    DWORD dwElapsed = dwNow - m_dwLastTick;
    m_dwLastTick = dwNow;
    float fElapsed = (float)((double)dwElapsed / 1000.0);
    std::list<AsyncJob*>::iterator it = m_listJob.begin();
    while (it != m_listJob.end())
    {
        AsyncJob* pJob = *it;
        if (pJob->Update(fElapsed))
        {
            ++it;
        }
        else
        {
            pJob->ReturnToPool();
            it = m_listJob.erase(it);
        }
    }
}

void CAsyncJobMgr::AddJob(AsyncJob* pJob)
{
    if (m_listJob.empty())
        m_dwLastTick = GetTickCount();
    m_listJob.push_back(pJob);
}

bool CAsyncJobMgr::RemoveJob(BYTE byType, int nValue, int nParam)
{
    for (std::list<AsyncJob*>::iterator it = m_listJob.begin(); it != m_listJob.end(); ++it)
    {
        AsyncJob* pJob = *it;
        if (!pJob->m_dwLocked && pJob->GetType() == byType && pJob->IsMatch(nValue, nParam) == 1)
        {
            pJob->ReturnToPool();
            m_listJob.erase(it);
            return true;
        }
    }
    return false;
}

AsyncJob* CAsyncJobMgr::FindJob(BYTE byType)
{
    for (std::list<AsyncJob*>::iterator it = m_listJob.begin(); it != m_listJob.end(); ++it)
    {
        if ((*it)->GetType() == byType)
            return *it;
    }
    return NULL;
}

AJStateChanger* AJStateChanger::New(CGObjChar* pOwner)
{
    AJStateChanger* pJob = g_AJStateChangerPool.Alloc();
    pJob->Init(pOwner);
    return pJob;
}

void AJStateChanger::Init(CGObjChar* pOwner)
{
    m_pOwner = pOwner;
    m_fTimer = 0.0f;
    m_byType = 0xFF;
    m_nTarget = 0;
    m_pTarget = NULL;
}

void AJStateChanger::Clear()
{
    if (m_nTarget == AJ_TARGET_POINT && m_pTarget)
    {
        free(m_pTarget);
        m_pTarget = NULL;
    }
}

void AJStateChanger::ReturnToPool()
{
    Clear();
    g_AJStateChangerPool.Free(this);
}

BOOL AJStateChanger::IsMatch(int nType, int nValue)
{
    return m_byType == nType && (!nValue || m_byValue == nValue);
}

int AJStateChanger::Update(float fElapsed)
{
    m_fTimer -= fElapsed;
    if (m_fTimer > 0.0f)
        return 1;
    // The owner's game world and region (kept for AJ_STATE_TELEPORT).
    GOBJ_POSITION ownerPosition;
    m_pOwner->GetPosition(&ownerPosition);
    DWORD dwWorldRegion = 0;
    memcpy(&dwWorldRegion, &ownerPosition, sizeof(dwWorldRegion));
    switch (m_byType)
    {
    case AJ_STATE_SLOT124:
        GObj_Cast(m_pOwner)->SetLifeState(m_byValue, 0xFF, 0.0f);
        return 0;
    case AJ_STATE_SLOT343:
        m_pOwner->SetMotionState(m_byValue, 0xFF, 0.0f);
        return 0;
    case AJ_STATE_PC_BYTE6:
        if (GObj_Cast(m_pOwner)->IsPC() != 1)
            BSAssertFail();
        m_pOwner->m_pLifeState[6] = m_byValue;
        return 0;
    case AJ_STATE_PC_BYTE7:
        if (GObj_Cast(m_pOwner)->IsPC() != 1)
            BSAssertFail();
        m_pOwner->m_pLifeState[7] = m_byValue;
        return 0;
    case AJ_STATE_SLOT198:
        if (GObj_Cast(m_pOwner)->GetBodyMode() == 4)
            return 0;
        GObj_Cast(m_pOwner)->SetBodyMode(m_byValue, 0xFF, 0.0f, 0);
        return 0;
    case AJ_STATE_SLOT342:
        m_pOwner->SetAsyncQueryPending(m_byValue);
        return 0;
    case AJ_STATE_PC_CLEAR_FLAGS:
        if (GObj_Cast(m_pOwner)->IsPC() == 1)
        {
            // The byte is cleared and stored as a DWORD (the three bytes after it become 0).
            BYTE* pState = m_pOwner->m_pLifeState;
            *(DWORD*)(pState + 8) = (DWORD)pState[8] & ~(DWORD)m_byValue;
            return 0;
        }
        break;
    case AJ_STATE_PC_JOB:
        if (m_pOwner && GObj_Cast(m_pOwner)->IsPC() == 1)
        {
            m_pOwner->SetJobState(m_byValue);
            return 0;
        }
        break;
    case AJ_STATE_TELEPORT:
    {
        if (!GObj_Cast(m_pOwner)->IsPC())
            break;
        CGObjChar* pOwner = m_pOwner;
        if (pOwner->m_pLifeState[4] == 1)
        {
            // A dead player waits.
            m_fTimer = 1.0f;
            return 1;
        }
        WORD wRegion = 0;
        WORD wWorld = 0;
        Vector3 vPos;
        switch (m_nTarget)
        {
        case AJ_TARGET_TOWN:
            pOwner->ReturnToTown(0);
            pOwner->SetTeleportState(0, 0, 0xFF, 0.0f, 0);
            return 0;
        case AJ_TARGET_RECORD_48:
            if (!m_pTarget)
                return 0;
            ((const AJ_POINT_RECORD*)m_pTarget)->Get48(&vPos, &wRegion, &wWorld);
            dwWorldRegion = MAKELONG(wWorld, 1);
            break;
        case AJ_TARGET_RETURN_A:
            if (!pOwner->GetReturnPointA(&wRegion, &vPos, &wWorld))
                return 0;
            dwWorldRegion = MAKELONG(wWorld, 1);
            break;
        case AJ_TARGET_RETURN_B:
            if (!pOwner->GetReturnPointB(&wRegion, &vPos, &wWorld))
                return 0;
            dwWorldRegion = MAKELONG(wWorld, 1);
            break;
        case AJ_TARGET_HOME:
        {
            wRegion = pOwner->m_WorldContext.m_wRegionID;
            const Vector3* pHome = &pOwner->m_WorldContext.m_vPos;
            vPos.x = pHome->x;
            vPos.y = pHome->y;
            vPos.z = pHome->z;
            break;
        }
        case AJ_TARGET_POINT:
        {
            const AJ_TELEPORT_POINT* pPoint = (const AJ_TELEPORT_POINT*)m_pTarget;
            wRegion = pPoint->wRegionID;
            vPos.x = pPoint->vPos.x;
            vPos.y = pPoint->vPos.y;
            vPos.z = pPoint->vPos.z;
            dwWorldRegion = pPoint->dwWorldRegion;
            break;
        }
        case AJ_TARGET_SLOT183:
            break;
        case AJ_TARGET_RECORD_2C:
            if (!m_pTarget)
                return 0;
            ((const AJ_POINT_RECORD*)m_pTarget)->Get2C(&vPos, &wRegion, &wWorld);
            dwWorldRegion = MAKELONG(wWorld, 1);
            break;
        default:
            BSAssertFail();
            break;
        }
        if (m_nTarget == AJ_TARGET_SLOT183)
            GObj_Cast(pOwner)->LeaveWorldReq();
        else if (wRegion)
        {
            LogPrintf(0,"Teleport dispatch: object=%u kind=%d worldLayer=%u region=%u x=%f y=%f z=%f",pOwner->GetGameID(),m_nTarget,dwWorldRegion,wRegion,vPos.x,vPos.y,vPos.z);
            GObj_Cast(pOwner)->MoveTo(&dwWorldRegion, wRegion, vPos.x, vPos.y, vPos.z, 2);
        }
        pOwner->SetTeleportState(0, 0, 0xFF, 0.0f, 0);
        return 0;
    }
    case AJ_STATE_PC_BYTE11:
        if (!m_pOwner || GObj_Cast(m_pOwner)->IsPC() != 1)
            return 0;
        m_pOwner->SetStateByte11(m_byValue);
        return 0;
    case AJ_STATE_PC_BYTE13:
    {
        CGObjChar* pOwner = m_pOwner;
        pOwner->ApplyJobEquipMove();
        if (m_byValue)
            BSAssertFail();
        pOwner->SetStateByte13(m_byValue);
        return 0;
    }
    default:
        break;
    }
    // Kinds 7, 8, 9, 13 and the failed checks above.
    BSAssertFail();
    return 0;
}
