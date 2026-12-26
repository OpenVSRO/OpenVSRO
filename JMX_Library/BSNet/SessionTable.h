#pragma once

#include <windows.h>

#include <atomic>

#include "BSLib/BSAlloc.h"
#include "BSLib/ChunkAllocator.h"
#include "BSLib/IDPool.h"
#include "BSLib/thread/SynchObject.h"
#include "BSNet/Session.h"

class CSockStream;

// The engine's sessions (CNetEngine +0x28C): pooled CSession objects, a pool of session IDs and
// the ID -> session slot vector. Closed sessions go back to the pool and their IDs back to the
// ID pool.
class CSessionTable
{
public:
    CSessionTable();
    ~CSessionTable();

    // SessionTable_InitLocked: dwMaxSessions IDs (1..n) and as many empty slots. TRUE.
    BOOL Initialize(DWORD dwMaxSessions);
    // Closes (reason 4) and unlinks every session in a slot and empties the slot vector. The
    // sessions, their IDs and the pool counters are left alone.
    void CloseAll();
    // The session in slot dwID. Unknown IDs return NULL.
    CSession* FindSession(DWORD_PTR dwID);

    // Takes a session and an ID, grows the slot vector when needed and binds the socket
    // (CSession::Bind). Returns the ID, 0 on failure.
    DWORD CreateNewSession(CSockStream* pSock, DWORD dwTaskID);
    // DisconnectSession: an accepted socket first gets a disconnect (the session is closed when
    // it completes, with reason 6); otherwise the session is released and closed. Always 1.
    int Close(DWORD dwSessionID, DWORD dwReason);
    // Maintainer job: closes the linked sessions that are no longer alive (idle longer than
    // dwTimeout, trusted sessions never). Returns the number of linked sessions.
    int ReapExpiredSessions(DWORD dwTimeout);
    // CleanupDisconnectedSessions: closes every linked untrusted session with an accepted
    // socket.
    void ReapClosedSessions();
    // Clears the message task of every linked session's socket (shutdown).
    void DisconnectAll();

    // NetStat_GetPoolCounters_A: session pool capacity, sessions in use and free.
    void GetCounters(DWORD* pdwTotal, DWORD* pdwUsed, DWORD* pdwFree);

public:
    CCriticalSectionBS              m_cs;               // +0
    CIDPool                         m_IDPool;           // +3C
    CChunkAllocatorST<CSession>     m_SessionPool;      // +5C

private:
    // The slots of the sessions by ID, in segments that never move: FindSession, which every sent
    // message calls, reads them without the lock. Not in the original (fix), whose vector needs it.
    enum
    {
        SEGMENT_SIZE    = 4096,
        SEGMENT_COUNT   = 1024,
    };
    typedef std::atomic<CSession*> SLOT;

    // Under m_cs: the slot of an ID, NULL when there cannot be one.
    SLOT* GetSlot(DWORD dwID);

    std::atomic<SLOT*>              m_apSegment[SEGMENT_COUNT];
};
