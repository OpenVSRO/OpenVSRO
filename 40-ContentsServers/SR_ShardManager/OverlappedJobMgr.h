#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>

#include "BSLib/BSDebug.h"
#include "BSLib/IDPool.h"
#include "BSLib/SingletonT.h"

class CMsg;
class CUser;
class transaction;

// The running transactions of the shard (COverlappedJobMgr, static object 0x89A0EC, 0x34 bytes;
// g_pOverlappedJobMgr 0x8A8910). A job is registered under its ID when it starts, answered by
// the 0xBC00 acks of the other users and timed out by the 1-second timer of the main process.
class COverlappedJobMgr : public CSingletonT<COverlappedJobMgr>
{
public:
    // COverlappedJobMgr_StaticInit (0x421ba0): asserts that there is no other instance and
    // becomes g_pOverlappedJobMgr.
    COverlappedJobMgr();
    // COverlappedJobMgr::dtor (0x421cb0, deleting destructor vf00 0x421c40)
    virtual ~COverlappedJobMgr();

    // The ID of a new transaction (CIDPool::Alloc on +0x14, transaction::ctor).
    DWORD AllocJobID()                  { return m_IDPool.Alloc(); }

    // COverlappedJobMgr::Tick (0x421de0): the seconds since the last tick are added to every
    // job; a job past its timeout gets OnTimeout and RemovePending and is unregistered.
    void Tick();
    // COverlappedJobMgr::OnAuthorizeAck_BC00 (0x421f70): the answer of a user to the job
    // dwJobID; 1 when the job took it.
    int OnAuthorizeAck_BC00(DWORD dwJobID, CMsg* pMsg);
    // COverlappedJobMgr::FindJob (0x422090)
    transaction* FindJob(DWORD dwJobID);
    // COverlappedJobMgr::StartJob (0x422150): registers the job for pUser and sends its
    // request; 0 when it was not registered.
    int StartJob(transaction* pJob, CUser* pUser, CMsg* pMsg);

private:
    // COverlappedJobMgr::DestroyAllJobs (0x421d30): every job released, the map cleared.
    void DestroyAllJobs();
    // COverlappedJobMgr::TryRegisterJob (0x4220f0)
    int TryRegisterJob(transaction* pJob, CUser* pUser);
    // COverlappedJobMgr::UnregisterJob (0x422180): the ID back to the pool, the job released
    // and erased; 0 for an unknown ID.
    int UnregisterJob(DWORD dwJobID);

public:
    DWORD                           m_dwLastTick;   // +04
    std::map<DWORD, transaction*>   m_mapJob;       // +08
    CIDPool                         m_IDPool;       // +14
};

C_ASSERT(FIELD_OFFSET(COverlappedJobMgr, m_mapJob) == 0x08);
C_ASSERT(FIELD_OFFSET(COverlappedJobMgr, m_IDPool) == 0x14);
C_ASSERT(sizeof(COverlappedJobMgr) == 0x34);

// 0x8A8910
#define g_pOverlappedJobMgr (CSingletonT<COverlappedJobMgr>::ms_pInstance)

// GetSingleton_COverlappedJobMgr (0x40baf0): g_pOverlappedJobMgr, asserted.
inline COverlappedJobMgr* GetSingleton_COverlappedJobMgr()
{
    if (!g_pOverlappedJobMgr)
        BSAssertFail();
    return g_pOverlappedJobMgr;
}
