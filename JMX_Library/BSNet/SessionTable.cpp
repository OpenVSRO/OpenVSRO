#include "SessionTable.h"

#include "BSNet/NetEngine.h"
#include "BSNet/SockStream.h"

typedef CClassLink<CSession> CSessionLink;

// CNetEngine_SessionTable_ctor (0x47fe70).
// AgentServer 0x46b080
CSessionTable::CSessionTable()
    : m_SessionPool(NULL, 0, 500, "NetEngine::SessionPool")
{
    for (int i = 0; i < SEGMENT_COUNT; ++i)
        m_apSegment[i] = NULL;
}

// CNetEngine_SessionTable_dtor (0x47fef0).
CSessionTable::~CSessionTable()
{
    CloseAll();
    for (int i = 0; i < SEGMENT_COUNT; ++i)
        delete[] m_apSegment[i].load();
}

CSessionTable::SLOT* CSessionTable::GetSlot(DWORD dwID)
{
    if (dwID >= SEGMENT_SIZE * SEGMENT_COUNT)
        return NULL;
    std::atomic<SLOT*>& segment = m_apSegment[dwID / SEGMENT_SIZE];
    if (!segment)
    {
        SLOT* pSlots = new SLOT[SEGMENT_SIZE];
        for (int i = 0; i < SEGMENT_SIZE; ++i)
            pSlots[i] = NULL;
        segment = pSlots;
    }
    return segment + dwID % SEGMENT_SIZE;
}

// SessionTable_InitLocked (0x47fff0).
BOOL CSessionTable::Initialize(DWORD dwMaxSessions)
{
    CSingleLockBS lock(&m_cs, TRUE);
    m_IDPool.m_dwGrowBy = dwMaxSessions;
    m_IDPool.Grow();
    return TRUE;
}

// SessionTable_CloseAll (0x47ff90): without the table lock.
void CSessionTable::CloseAll()
{
    for (DWORD i = 0; i < SEGMENT_SIZE * SEGMENT_COUNT; ++i)
    {
        SLOT* pSlots = m_apSegment[i / SEGMENT_SIZE];
        if (!pSlots)
        {
            i += SEGMENT_SIZE - 1;
            continue;
        }
        CSession* pSession = pSlots[i % SEGMENT_SIZE].exchange(NULL);
        if (pSession)
        {
            pSession->CloseInternal(4);
            pSession->m_Link.Unlink();
        }
    }
}

// CNetEngine::FindSession (0x4800c0).
CSession* CSessionTable::FindSession(DWORD_PTR dwID)
{
    if (dwID >= SEGMENT_SIZE * SEGMENT_COUNT)
        return NULL;
    SLOT* pSlots = m_apSegment[dwID / SEGMENT_SIZE].load(std::memory_order_acquire);
    return pSlots ? pSlots[dwID % SEGMENT_SIZE].load(std::memory_order_acquire) : NULL;
}

// SessionTable_CreateNewSession (0x4945e0).
DWORD CSessionTable::CreateNewSession(CSockStream* pSock, DWORD dwTaskID)
{
    if (!pSock)
        return 0;

    CSingleLockBS lock(&m_cs, TRUE);
    CSession* pSession = m_SessionPool.Alloc();
    if (!pSession)
    {
        // "New Session allocation failed!"
        NetEngineLog(0x1000000,
                     "CreateNewSession() - New Session \xC7\xD2\xB4\xE7 \xBD\xC7\xC6\xD0!");
        return 0;
    }

    DWORD dwID = m_IDPool.Alloc();
    SLOT* pSlot = GetSlot(dwID);
    if (!dwID || !pSlot)
    {
        // "Session ID allocation failed!"
        NetEngineLog(0x1000000,
                     "CreateNewSession() - \xBC\xBC\xBC\xC7 \xBE\xC6\xC0\xCC\xB5\xF0 "
                     "\xC7\xD2\xB4\xE7 \xBD\xC7\xC6\xD0!");
        m_SessionPool.Free(pSession);
        return 0;
    }

    *pSlot = pSession;

    if (!pSession->Bind(pSock, dwID, dwTaskID))
    {
        *pSlot = NULL;
        m_IDPool.Free(dwID);
        m_SessionPool.Free(pSession);
        return 0;
    }
    return dwID;
}

