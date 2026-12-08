#pragma once

#include <winsock2.h>
#include <windows.h>
#include <set>
#include <string>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_LogWriter.h"

class CGObjPC;
namespace ServerFramework { class COverlapJob_Local; }

namespace WMGR
{

// The results of the block list calls go to the whisper handler (sub_518DB0) as they are:
// 0 done / posted, 1 list full, 2 already blocked, 3 not blocked or the own name, 4 failed.

// The whisper block list of a player (RTTI WMGR::CWhisperManager, vftable 0xAE0C14, 0x18 bytes;
// a member of CGObjPC: slots 212 Init, 214 Release). The names are kept in the database
// (CInstanceBlockedWhispererEntity) through the jobs of sub_44DF60.
class CWhisperManager
{
public:
    typedef std::set<std::string> NameSet;

    // sub_435570 (__stdcall)
    CWhisperManager()
    {
        m_dw10 = 0;
        m_pOwner = NULL;
    }
    // sub_435640 (deleting destructor vf00 0x4355d0): the set only.
    virtual ~CWhisperManager() {}                                           // 0

    // sub_435690 (manager in eax, owner in ecx, value in edx): 0.
    int Init(CGObjPC* pOwner, DWORD dwValue)
    {
        m_pOwner = pOwner;
        m_dw10 = dwValue;
        return 0;
    }
    // sub_4356A0 (manager in eax): with a shard database the names are dropped; without one a
    // non-empty list asserts.
    void Release();

    // sub_435DB0 (__stdcall): 2 when the name is blocked, 3 otherwise.
    int Find(std::string strName);
    // sub_4356F0: the database job that adds the name (0 when it was posted).
    int AddBlock(std::string strName);
    // sub_435AE0: the database job that removes the name.
    int DelBlock(std::string strName);
    // sub_435930 (job in ecx, manager pushed): the answer of the add job; result 100 adds the
    // job's name.
    int OnAddBlockDone(ServerFramework::COverlapJob_Local* pJob);
    // sub_435CD0 (__stdcall): the answer of the delete job (asserts without a job); result 100
    // removes the job's name.
    int OnDelBlockDone(ServerFramework::COverlapJob_Local* pJob);
    // sub_435AA0 (name in eax: the string of the loaded record + 0x1C, manager in ecx): a name
    // loaded by AQ_CharDataLoader (added when missing).
    void AddLoadedName(const std::string& strName);
    // sub_435EB0 (__stdcall): BYTE count, then the names (WORD length + characters) into
    // g_PCDataStream.
    void Write();

public:
    NameSet         m_setName;      // +04
    DWORD           m_dw10;         // +10
    CGObjPC*        m_pOwner;       // +14
};

} // namespace WMGR

C_ASSERT(FIELD_OFFSET(WMGR::CWhisperManager, m_setName) == 0x04);
C_ASSERT(FIELD_OFFSET(WMGR::CWhisperManager, m_dw10) == 0x10);
C_ASSERT(FIELD_OFFSET(WMGR::CWhisperManager, m_pOwner) == 0x14);
C_ASSERT(sizeof(WMGR::CWhisperManager) == 0x18);

// ---------------------------------------------------------------------------------------------
// Provided by the AQ job part (the block list job of sub_44DF60)

// sub_44DF60: a new job.
// WhisperJob_Alloc: AQ_WhisperBlockingJob::Alloc (sub_44DF60, rizin: pool alloc 0x44E530 + AcquireId 0x94FCD0; LINKGAP pass 3).
// sub_44E0F0 (operation in ecx: 1 add, 2 delete; name in edx; owner in ebx; job pushed).
// WhisperJob_Init: AQ_WhisperBlockingJob::Init (sub_44E0F0; LINKGAP pass 3).
// slot 3 of the job (the job pushed as well).
// WhisperJob_Release: AQ_WhisperBlockingJob::ReturnToPool (slot 3; LINKGAP pass 3).
// +0x28 the result (1 .. 3 errors, 100 done), +0x34 the name.
inline int WhisperJob_GetResult(ServerFramework::COverlapJob_Local* pJob)
{
    return *(int*)((BYTE*)pJob + 0x28);
}
inline const char* WhisperJob_GetName(ServerFramework::COverlapJob_Local* pJob)
{
    return (const char*)((BYTE*)pJob + 0x34);
}
