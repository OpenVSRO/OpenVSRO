#pragma once

#include <winsock2.h>
#include <windows.h>

#include "Common/Framework/ClientProcessBase.h"
#include "client/ClientNetData.h"
#include "client/SConfirmCodeImageView.h"

class CMsg;

class __single_inheritance CClientProcess;

// The client's opcodes handled by CClientProcess.
enum
{
    GATEWAY_MSG_CONFIRM_CODE        = 0x2322,   // the confirmation-code picture
    GATEWAY_MSG_CONFIRM_CODE_ACK    = 0xA323,   // answer to the code of 0x6323
};

// The client's notifications to the owner window.
enum
{
    CLIENT_WM_CONFIRM_CODE          = 0x1402,   // the picture is in g_pConfirmCodeImage
    CLIENT_WM_CONFIRM_CODE_RESULT   = 0x1403,   // lParam the result, wParam (result 2) two words
};

// The client's message handler (RTTI .?AVCClientProcess@@, runtime class 0xE15344, vftable
// 0xE1B454, 32 slots). The framework base has the slots 2, 3 and 6..25 (client addresses:
// Initialize 0x4CE560, Run 0x4CE6B0, Dispatch 0x4CE720, OnUnhandledMsg 0x4CE840, OnMsg_1001 /
// 1002 / 1003 0x4CE8A0 / 0x4CE950 / 0x4CE8C0, OnMsg_1004 / 1005 / 1006 0x4CFA20 / 0x4CFA70 /
// 0x4CFD70, OnMsg_2001 0x4CE9D0, OnMsg_A100 .. 6902 0x4CF0C0, 0x4CF320, 0x4CF500, 0x4CF7A0,
// 0x4CFE00, 0x4CFE30, 0x4CFEC0, 0x4D01A0, OnMsg_2F01 / 2F02 / 2F03 0x4CF890 / 0x4CF900 /
// 0x4CF990; OnTimerEvent 0x4CE530, Notify 0x4D0290, ReadPatchFileList 0x4CD780, FormatDateTime
// 0x4CF350, ReadMassiveString 0x4D3750, InitPeerPairTable 0x4CD490, ReadPeerPairValues
// 0x4CD5B0); the client adds the confirmation code (26 / 27) and the peer handlers 28..31.
class CClientProcess : public CClientProcessBase<CClientProcess, CClientNetData>
{
    BS_DECLARE_DYNCREATE(CClientProcess)                                        // 0 0x4CE520

public:
    // 0x4CE3F0 (CreateObject 0x4CE390, DeleteObject 0x4CE500)
    CClientProcess();
    // scalar deleting 0x4CE450
    virtual ~CClientProcess();                                                  // 1

    // 0x4CE710: kills the timer.
    virtual int SignalStop();                                                   // 4

    // 0x4D01E0: the confirmation-code picture (ReadConfirmCodeImage), then
    // CLIENT_WM_CONFIRM_CODE.
    virtual void OnMsg_2322(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 26
    // 0x4D0230: {BYTE result; result 2: DWORD, DWORD} -> CLIENT_WM_CONFIRM_CODE_RESULT.
    virtual void OnMsg_A323(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 27
    // 0x4D0310, 0x4D0590, 0x4D0770, 0x4D0830: peers.
    virtual void OnMsg_2012(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 28
    virtual void OnMsg_200E(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 29
    virtual void OnMsg_200F(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 30
    virtual void OnMsg_2013(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 31

    // The framework hooks (see CClientProcessBase).
    void RegisterOwnHandlers();
    // An accepted 0xA102 carries nothing more.
    void ReadLoginGrantTail(CMsg* pMsg);
    // The error 1 of 0xA102: two DWORDs whose low words become the wParam.
    WPARAM ReadLoginError1(CMsg* pMsg);
};

C_ASSERT(FIELD_OFFSET(CClientProcess, m_hWnd) == (sizeof(void*) == 8 ? 120 : 0x4C));
C_ASSERT(FIELD_OFFSET(CClientProcess, m_pMassive) == (sizeof(void*) == 8 ? 136 : 0x58));
C_ASSERT(FIELD_OFFSET(CClientProcess, m_aHandler) == (sizeof(void*) == 8 ? 144 : 0x5C));
C_ASSERT(sizeof(CClientProcess) == (sizeof(void*) == 8 ? 524424 : 0x40058));

// 0x4CDA30: the farms and shards of 0xA101. The shards carry their farm in the formats 1 and 4
// (CClientNet::m_dwShardListFormat).
void ReadShardList(CMsg* pMsg, DWORD dwFormat);
// 0x4CD3C0: {BYTE type, WORD size, size bytes} of 0x2322 into the confirmation-code globals
// (the old picture is freed first).
void ReadConfirmCodeImage(CMsg* pMsg);

// The confirmation-code picture of 0x2322 (CPSTitle shows it on CLIENT_WM_CONFIRM_CODE). Plain
// globals, zeroed by the static initialiser 0x4C76A0; the picture is freed at exit (0x4CD390).
// g_pConfirmCodeImage (0x0115E4A0, operator new of g_wConfirmCodeSize bytes) is declared in
// client/SConfirmCodeImageView.h.
extern BYTE g_byConfirmCodeType;                        // 0x0115E49C
extern WORD g_wConfirmCodeSize;                         // 0x0115E49E
