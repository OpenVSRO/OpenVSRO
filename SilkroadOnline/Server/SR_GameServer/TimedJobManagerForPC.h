#pragma once
#include <winsock2.h>
#include <windows.h>
#include "SR_GameServer/TimedJobManager.h"

class CTimedJobManagerForPC : public CTimedJobManager
{
public:
    // 0x6566D0 (__stdcall)
    CTimedJobManagerForPC();
    // sub_656750 (scalar deleting 0x656730): the vftable, then the base destructor (the body is
    // empty). eax: the base destructor's.
    virtual ~CTimedJobManagerForPC();

    // Slots 2 .. 9 (0x6567A0 .. 0x656940): a record of the _TIMEDJOB table (instance table 17),
    // AQ_TimedJob, the delete statement through AQ_BrutalQuery, the logs of CLogBuilder, the
    // owner's peer messages (CGObj slots 158 / 159) and GameDBJob_Post.
    virtual void* CreateRecord();                                           // 2
    virtual AQ_TimedJob* CreateInsertJob();                                 // 3
    virtual void DeleteJobRecord(CTimedJob* pJob);                          // 4
    virtual void LogItem(BYTE byOperation, BYTE byFrom, BYTE byTo, DWORD dw64, int n68,
                         CGObjChar* pOther, CGItem* pItem, const void* pParam); // 5
    virtual void LogChar(BYTE byOperation, DWORD dw10, DWORD dw14, const char* pszDesc); // 6
    virtual CMsg* AllocMsg(WORD wOpcode);                                   // 7
    virtual void SendMsg(CMsg* pMsg);                                       // 8
    virtual BOOL PostInsertJob(AQ_TimedJob* pJob, int nArg2);               // 9

    // sub_656500 (manager in eax, state pushed; sub_4E2940 CGObjPC::SetPKState): slot 14 (7,
    // state) of every job of kind 7. The binary leaves the end pointer of that vector in eax
    // (NULL when it never held a job); the only caller returns it from a function the rewrite
    // keeps void, so void here.
    void OnPKStateChanged(int nState);
};
