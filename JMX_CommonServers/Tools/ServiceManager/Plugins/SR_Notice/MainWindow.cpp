#include "MainWindow.h"

#include <string>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "SR_Notice.h"
#include "resource.h"

using namespace ServerFramework;

// 0x1000EFE0: the item data of the selected item of the combo box, 0 when none is selected.
static LPARAM ComboBox_GetCurSelData(HWND hCombo)
{
    LRESULT nItem = ComboBox_GetCurSel(hCombo);
    if (nItem == CB_ERR)
        return 0;
    return SendMessageA(hCombo, CB_GETITEMDATA, nItem, 0);
}

// 0x10001000
CMainWindow::CMainWindow()
{
    memset(m_aHandler, 0, sizeof(m_aHandler));
    m_aHandler[SR_NOTICE_OP_NOTICE_ACK] = &CMainWindow::OnNoticeAck;
}

// 0x100010A0
CMainWindow::~CMainWindow()
{
}

// 0x100010F0
bool CMainWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_SR_NOTICE, hParent))
        return false;
    InsertMsgHandler(WM_SIZE, &CMainWindow::OnSize);
    InsertCommandHandler(IDC_SEND, &CMainWindow::OnSend);
    m_hShard = GetItem(IDC_SHARD);

    CertShardList* pShardList = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShardList->begin(); it != pShardList->end(); ++it)
    {
        CERT_SHARD* pShard = *it;
        // The name goes through "%s" (the binary passes it as the format).
        ComboBox_AddStringFmtWithData(m_hShard, (LPARAM)pShard, "%s", pShard->szName);
    }
    ComboBox_AddStringFmtWithData(m_hShard, SR_NOTICE_ALL_SHARDS, "All");
    Show(SW_SHOW);
    Update();
    return true;
}

// 0x100011E0
bool CMainWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
    {
        PFN_SR_NOTICE_MSG_HANDLER pfnHandler = m_aHandler[pMsg->GetOpcode()];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(pMsg, NULL);
        return true;
    }
    if (pMassive)
    {
        PFN_SR_NOTICE_MSG_HANDLER pfnHandler = m_aHandler[pMassive->m_wOpcode];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(NULL, pMassive);
    }
    return true;
}

// 0x10001220
LRESULT CMainWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    return 0;
}

// Inlined twice in OnSend (0x10001230): 0x7203 {WORD shard manager body, WORD 0x4004, notice}
// when the shard manager is running.
void CMainWindow::SendNotice(CERT_SHARD* pShard, const char* pszNotice)
{
    SERVER_BODY* pManager = g_pSMArch->FindServerBody(pShard->wManagerID);
    if (!pManager)
    {
        SMLog(SM_LOG_WARNING, "invalid shard (there is no startup server)");
        return;
    }
    if (pManager->nState != SM_BODY_STATE_RUNNING)
    {
        SMLog(SM_LOG_WARNING, "shard startup server is not ^2operating");
        return;
    }
    CMsg* pMsg = g_pSMNet->AllocMsg(SR_NOTICE_OP_RELAY_REQ);
    WORD wOpcode = SR_NOTICE_OP_NOTICE_REQ;
    *pMsg << pShard->wManagerID;
    *pMsg << wOpcode;
    *pMsg << pszNotice;
    g_pSMNet->SendMsg(pMsg);
}

// 0x10001230: the notice to the chosen shard, or to every shard for "All".
LRESULT CMainWindow::OnSend(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    std::string strNotice = GetItemText(IDC_NOTICE_TEXT);
    LPARAM nShard = ComboBox_GetCurSelData(m_hShard);
    if (strNotice.size() == 0)
    {
        SMLog(SM_LOG_WARNING, "please type notice text");
        return 0;
    }
    if (!nShard)
    {
        SMLog(SM_LOG_WARNING, "please select shard");
        return 0;
    }
    if (strNotice.size() > SR_NOTICE_TEXT_MAX)
    {
        SMLog(SM_LOG_WARNING, "notice is too long : 200 byte limit");
        return 0;
    }
    SetItemText(IDC_NOTICE_TEXT, "");
    if (nShard == SR_NOTICE_ALL_SHARDS)
    {
        CertShardList* pShardList = g_pSMArch->GetShardList();
        for (CertShardList::iterator it = pShardList->begin(); it != pShardList->end(); ++it)
            SendNotice(*it, strNotice.c_str());
    }
    else
    {
        SendNotice((CERT_SHARD*)nShard, strNotice.c_str());
    }
    return 0;
}

// 0x10001570: {BYTE result, WORD shard, string notice if the result is 1}.
void CMainWindow::OnNoticeAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    std::string strNotice;
    BYTE byResult;
    WORD wShardID;
    *pMsg >> byResult;
    *pMsg >> wShardID;
    // An unknown shard shows an empty name (the binary dereferences the NULL shard).
    CERT_SHARD* pShard = g_pSMArch->FindShard(wShardID);
    const char* pszShard = pShard ? pShard->szName : "";
    if (byResult == SR_NOTICE_RESULT_OK)
    {
        *pMsg >> strNotice;
        SMLog(SM_LOG_NOTIFY, "successfully sent notice [%s] : %s",
              pszShard, strNotice.c_str());
    }
    else
    {
        SMLog(SM_LOG_NOTIFY, "failed to send notice [%s]", pszShard);
    }
}
