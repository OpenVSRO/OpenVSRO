#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/PoolStl.h"
#include "ClientNet/ClientProcessBase.h"
#include "ClientNetData.h"

class CMsg;

class __single_inheritance CClientProcess;

// The launcher's message handler (task g_dwClientTaskID, runtime class 0x49bfc8, vftable
// 0x49c0c4, 30 slots). The framework base has the slots 2, 3 and 6..25 (launcher addresses:
// Initialize 0x40a2d0, Run 0x40a400, Dispatch 0x40a470, OnUnhandledMsg 0x40a590, OnMsg_1001 /
// 1002 / 1003 0x40a5f0 / 0x40a790 / 0x40a680, OnMsg_1004 / 1005 / 1006 0x40b8f0 / 0x40b9c0 /
// 0x40bd40, OnMsg_2001 0x40a870, OnMsg_A100 .. 6902 0x40af40, 0x40b190, 0x40b370, 0x40b650,
// 0x40be30, 0x40beb0, 0x40bf80, 0x40c210, OnMsg_2F01 / 2F02 / 2F03 0x40b780 / 0x40b7f0 /
// 0x40b860; OnTimerEvent 0x40a2a0, Notify 0x40c240, ReadPatchFileList 0x4095b0, FormatDateTime
// 0x40b1c0, ReadMassiveString 0x40eab0); the launcher adds the peer handlers 26..29.
class CClientProcess : public CClientProcessBase<CClientProcess, CClientNetData>
{
    BS_DECLARE_DYNCREATE(CClientProcess)                                        // 0

public:
    // 0x40a1b0
    CClientProcess();
    // 0x40a210
    virtual ~CClientProcess();                                                  // 1

    // 0x40a460: kills the timer.
    virtual int SignalStop();                                                   // 4

    // 0x40c2c0, 0x40c540, 0x40c680, 0x40c740: peers.
    virtual void OnMsg_2012(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 26
    virtual void OnMsg_200E(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 27
    virtual void OnMsg_200F(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 28
    virtual void OnMsg_2013(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 29

    // The framework hooks (see CClientProcessBase).
    void RegisterOwnHandlers();
    // The login flag byte of an accepted 0xA102.
    void ReadLoginGrantTail(CMsg* pMsg);
    // The error 1 of 0xA102 carries nothing more.
    WPARAM ReadLoginError1(CMsg* pMsg);
};

C_ASSERT(FIELD_OFFSET(CClientProcess, m_hWnd) == 0x4C);
C_ASSERT(FIELD_OFFSET(CClientProcess, m_pMassive) == 0x58);
C_ASSERT(FIELD_OFFSET(CClientProcess, m_aHandler) == 0x5C);
C_ASSERT(sizeof(CClientProcess) == 0x40058);

// 0x409840: the farms and shards of 0xA101. The shards carry their farm in the formats 1 and 4
// (CClientNet::m_dwShardListFormat).
void ReadShardList(CMsg* pMsg, DWORD dwFormat);