// SessionTable_Close (0x494750).
int CSessionTable::Close(DWORD dwSessionID, DWORD dwReason)
{
    if (!dwSessionID)
        return 1;

    CSingleLockBS lock(&m_cs, TRUE);
    CSession* pSession = FindSession(dwSessionID);
    if (!pSession)
        return 1;

    // An accepted socket is disconnected first; the session is closed when that completes.
    CSockStream* pSock = pSession->m_pSocket;
    if (pSock && pSock->m_nRole == SOCK_ROLE_ACCEPTED && dwReason != 6)
    {
        BYTE bResult = pSock->Disconnect(dwReason);
        if (bResult == 1 || bResult == 2)
            return 1;
    }

    pSession->m_Link.Unlink();
    *GetSlot(dwSessionID) = NULL;
    pSession->CloseInternal(dwReason);
    m_IDPool.Free(dwSessionID);
    m_SessionPool.Free(pSession);
    return 1;
}

// SessionMgr_ReapExpiredSessions (0x4948d0).
int CSessionTable::ReapExpiredSessions(DWORD dwTimeout)
{
    CSingleLockBS lock(&m_cs, TRUE);
    for (CSessionLink* pLink = CSessionLink::IterFirst(); pLink; pLink = CSessionLink::IterNext())
    {
        CSession* pSession = CSession::FromLink(pLink);
        BOOL bAlive = pSession->m_bTrusted == TRUE ? pSession->IsAlive((DWORD)-1)
                                                   : pSession->IsAlive(dwTimeout);
        if (bAlive)
            continue;

        // An accepted socket whose disconnect could be issued is closed when it completes.
        CSockStream* pSock = pSession->m_pSocket;
        if (pSock && pSock->m_nRole == SOCK_ROLE_ACCEPTED && pSock->Disconnect(2) == 1)
            continue;

        DWORD dwID = pSession->m_dwID;
        pSession->m_Link.Unlink();
        *GetSlot(dwID) = NULL;
        pSession->CloseInternal(2);
        if (dwID)
            m_IDPool.Free(dwID);
        m_SessionPool.Free(pSession);
    }
    return CSessionLink::ms_nCount;
}

// CNetEngine_ReapClosedSessions (0x494a70).
void CSessionTable::ReapClosedSessions()
{
    CSingleLockBS lock(&m_cs, TRUE);
    for (CSessionLink* pLink = CSessionLink::IterFirst(); pLink; pLink = CSessionLink::IterNext())
    {
        CSession* pSession = CSession::FromLink(pLink);
        CSockStream* pSock = pSession->m_pSocket;
        if (!pSock || pSock->m_nRole != SOCK_ROLE_ACCEPTED || pSession->m_bTrusted == TRUE)
            continue;

        DWORD dwID = pSession->m_dwID;
        pSession->CloseInternal(1);
        pSession->m_Link.Unlink();
        m_SessionPool.Free(pSession);
        *GetSlot(dwID) = NULL;
        if (dwID)
            m_IDPool.Free(dwID);
    }
}

// SessionList_DisconnectAll (0x494510).
void CSessionTable::DisconnectAll()
{
    CSingleLockBS lock(&m_cs, TRUE);
    for (CSessionLink* pLink = CSessionLink::IterFirst(); pLink; pLink = CSessionLink::IterNext())
        CSession::FromLink(pLink)->DisconnectSocketIfAny();
}

void CSessionTable::GetCounters(DWORD* pdwTotal, DWORD* pdwUsed, DWORD* pdwFree)
{
    CSingleLockBS lock(&m_cs, TRUE);
    *pdwTotal = m_SessionPool.m_nCapacity;
    DWORD dwUsed = m_SessionPool.m_nInUse;
    *pdwUsed = dwUsed;
    *pdwFree = *pdwTotal - dwUsed;
}
