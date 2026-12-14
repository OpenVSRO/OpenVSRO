#include "KeepAlive.h"

#include "BSNet/NetEngine.h"
#include "BSNet/SockSystem.h"

// KeepAliveList_Add (0x481960).
void CNetEngine::AddKeepAliveEntry(const KEEPALIVE_ENTRY* pEntry)
{
    CSingleLockBS lock(&m_csKeepAlive, TRUE);
    m_listKeepAlive.push_back(*pEntry);
}

// KeepAlive_TryConnect (0x481a30).
void CNetEngine::TryKeepAliveConnect()
{
    KeepAliveList pending;
    {
        CSingleLockBS lock(&m_csKeepAlive, TRUE);
        for (KeepAliveList::iterator it = m_listKeepAlive.begin(); it != m_listKeepAlive.end(); )
        {
            KeepAliveList::iterator current = it++;
            if (!current->dwSessionID)
                pending.splice(pending.end(), m_listKeepAlive, current);
        }
    }
    while (!pending.empty())
    {
        KEEPALIVE_ENTRY& e = pending.front();
        CSockStream* pSock = m_ConnectPool.Alloc();
        const sockaddr* pBindAddr = e.Bind.sin_addr.s_addr ? (const sockaddr*)&e.Bind : NULL;
        if (pSock && pSock->Connect(pBindAddr, (const sockaddr*)&e.To))
        {
            // Publish the entry before a concurrent close can clear its new session ID.
            // Close also takes the session table lock before the keep-alive lock.
            CSingleLockBS tableLock(&m_SessionTable.m_cs, TRUE);
            DWORD dwTask = e.dwTaskID ? e.dwTaskID : m_Config.aSocket[SOCK_ROLE_CONNECTED].dwSessionParam;
            e.dwSessionID = m_SessionTable.CreateNewSession(pSock, dwTask);
            if (e.dwSessionID)
            {
                e.nFailCount = 0;
                CSingleLockBS lock(&m_csKeepAlive, TRUE);
                m_listKeepAlive.splice(m_listKeepAlive.end(), pending, pending.begin());
                continue;
            }
        }
        if (pSock)
            pSock->ReleaseToConnectPool(this);
        if (++e.nFailCount < 0)
            e.nFailCount = 0;
        if (e.nFailCount > 15)
        {
            const BYTE* pTo = (const BYTE*)&e.To.sin_addr;
            const BYTE* pBind = (const BYTE*)&e.Bind.sin_addr;
            NetEngineLog(0x2000001,
                         "cannot establish keep alive session : %d.%d.%d.%d %d "
                         "(bind %d.%d.%d.%d)",
                         pTo[0], pTo[1], pTo[2], pTo[3], htons(e.To.sin_port),
                         pBind[0], pBind[1], pBind[2], pBind[3]);
        }
        CSingleLockBS lock(&m_csKeepAlive, TRUE);
        m_listKeepAlive.splice(m_listKeepAlive.end(), pending, pending.begin());
    }
}

// KeepAliveList_ClearSession (0x481bc0).
void CNetEngine::ClearKeepAliveSession(DWORD dwSessionID)
{
    CSingleLockBS lock(&m_csKeepAlive, TRUE);
    for (KeepAliveList::iterator it = m_listKeepAlive.begin(); it != m_listKeepAlive.end(); ++it)
    {
        if (it->dwSessionID == dwSessionID)
        {
            it->dwSessionID = 0;
            break;
        }
    }
}

BOOL CNetEngine::RemoveKeepAliveTarget(DWORD dwSessionID)
{
    CSingleLockBS lock(&m_csKeepAlive, TRUE);
    for (KeepAliveList::iterator it = m_listKeepAlive.begin(); it != m_listKeepAlive.end(); ++it)
    {
        if (it->dwSessionID == dwSessionID)
        {
            m_listKeepAlive.erase(it);
            return TRUE;
        }
    }
    return FALSE;
}

void CNetEngine::AddKeepAliveTarget(const char* pszHost, u_short wPort, const char* pszBindIP,
                                    DWORD dwTaskID, DWORD dwSessionID)
{
    ULONG ulBind = ResolveHostIPv4(pszBindIP);
    ULONG ulHost = ResolveHostIPv4(pszHost);
    if (ulHost == INADDR_NONE || ulBind == INADDR_NONE)
        return;

    sockaddr_in to;
    sockaddr_in bind;
    memset(&to, 0, sizeof(to));
    memset(&bind, 0, sizeof(bind));
    to.sin_family = AF_INET;
    to.sin_port = htons(wPort);
    to.sin_addr.s_addr = ulHost;
    bind.sin_family = AF_INET;
    bind.sin_addr.s_addr = ulBind;
    KEEPALIVE_ENTRY entry;
    entry.Init((const sockaddr*)&to, bind.sin_addr.s_addr ? (const sockaddr*)&bind : NULL,
               dwTaskID, dwSessionID);
    AddKeepAliveEntry(&entry);
}
