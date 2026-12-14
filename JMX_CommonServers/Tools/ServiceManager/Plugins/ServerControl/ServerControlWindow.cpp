#include "ServerControlWindow.h"

#include <stdio.h>
#include <string>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerControl.h"

using namespace ServerFramework;

enum
{
    // The ping timer (WM_TIMER of the window).
    SC_PING_TIMER_ID        = 0x101,
    SC_PING_TIMER_ELAPSE    = 5000,
};

// Error texts of the answers, by error code (1..; the original indexes them with code - 1).
// SC_ErrorText checks the code (the binary does not: 0 or a code past the table reads the
// neighbouring data as the text pointer).
// 0x1005A360: launch (0xB006).
static const char* const s_apszLaunchError[] =
{
    "invalid module id",
    "invalid path : create process failed",
    "relaymsg failed",
    "invalid server id",
};
// 0x1005A370: shutdown (0xB007).
static const char* const s_apszShutdownError[] =
{
    "invalid module id",
    "cannot find process",
    "relaymsg failed",
    "invalid server id",
};
// 0x1005A380: shutdown of a game server (0xB308).
static const char* const s_apszShutdownSaveError[] =
{
    "invalid module id",
    "cannot find process",
    "relaymsg failed",
    "invalid server id",
};
// 0x1005A390: start / stop service (0xB008).
static const char* const s_apszServiceError[] =
{
    "relaymsg failed",
    "invalid server",
    "abnormal condition",
};
// 0x1005A39C: the service operations (1 start, 2 stop).
static const char* const s_apszServiceOperation[] =
{
    "START_SERVICE",
    "STOP_SERVICE",
};

// The text of an error code of a table; an empty text for a code outside it.
template <size_t N>
static const char* SC_ErrorText(const char* const (&apszTable)[N], BYTE byError)
{
    if (byError < 1 || byError > N)
        return "";
    return apszTable[byError - 1];
}

// 0x10011060
CServerControlWindow::CServerControlWindow()
{
}

// 0x100110E0
CServerControlWindow::~CServerControlWindow()
{
}

// 0x10011140
bool CServerControlWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    if (!RegisterWindowClass(hInstance, "ServerControlWindow"))
        return false;
    RECT rc = { 0, 0, 10, 10 };
    if (!CreateWin32Window(WS_EX_CLIENTEDGE, "ServerControlWindow", "ServerControlWindow",
                           WS_CHILD | WS_VISIBLE, hParent, hInstance, rc, NULL))
        return false;
    if (!m_ArchView.Create(hInstance, m_hWnd))
        return false;
    InsertMsgHandler(WM_ERASEBKGND, &CServerControlWindow::OnEraseBkgnd);
    InsertMsgHandler(WM_SIZE, &CServerControlWindow::OnSize);
    InsertMsgHandler(WM_TIMER, &CServerControlWindow::OnTimer);

    memset(m_aHandler, 0, sizeof(m_aHandler));
    m_aHandler[SC_OP_FACULTY_ACK] = &CServerControlWindow::OnFacultyAck;
    m_aHandler[SC_OP_SERVER_STATUS] = &CServerControlWindow::OnServerStatus;
    m_aHandler[SC_OP_LAUNCH_ACK] = &CServerControlWindow::OnLaunchAck;
    m_aHandler[SC_OP_SHUTDOWN_ACK] = &CServerControlWindow::OnShutdownAck;
    m_aHandler[SC_OP_SHUTDOWN_SAVE_ACK] = &CServerControlWindow::OnShutdownSaveAck;
    m_aHandler[SC_OP_SERVICE_ACK] = &CServerControlWindow::OnServiceAck;
    m_aHandler[SC_OP_MACHINE_STATUS_ACK] = &CServerControlWindow::OnMachineStatusAck;
    m_aHandler[SC_OP_REFRESH_ARTICLE_ACK] = &CServerControlWindow::OnRefreshArticleAck;
    m_aHandler[SC_OP_REFRESH_FRANCHISE_IP_ACK] = &CServerControlWindow::OnRefreshFranchiseIPAck;
    m_aHandler[SC_OP_CHANGE_SHARD_DATA_ACK] = &CServerControlWindow::OnChangeShardDataAck;
    m_aHandler[SC_OP_QUERY_SHARD_SERVICE_ACK] = &CServerControlWindow::OnQueryShardServiceAck;
    m_aHandler[SC_OP_SET_SHARD_SERVICE_ACK] = &CServerControlWindow::OnSetShardServiceAck;
    m_aHandler[SC_OP_SUSPECTED_USER_ACK] = &CServerControlWindow::OnSuspectedUserAck;

    SetTimer(m_hWnd, SC_PING_TIMER_ID, SC_PING_TIMER_ELAPSE, NULL);
    g_pSMNet->SendMsg(g_pSMNet->AllocMsg(SC_OP_QUERY_SHARD_SERVICE_REQ));
    return true;
}

