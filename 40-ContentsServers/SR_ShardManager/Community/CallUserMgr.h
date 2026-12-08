#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/BSDebug.h"
#include "BSLib/SingletonT.h"

class CMsg;
class CUser;
class trs_calluser_job;

// The call user requests of the game servers (CCallUserMgr, static object 0x89A394, 4 bytes;
// g_pCallUserMgr 0x8A8920): 0x7030 calls the members of the caller's guild, 0x751A one user
// (0x702E is accepted without a job). The users that accept get the caller's position (0x3833).
class CCallUserMgr : public CSingletonT<CCallUserMgr>
{
public:
    // CCallUserMgr::CreateSingleton (0x434e40)
    CCallUserMgr();
    // CCallUserMgr::dtor (0x434ed0)
    virtual ~CCallUserMgr();

    // CCallUserMgr::OnCallUserRequest (0x434f90, from OnMsg_7C00): 1 when the job started,
    // otherwise the error the requester gets in 0x3C01.
    WORD OnCallUserRequest(DWORD dwJID, WORD wOpcode, CMsg* pMsg);
    // CCallUserMgr::OnCallUserResult (0x435320, trs_calluser_job::OnAnswer): an accepting user
    // gets 0x3833 with the caller's position.
    void OnCallUserResult(DWORD dwAnswerJID, trs_calluser_job* pJob, BYTE byAnswer);

    // CCallUserMgr::CheckUserState (0x434f20): 1 when the user may take part, 2 without user,
    // 3 when not in game, 0x6407 without messenger (0x702E), 0x4C0D without guild (0x7030).
    static WORD CheckUserState(CUser* pUser, WORD wOpcode);
};

// 0x8A8920
#define g_pCallUserMgr (CSingletonT<CCallUserMgr>::ms_pInstance)