// 0x10011330
bool CServerControlWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
    {
        PFN_SC_MSG_HANDLER pfnHandler = m_aHandler[pMsg->GetOpcode()];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(pMsg, pMassive);
        return true;
    }
    if (pMassive)
    {
        PFN_SC_MSG_HANDLER pfnHandler = m_aHandler[pMassive->m_wOpcode];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(NULL, pMassive);
    }
    return true;
}

// 0x10011320
LRESULT CServerControlWindow::OnEraseBkgnd(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    return 1;
}

// 0x100112D0
LRESULT CServerControlWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    RECT rc;
    GetClientRect(&rc);
    MoveWindow(m_ArchView.m_hWnd, 0, 0, rc.right - rc.left, rc.bottom - rc.top, TRUE);
    return 0;
}

// 0x10011410
LRESULT CServerControlWindow::OnTimer(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    CERT_MODULE* pGlobalManager;
    CERT_MODULE* pCertification;
    CERT_MODULE* pMachineManager;

    // Ping every running body but the division's own servers; a body that is not running has
    // no ping pending.
    ServerBodyList* pBodyList = g_pSMArch->GetServerBodyList();
    for (ServerBodyList::iterator it = pBodyList->begin(); it != pBodyList->end(); ++it)
    {
        SERVER_BODY* pBody = *it;
        pGlobalManager = g_pSMArch->FindModuleByName("GlobalManager");
        if (pBody->pModule == pGlobalManager)
            continue;
        pCertification = g_pSMArch->FindModuleByName("Certification");
        if (pBody->pModule == pCertification)
            continue;
        pMachineManager = g_pSMArch->FindModuleByName("MachineManager");
        if (pBody->pModule == pMachineManager)
            continue;
        if (pBody->nState == SC_BODY_STATE_OPERATING || pBody->nState == SC_BODY_STATE_STANDBY)
        {
            ++g_pSMArch->GetServerFaculty(pBody->wID)->wPending;
            CMsg* pMsg = g_pSMNet->AllocMsg(SC_OP_FACULTY_REQ);
            *pMsg << pBody->wID;
            g_pSMNet->SendMsg(pMsg);
        }
        else
        {
            g_pSMArch->GetServerFaculty(pBody->wID)->wPending = 0;
        }
    }

    // The figures of every machine whose MachineManager runs.
    CertMachineList* pMachineList = g_pSMArch->GetMachineList();
    for (CertMachineList::iterator it = pMachineList->begin(); it != pMachineList->end(); ++it)
    {
        SERVER_BODY* pManager = g_pSMArch->FindServerBody((*it)->wMachineManagerID);
        if (!pManager)
            continue;
        if (pManager->nState == SC_BODY_STATE_OPERATING ||
            pManager->nState == SC_BODY_STATE_STANDBY)
        {
            CMsg* pMsg = g_pSMNet->AllocMsg(SC_OP_MACHINE_STATUS_REQ);
            *pMsg << pManager->wID;
            g_pSMNet->SendMsg(pMsg);
        }
    }
    Redraw(RDW_INVALIDATE);
    return 0;
}

// 0x10011380: {BYTE result, WORD body, DWORD ms when result 1}.
void CServerControlWindow::OnFacultyAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    WORD wBodyID;
    *pMsg >> byResult;
    *pMsg >> wBodyID;
    if (byResult == SC_RESULT_OK)
    {
        DWORD dwResponseTime;
        *pMsg >> dwResponseTime;
        m_ArchView.OnFacultyAck(wBodyID, dwResponseTime);
    }
}

// 0x10011640: a body changed state (the console has updated the architecture already).
void CServerControlWindow::OnServerStatus(CMsg* /*pMsg*/, CMassiveMsg* /*pMassive*/)
{
    m_ArchView.LaunchPendingGameServers();
    Redraw(RDW_INVALIDATE);
}

// 0x10011660: {BYTE 1, WORD body} or {BYTE 2, BYTE error, WORD body}.
void CServerControlWindow::OnLaunchAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    WORD wBodyID;
    *pMsg >> byResult;
    if (byResult == SC_RESULT_OK)
    {
        *pMsg >> wBodyID;
        SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
        if (pBody)
            SMLog(SM_LOG_NOTIFY, "launch server success : ^3%d:^4%s", wBodyID,
                  pBody->pModule->szName);
        else
            SMLog(SM_LOG_NOTIFY, "launch server success : ^3%d", wBodyID);
    }
    else
    {
        BYTE byError;
        *pMsg >> byError;
        *pMsg >> wBodyID;
        SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
        if (pBody)
            SMLog(SM_LOG_FATAL, "launch server failed : ^3%d:^4%s - ^2%s", wBodyID,
                  pBody->pModule->szName, SC_ErrorText(s_apszLaunchError, byError));
        else
            SMLog(SM_LOG_FATAL, "launch server failed : ^3%d - ^2%s", wBodyID,
                  SC_ErrorText(s_apszLaunchError, byError));
    }
}

// 0x100117C0: as the launch answer.
void CServerControlWindow::OnShutdownAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    WORD wBodyID;
    *pMsg >> byResult;
    if (byResult == SC_RESULT_OK)
    {
        *pMsg >> wBodyID;
        SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
        if (pBody)
            SMLog(SM_LOG_NOTIFY, "shutdown server success : ^3%d:^4%s", wBodyID,
                  pBody->pModule->szName);
        else
            SMLog(SM_LOG_NOTIFY, "shutdown server success : ^3%d", wBodyID);
    }
    else
    {
        BYTE byError;
        *pMsg >> byError;
        *pMsg >> wBodyID;
        SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
        if (pBody)
            SMLog(SM_LOG_FATAL, "shutdown server failed : ^3%d:^4%s - ^2%s", wBodyID,
                  pBody->pModule->szName, SC_ErrorText(s_apszShutdownError, byError));
        else
            SMLog(SM_LOG_FATAL, "shutdown server failed : ^3%d - ^2%s", wBodyID,
                  SC_ErrorText(s_apszShutdownError, byError));
    }
}

// 0x10011920: as the launch answer (the texts of the shutdown).
void CServerControlWindow::OnShutdownSaveAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    WORD wBodyID;
    *pMsg >> byResult;
    if (byResult == SC_RESULT_OK)
    {
        *pMsg >> wBodyID;
        SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
        if (pBody)
            SMLog(SM_LOG_NOTIFY, "shutdown server success : ^3%d:^4%s", wBodyID,
                  pBody->pModule->szName);
        else
            SMLog(SM_LOG_NOTIFY, "shutdown server success : ^3%d", wBodyID);
    }
    else
    {
        BYTE byError;
        *pMsg >> byError;
        *pMsg >> wBodyID;
        SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
        if (pBody)
            SMLog(SM_LOG_FATAL, "shutdown server failed : ^3%d:^4%s - ^2%s", wBodyID,
                  pBody->pModule->szName, SC_ErrorText(s_apszShutdownSaveError, byError));
        else
            SMLog(SM_LOG_FATAL, "shutdown server failed : ^3%d - ^2%s", wBodyID,
                  SC_ErrorText(s_apszShutdownSaveError, byError));
    }
}

// 0x10011A80: {BYTE result, BYTE error, BYTE operation, WORD body}.
void CServerControlWindow::OnServiceAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    BYTE byError;
    BYTE byOperation;
    WORD wBodyID;
    *pMsg >> byResult;
    *pMsg >> byError;
    *pMsg >> byOperation;
    *pMsg >> wBodyID;
    SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
    const char* pszOperation = s_apszServiceOperation[byOperation - 1];
    if (byResult == SC_RESULT_OK)
    {
        if (pBody)
            SMLog(SM_LOG_NOTIFY, "operate [%s] success : ^3%d:^4%s", pszOperation, wBodyID,
                  pBody->pModule->szName);
        else
            SMLog(SM_LOG_NOTIFY, "operate [%s] success : ^3%d", pszOperation, wBodyID);
    }
    else
    {
        const char* pszError = SC_ErrorText(s_apszServiceError, byError);
        if (pBody)
            SMLog(SM_LOG_FATAL, "operate [%s] failed : ^3%d:^4%s - ^2%s", pszOperation, wBodyID,
                  pBody->pModule->szName, pszError);
        else
            SMLog(SM_LOG_FATAL, "operate [%s] failed : ^3%d - ^2%s", pszOperation, wBodyID,
                  pszError);
    }
}

// 0x10011BF0: {BYTE 1, WORD MachineManager, DWORD figures[8]} or {BYTE 2, BYTE error, WORD
// MachineManager}.
void CServerControlWindow::OnMachineStatusAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    WORD wBodyID;
    *pMsg >> byResult;
    if (byResult == SC_RESULT_FAIL)
    {
        BYTE byError;
        *pMsg >> byError;
        *pMsg >> wBodyID;
        // An unknown body is ignored (the binary dereferences it, here and below).
        SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
        if (!pBody)
            return;
        switch (byError)
        {
        case 1:
            SMLog(SM_LOG_FATAL,
                  "cannot query machine status : ^4%s - ^2invalid machine manager",
                  pBody->pMachine->szName);
            break;
        case 2:
            SMLog(SM_LOG_FATAL, "cannot query machine status : ^4%s - ^2relaymsg",
                  pBody->pMachine->szName);
            break;
        case 3:
            SMLog(SM_LOG_FATAL,
                  "cannot query machine status : ^4%s - ^machine manager internal error",
                  pBody->pMachine->szName);
            break;
        }
        return;
    }
    *pMsg >> wBodyID;
    SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
    if (!pBody)
        return;
    SM_MACHINE_STATUS* pStatus = g_pSMArch->GetMachineStatus(pBody->pMachine->dwID);
    for (int i = 0; i < 8; ++i)
        *pMsg >> pStatus->adw[i];
    m_ArchView.Redraw(RDW_INVALIDATE);
}

// 0x10011E30: {WORD GatewayServer, BYTE result}.
void CServerControlWindow::OnRefreshArticleAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    WORD wBodyID;
    BYTE byResult;
    *pMsg >> wBodyID;
    *pMsg >> byResult;
    SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
    if (!pBody)
        return;
    if (byResult == SC_RESULT_OK)
        SMLog(SM_LOG_NOTIFY, "article refreshed : ^3%d:^4%s", wBodyID, pBody->pModule->szName);
    else
        SMLog(SM_LOG_FATAL, "article refresh failed!!!! : ^3%d:^4%s", wBodyID,
              pBody->pModule->szName);
}

// 0x10011EE0: {BYTE result, DWORD count when 1}.
void CServerControlWindow::OnRefreshFranchiseIPAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult != SC_RESULT_OK)
    {
        SMLog(SM_LOG_FATAL, "franchise ip data refreshed failed!!");
        return;
    }
    DWORD dwCount;
    *pMsg >> dwCount;
    SMLog(SM_LOG_NOTIFY, "franchise ip data refreshed success: ^4%d^0", dwCount);
}

// 0x10011F60: {BYTE 2} or {BYTE result, WORD shard, BYTE 0, string name} /
// {..., BYTE 1, WORD max user}.
void CServerControlWindow::OnChangeShardDataAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult == SC_RESULT_FAIL)
    {
        SMLog(SM_LOG_FATAL, "change shard data failed !!!!");
        return;
    }
    WORD wShardID;
    BYTE byChange;
    *pMsg >> wShardID;
    *pMsg >> byChange;
    CERT_SHARD* pShard = g_pSMArch->FindShard(wShardID);
    if (!pShard)
    {
        pMsg->SkipRemaining();
        SMLog(SM_LOG_FATAL, "change shard data changed .. but invalid shard id (");
        return;
    }
    if (byChange)
    {
        WORD wMaxUser;
        *pMsg >> wMaxUser;
        SMLog(SM_LOG_NOTIFY, "shard [^2%s^0] max user changed : ^4%d^0 -> ^2%d",
              pShard->szName, pShard->w548, wMaxUser);
        pShard->w548 = wMaxUser;
    }
    else
    {
        std::string strName;
        *pMsg >> strName;
        SMLog(SM_LOG_NOTIFY, "shard [^2%s^0] name changed : ^4%s^0 -> ^2%s",
              pShard->szName, pShard->szName, strName.c_str());
        strcpy_s(pShard->szName, 32, strName.c_str());
        m_ArchView.RefreshShardTitles();
    }
}

// 0x10012170: {BYTE 2} or {BYTE result, (BYTE 1, WORD shard, BYTE type)..., BYTE 0}.
void CServerControlWindow::OnQueryShardServiceAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult == SC_RESULT_FAIL)
    {
        SMLog(SM_LOG_FATAL, "query shard service type failed...");
        return;
    }
    BYTE byMore;
    *pMsg >> byMore;
    while (byMore)
    {
        WORD wShardID;
        BYTE byType;
        *pMsg >> wShardID;
        *pMsg >> byType;
        *pMsg >> byMore;
        g_pSMArch->SetShardServiceType(wShardID, byType);
    }
    m_ArchView.Redraw(RDW_INVALIDATE);
}

// 0x100123F0: {BYTE 2} or {BYTE result, WORD shard, BYTE type}.
void CServerControlWindow::OnSetShardServiceAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult == SC_RESULT_FAIL)
    {
        SMLog(SM_LOG_FATAL, "change shard service type failed...");
        return;
    }
    WORD wShardID;
    BYTE byType;
    *pMsg >> wShardID;
    *pMsg >> byType;
    // An unknown shard shows an empty name (the binary reads NULL + 4).
    CERT_SHARD* pShard = g_pSMArch->FindShard(wShardID);
    SMLog(SM_LOG_NOTIFY, "change shard service type success : %s",
          pShard ? pShard->szName : "");
    g_pSMArch->SetShardServiceType(wShardID, byType);
    m_ArchView.Redraw(RDW_INVALIDATE);
}

// 0x100124D0 (0x8014 of the shard manager): {DWORD result, WORD shard, DWORD command,
// DWORD count, DWORD JID...}.
void CServerControlWindow::OnSuspectedUserAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    DWORD dwResult;
    WORD wShardID;
    DWORD dwCommand;
    DWORD dwCount;
    *pMsg >> dwResult;
    *pMsg >> wShardID;
    *pMsg >> dwCommand;
    *pMsg >> dwCount;
    CERT_SHARD* pShard = g_pSMArch->FindShard(wShardID);
    if (!pShard)
    {
        SMLog(SM_LOG_FATAL, "Not found [ %d ]Shard!!", wShardID);
        return;
    }
    if (dwResult == SC_RESULT_FAIL)
    {
        SMLog(SM_LOG_FATAL, "Failed to Investigate suspect user!! [ %d ]%s Command[ %d ]",
              wShardID, pShard->szName, dwCommand);
        return;
    }
    std::string strCommand;
    switch (dwCommand)
    {
    case SC_SUSPECTED_USER_REGISTER:
        strCommand.assign("Register", 8);
        break;
    case SC_SUSPECTED_USER_UNREGISTER:
        strCommand.assign("Unregister", 10);
        break;
    case SC_SUSPECTED_USER_SHOW:
        strCommand.assign("Show Registered", 15);
        break;
    }
    std::string strList;
    for (DWORD i = 0; i < dwCount; ++i)
    {
        DWORD dwJID;
        *pMsg >> dwJID;
        char szJID[32];
        sprintf_s(szJID, sizeof(szJID), "%d", dwJID);
        strList.append(szJID, strlen(szJID));
        strList.append(", ", 2);
    }
    SMLog(SM_LOG_FATAL, "[ %d ]%s ==> %s suspect user count[ %d ] : %s", wShardID,
          pShard->szName, strCommand.c_str(), dwCount, strList.c_str());
}
