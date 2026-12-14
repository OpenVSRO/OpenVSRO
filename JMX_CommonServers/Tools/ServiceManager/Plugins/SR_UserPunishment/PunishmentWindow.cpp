#include "PunishmentWindow.h"

#include <commctrl.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "BSLib/Util/DateTimeUtil.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "PunishmentUtil.h"
#include "SR_UserPunishment.h"
#include "resource.h"

using namespace ServerFramework;

// The log columns.
enum
{
    PN_COLUMN_STATUS,
    PN_COLUMN_SERIAL_NO,
    PN_COLUMN_TYPE,
    PN_COLUMN_EXECUTOR,
    PN_COLUMN_SHARD,
    PN_COLUMN_CHAR_NAME,
    PN_COLUMN_CHAR_INFO,
    PN_COLUMN_GUIDE,
    PN_COLUMN_DESCRIPTION,
    PN_COLUMN_RAISE_TIME,
    PN_COLUMN_BLOCK_START_TIME,
    PN_COLUMN_BLOCK_END_TIME,
    PN_COLUMN_PUNISH_TIME,
};

// The timer of the executor and the sentence time.
enum
{
    PN_TIMER_ID         = 0x100,
    PN_TIMER_ELAPSE     = 1000,
};

// The error byte of a failed punishment job (1..4) and the job names, as one table of texts
// (0x10006310): the job is the index, the error the index - 1 of the error texts.
static const char* const s_aszJobText[] =
{
    "register",
    "update",
    "db error",
    "user already blocked",
    "invalid serialno",
    "invalid job",
};

// The name of a shard of the architecture (CERT_SHARD +4).
static const char* ShardName(CERT_SHARD* pShard)
{
    return (const char*)pShard + 4;
}

// The SYSTEMTIME of a date and a time picker as a TIMESTAMP_STRUCT (inlined in the original).
static void GetPickerTimestamp(HWND hDlg, int nDateID, int nTimeID, TIMESTAMP_STRUCT* pTime)
{
    SYSTEMTIME st;
    SystemTime_ToTimestamp(pTime, Dlg_GetDateTimeFromPickers(hDlg, nDateID, nTimeID, &st));
}

// 0x10003DB0
CPunishmentWindow::CPunishmentWindow()
{
    memset(m_aHandler, 0, sizeof(m_aHandler));
    m_aHandler[UP_OP_QUERY_PUNISHMENT_ACK] = &CPunishmentWindow::OnQueryPunishmentAck;
    m_aHandler[UP_OP_PUNISHMENT_JOB_ACK] = &CPunishmentWindow::OnPunishmentJobAck;
    m_bNew = 0;
}

// 0x10003EB0: the rows are not freed.
CPunishmentWindow::~CPunishmentWindow()
{
}

// 0x10003F70
bool CPunishmentWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_PUNISHMENT, hParent))
        return false;
    InsertMsgHandler(WM_SIZE, &CPunishmentWindow::OnSize);
    InsertMsgHandler(WM_TIMER, &CPunishmentWindow::OnTimer);
    InsertMsgHandler(WM_NOTIFY, &CPunishmentWindow::OnNotify);
    InsertCommandHandler(IDC_QUERY, &CPunishmentWindow::OnQuery);
    InsertCommandHandler(IDC_PN_NEW, &CPunishmentWindow::OnNew);
    InsertCommandHandler(IDC_PN_REGISTER, &CPunishmentWindow::OnRegister);
    InsertCommandHandler(IDC_PN_UPDATE, &CPunishmentWindow::OnUpdate);
    InsertCommandHandler(IDC_PN_SET_DURATION, &CPunishmentWindow::OnSetDuration);
    InsertCommandHandler(IDC_PN_SET_INFINITE, &CPunishmentWindow::OnSetInfiniteDuration);
    InsertCommandHandler(IDC_PN_SEND_EMAIL, &CPunishmentWindow::OnSendMail);
    InsertCommandHandlerWithCode(this, IDC_PN_TEMPLATE, CBN_SELCHANGE,
                                 static_cast<PFN_WINDOW_HANDLER>(
                                     &CPunishmentWindow::OnTemplateChange));
    SetTimer(m_hWnd, PN_TIMER_ID, PN_TIMER_ELAPSE, NULL);
    m_hType = GetItem(IDC_PN_TYPE);
    m_hShard = GetItem(IDC_PN_SHARD);
    m_hLog = GetItem(IDC_PN_LOG);
    m_hMailTemplate = GetItem(IDC_PN_MAIL_TEMPLATE);
    SendMessageA(m_hLog, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    ListView_InsertColumnA_2(m_hLog, PN_COLUMN_STATUS, "Status", 150, 0);
    ListView_InsertColumnA_2(m_hLog, PN_COLUMN_SERIAL_NO, "SerialNo", 60, 0);
    ListView_InsertColumnA_2(m_hLog, PN_COLUMN_TYPE, "Type", 100, 0);
    ListView_InsertColumnA_2(m_hLog, PN_COLUMN_EXECUTOR, "Executor", 50, 0);
    ListView_InsertColumnA_2(m_hLog, PN_COLUMN_SHARD, "Shard", 30, 0);
    ListView_InsertColumnA_2(m_hLog, PN_COLUMN_CHAR_NAME, "CharName", 50, 0);
    ListView_InsertColumnA_2(m_hLog, PN_COLUMN_CHAR_INFO, "CharInfo", 100, 0);
    ListView_InsertColumnA_2(m_hLog, PN_COLUMN_GUIDE, "Guide", 250, 0);
    ListView_InsertColumnA_2(m_hLog, PN_COLUMN_DESCRIPTION, "Description", 150, 0);
    ListView_InsertColumnA_2(m_hLog, PN_COLUMN_RAISE_TIME, "RaiseTime", 150, 0);
    ListView_InsertColumnA_2(m_hLog, PN_COLUMN_BLOCK_START_TIME, "BlockStartTime", 150, 0);
    ListView_InsertColumnA_2(m_hLog, PN_COLUMN_BLOCK_END_TIME, "BlockEndTime", 150, 0);
    ListView_InsertColumnA_2(m_hLog, PN_COLUMN_PUNISH_TIME, "PunishTime", 150, 0);

    CertShardList* pShardList = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShardList->begin(); it != pShardList->end(); ++it)
    {
        // The name goes through "%s" (the binary passes it as the format).
        ComboBox_AddStringFmtWithData(m_hShard, (LPARAM)*it, "%s", ShardName(*it));
    }
    for (BYTE byType = PUNISHMENT_TYPE_BLOCK_LOGIN; byType <= PUNISHMENT_TYPE_COUNT; ++byType)
        ComboBox_AddStringFmtWithData(m_hType, byType, Punishment_GetTypeName(byType));

    AddAnchor(m_hLog, 0xF);
    ClearPunishments();
    SetState(UP_STATE_INITIAL);
    m_Mail.Load(m_hWnd);
    for (UPMailTemplateList::iterator it = m_Mail.m_listTemplate.begin();
         it != m_Mail.m_listTemplate.end(); ++it)
    {
        ComboBox_AddStringFmtWithData(m_hMailTemplate, (LPARAM)*it, "%s",
                                      (*it)->strName.c_str());
    }
    return true;
}

// 0x10004340
bool CPunishmentWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
    {
        PFN_UP_PUNISHMENT_HANDLER pfnHandler = m_aHandler[pMsg->GetOpcode()];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(pMsg, pMassive);
        return true;
    }
    if (pMassive)
    {
        PFN_UP_PUNISHMENT_HANDLER pfnHandler = m_aHandler[pMassive->m_wOpcode];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(NULL, pMassive);
    }
    return true;
}

// 0x10004390
LRESULT CPunishmentWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LayoutAnchors();
    return 0;
}

// 0x100043A0: the account and its punishments (0x7407).
LRESULT CPunishmentWindow::OnQuery(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    std::string strUserID = GetItemText(IDC_PN_USER_ID);
    if (strUserID.size() == 0)
    {
        SMLog(SM_LOG_WARNING, "please type user id");
        return 0;
    }
    if (strUserID.size() > UP_USER_ID_MAX)
    {
        SMLog(SM_LOG_WARNING, "user id is under 128 bytes");
        return 0;
    }
    ClearPunishments();
    m_strUserID.assign(strUserID, 0, std::string::npos);
    CMsg* pMsg = g_pSMNet->AllocMsg(UP_OP_QUERY_PUNISHMENT_REQ);
    *pMsg << strUserID.c_str();
    g_pSMNet->SendMsg(pMsg);
    SetState(UP_STATE_QUERYING);
    return 0;
}

// 0x10004510
void CPunishmentWindow::OnQueryPunishmentAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    BYTE byResult;
    pMassive->Read(&byResult, 1);
    if (byResult != 1)
    {
        SMLog(SM_LOG_WARNING, "query punishment failed..");
        SetState(UP_STATE_QUERY_FAILED);
        return;
    }
    DWORD dwUserJID;
    pMassive->Read(&dwUserJID, 4);
    if (dwUserJID == 0xFFFFFFFF)
    {
        SMLog(SM_LOG_WARNING, "cannot find user");
        SetItemText(IDC_PN_USER_JID, "");
        SetState(UP_STATE_QUERY_FAILED);
        return;
    }
    std::string strName;
    std::string strTelP;
    std::string strTel;
    std::string strMobile;
    std::string strEmail;
    ReadMassiveString(pMassive, strName);
    ReadMassiveString(pMassive, strTelP);
    ReadMassiveString(pMassive, strTel);
    ReadMassiveString(pMassive, strMobile);
    ReadMassiveString(pMassive, strEmail);
    SetItemInt(IDC_PN_USER_JID, dwUserJID, true);
    SetItemText(IDC_PN_NAME, strName.c_str());
    SetItemText(IDC_PN_TELP, strTelP.c_str());
    SetItemText(IDC_PN_TEL, strTel.c_str());
    SetItemText(IDC_PN_MOBILE, strMobile.c_str());
    SetItemText(IDC_PN_EMAIL, strEmail.c_str());
    SetState(UP_STATE_QUERY_OK);
    m_dw400B0 = 0;

    BYTE byMore;
    pMassive->Read(&byMore, 1);
    while (byMore)
    {
        UP_PUNISHMENT_ROW* pRow = (UP_PUNISHMENT_ROW*)operator new(sizeof(UP_PUNISHMENT_ROW));
        pMassive->Read(pRow, sizeof(UP_PUNISHMENT_ROW));
        pMassive->Read(&byMore, 1);
        m_listRow.push_back(pRow);

        int nItem = (int)ListView_AppendItemText(m_hLog, pRow->szExecutor, (LPARAM)pRow);
        const char* pszStatus;
        switch (pRow->byStatus)
        {
        case UP_PUNISHMENT_EXECUTING:
            pszStatus = "executing";
            break;
        case UP_PUNISHMENT_DELETED_FOR_UPDATE:
            pszStatus = "deleted for update";
            break;
        case UP_PUNISHMENT_UPDATED:
            pszStatus = "updated";
            break;
        case UP_PUNISHMENT_EXPIRED:
            pszStatus = "expired";
            break;
        default:
            pszStatus = "invalid status!!! [%d]";
            break;
        }
        ListView_SetItemTextF(m_hLog, nItem, PN_COLUMN_STATUS, pszStatus, pRow->byStatus);
        ListView_SetItemTextF(m_hLog, nItem, PN_COLUMN_SERIAL_NO, "%d", pRow->dwSerialNo);
        // The texts go through "%s" (the binary passes them as the format).
        ListView_SetItemTextF(m_hLog, nItem, PN_COLUMN_TYPE, "%s",
                              Punishment_GetTypeName(pRow->byType));
        ListView_SetItemTextF(m_hLog, nItem, PN_COLUMN_EXECUTOR, "%s", pRow->szExecutor);
        CERT_SHARD* pShard = g_pSMArch->FindShard(pRow->wShardID);
        if (pShard)
            ListView_SetItemTextF(m_hLog, nItem, PN_COLUMN_SHARD, "%s", ShardName(pShard));
        ListView_SetItemTextF(m_hLog, nItem, PN_COLUMN_CHAR_NAME, "%s", pRow->szCharName);
        ListView_SetItemTextF(m_hLog, nItem, PN_COLUMN_CHAR_INFO, "%s", pRow->szCharInfo);
        ListView_SetItemTextF(m_hLog, nItem, PN_COLUMN_GUIDE, "%s", pRow->szGuide);
        ListView_SetItemTextF(m_hLog, nItem, PN_COLUMN_DESCRIPTION, "%s", pRow->szDescription);
        ListView_SetItemTextF(m_hLog, nItem, PN_COLUMN_RAISE_TIME,
                              Timestamp_Format(&pRow->RaiseTime).c_str());
        ListView_SetItemTextF(m_hLog, nItem, PN_COLUMN_BLOCK_START_TIME,
                              Timestamp_Format(&pRow->BlockStartTime).c_str());
        ListView_SetItemTextF(m_hLog, nItem, PN_COLUMN_BLOCK_END_TIME,
                              Timestamp_Format(&pRow->BlockEndTime).c_str());
        ListView_SetItemTextF(m_hLog, nItem, PN_COLUMN_PUNISH_TIME,
                              Timestamp_Format(&pRow->PunishTime).c_str());
    }
}

// 0x10004CC0
void CPunishmentWindow::ClearPunishments()
{
    m_strUserID.erase();
    m_dw400B0 = 0;
    for (UPPunishmentRowList::iterator it = m_listRow.begin(); it != m_listRow.end(); ++it)
        operator delete(*it);
    m_listRow.clear();
    SendMessageA(m_hLog, LVM_DELETEALLITEMS, 0, 0);
    SetItemText(IDC_PN_USER_JID, "");
    ClearFields();
}

// 0x10004DA0: the type and the shard go back to their first item; begin and end are now.
void CPunishmentWindow::ClearFields()
{
    SetItemText(IDC_PN_SERIAL_NO, "");
    SetItemText(IDC_PN_EXECUTOR, "");
    ComboBox_SetCurSel(m_hShard, 0);
    ComboBox_SetCurSel(m_hType, 0);
    SetItemText(IDC_PN_CHAR_NAME, "");
    SetItemText(IDC_PN_CHAR_INFO, "");
    SetItemText(IDC_PN_POSITION, "");
    SetItemText(IDC_PN_GUIDE, "");
    SetItemText(IDC_PN_DESCRIPTION, "");
    SetItemText(IDC_PN_NAME, "");
    SetItemText(IDC_PN_TELP, "");
    SetItemText(IDC_PN_TEL, "");
    SetItemText(IDC_PN_MOBILE, "");
    SetItemText(IDC_PN_EMAIL, "");
    SetItemInt(IDC_PN_DAYS, 0, true);
    SetItemInt(IDC_PN_HOURS, 0, true);
    OnSetDuration(0, 0);
}

// 0x10004ED0
void CPunishmentWindow::ShowPunishment(const UP_PUNISHMENT_ROW* pRow)
{
    SYSTEMTIME st;
    SetItemInt(IDC_PN_SERIAL_NO, pRow->dwSerialNo, true);
    SetItemText(IDC_PN_EXECUTOR, pRow->szExecutor);
    Dlg_SetDateTimePickers(m_hWnd, IDC_PN_PUNISH_DATE, IDC_PN_PUNISH_TIME,
                           Timestamp_ToSystemTime(&st, &pRow->PunishTime));
    Dlg_SetDateTimePickers(m_hWnd, IDC_PN_BEGIN_DATE, IDC_PN_BEGIN_TIME,
                           Timestamp_ToSystemTime(&st, &pRow->BlockStartTime));
    Dlg_SetDateTimePickers(m_hWnd, IDC_PN_END_DATE, IDC_PN_END_TIME,
                           Timestamp_ToSystemTime(&st, &pRow->BlockEndTime));
    ComboBox_SelectStringExact(m_hType, Punishment_GetTypeName(pRow->byType));
    CERT_SHARD* pShard = g_pSMArch->FindShard(pRow->wShardID);
    if (pShard)
        ComboBox_SelectStringExact(m_hShard, ShardName(pShard));
    else
        ComboBox_SetCurSel(m_hShard, -1);
    SetItemText(IDC_PN_CHAR_NAME, pRow->szCharName);
    SetItemText(IDC_PN_CHAR_INFO, pRow->szCharInfo);
    SetItemText(IDC_PN_POSITION, pRow->szPosInfo);
    SetItemText(IDC_PN_GUIDE, pRow->szGuide);
    SetItemText(IDC_PN_DESCRIPTION, pRow->szDescription);
    Dlg_SetDateTimePickers(m_hWnd, IDC_PN_RAISE_DATE, IDC_PN_RAISE_TIME,
                           Timestamp_ToSystemTime(&st, &pRow->RaiseTime));
}

// 0x10005200
void CPunishmentWindow::SetState(int nState)
{
    BOOL bNew = FALSE;
    BOOL bRegister = FALSE;
    BOOL bUpdate = FALSE;
    BOOL bMailTemplate = FALSE;
    BOOL bSendMail = FALSE;
    BOOL bFields = FALSE;
    if (nState == UP_STATE_NEW)
        bRegister = TRUE;
    else
        bUpdate = nState == UP_STATE_EDIT;
    switch (nState)
    {
    case UP_STATE_NEW:
    case UP_STATE_EDIT:
        bFields = TRUE;
        // no break
    case UP_STATE_QUERY_OK:
    case UP_STATE_REGISTERED:
    case UP_STATE_REGISTER_FAILED:
    case UP_STATE_UPDATED:
    case UP_STATE_UPDATE_FAILED:
    case UP_STATE_VIEW:
    case UP_STATE_NO_ROW:
        bNew = TRUE;
        bMailTemplate = TRUE;
        bSendMail = TRUE;
        break;
    }
    EnableItem(IDC_PN_NEW, bNew != FALSE);
    EnableItem(IDC_PN_REGISTER, bRegister != FALSE);
    EnableItem(IDC_PN_UPDATE, bUpdate != FALSE);
    EnableItem(IDC_PN_MAIL_TEMPLATE, bMailTemplate != FALSE);
    EnableItem(IDC_PN_SEND_EMAIL, bSendMail != FALSE);
    EnableFields(bFields);
    EnableItem(IDC_PN_TEMPLATE, bRegister != FALSE);
}

// 0x10005300
void CPunishmentWindow::EnableFields(BOOL bEnable)
{
    bool b = bEnable != FALSE;
    EnableItem(IDC_PN_EXECUTOR, b);
    EnableItem(IDC_PN_TYPE, b);
    EnableItem(IDC_PN_SHARD, b);
    EnableItem(IDC_PN_CHAR_NAME, b);
    EnableItem(IDC_PN_CHAR_INFO, b);
    EnableItem(IDC_PN_POSITION, b);
    EnableItem(IDC_PN_GUIDE, b);
    EnableItem(IDC_PN_DESCRIPTION, b);
    EnableItem(IDC_PN_PUNISH_DATE, b);
    EnableItem(IDC_PN_PUNISH_TIME, b);
    EnableItem(IDC_PN_BEGIN_DATE, b);
    EnableItem(IDC_PN_BEGIN_TIME, b);
    EnableItem(IDC_PN_END_DATE, b);
    EnableItem(IDC_PN_END_TIME, b);
    EnableItem(IDC_PN_RAISE_DATE, b);
    EnableItem(IDC_PN_RAISE_TIME, b);
    EnableItem(IDC_PN_DAYS, b);
    EnableItem(IDC_PN_HOURS, b);
    EnableItem(IDC_PN_SET_DURATION, b);
    EnableItem(IDC_PN_SET_INFINITE, b);
}

// 0x10005440: empty fields for a new punishment, no type selected.
LRESULT CPunishmentWindow::OnNew(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    ClearFields();
    m_bNew = 1;
    ComboBox_SetCurSel(GetItem(IDC_PN_TYPE), -1);
    SetState(UP_STATE_NEW);
    return 0;
}

void CPunishmentWindow::SendPunishmentJob(BYTE byJob, DWORD dwSerialNo, DWORD dwUserJID,
                                          BYTE byType, CERT_SHARD* pShard)
{
    std::string strExecutor = GetItemText(IDC_PN_EXECUTOR);
    std::string strCharName = GetItemText(IDC_PN_CHAR_NAME);
    std::string strCharInfo = GetItemText(IDC_PN_CHAR_INFO);
    std::string strPosition = GetItemText(IDC_PN_POSITION);
    std::string strGuide = GetItemText(IDC_PN_GUIDE);
    std::string strDescription = GetItemText(IDC_PN_DESCRIPTION);
    TIMESTAMP_STRUCT timePunish;
    TIMESTAMP_STRUCT timeBegin;
    TIMESTAMP_STRUCT timeEnd;
    TIMESTAMP_STRUCT timeRaise;
    GetPickerTimestamp(m_hWnd, IDC_PN_PUNISH_DATE, IDC_PN_PUNISH_TIME, &timePunish);
    GetPickerTimestamp(m_hWnd, IDC_PN_BEGIN_DATE, IDC_PN_BEGIN_TIME, &timeBegin);
    GetPickerTimestamp(m_hWnd, IDC_PN_END_DATE, IDC_PN_END_TIME, &timeEnd);
    GetPickerTimestamp(m_hWnd, IDC_PN_RAISE_DATE, IDC_PN_RAISE_TIME, &timeRaise);

    CMassiveMsg* pMassive = CMassiveMsg::Alloc(MASSIVE_MODE_WRITE);
    pMassive->SetOpcode(UP_OP_PUNISHMENT_JOB_REQ);
    pMassive->Write(&byJob, 1);
    pMassive->Write(&dwSerialNo, 4);
    pMassive->Write(&dwUserJID, 4);
    pMassive->Write(&byType, 1);
    pMassive->WriteString(strExecutor.c_str());
    // The shard ID is the first WORD of CERT_SHARD.
    pMassive->Write(pShard, 2);
    pMassive->WriteString(strCharName.c_str());
    pMassive->WriteString(strCharInfo.c_str());
    pMassive->WriteString(strPosition.c_str());
    pMassive->WriteString(strGuide.c_str());
    pMassive->WriteString(strDescription.c_str());
    pMassive->Write(&timePunish, sizeof(timePunish));
    pMassive->Write(&timeBegin, sizeof(timeBegin));
    pMassive->Write(&timeEnd, sizeof(timeEnd));
    pMassive->Write(&timeRaise, sizeof(timeRaise));
    pMassive->SendTo(g_pSMNet->GetDivisionManagerSessionID(), FALSE);
}

// 0x10005480: a new punishment of the account (0x7408 job 0), after "New".
LRESULT CPunishmentWindow::OnRegister(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    if (!m_bNew)
    {
        SMLog(SM_LOG_NOTIFY, "cannot register punishment");
        return 0;
    }
    if (ComboBox_GetCurSel(GetItem(IDC_PN_TYPE)) < 0)
    {
        MessageBoxA(NULL, "Select Punishment Type", "notify", MB_ICONWARNING);
        return 0;
    }
    if (MessageBoxA(NULL, "are you sure?", "warnning", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return 0;
    DWORD dwSerialNo = GetItemInt(IDC_PN_SERIAL_NO, true);
    DWORD dwUserJID = GetItemInt(IDC_PN_USER_JID, true);
    BYTE byType = (BYTE)ComboBox_GetCurSelData(m_hType);
    CERT_SHARD* pShard = (CERT_SHARD*)ComboBox_GetCurSelData(m_hShard);
    if (!dwUserJID)
        SMLog(SM_LOG_WARNING, "user jid is 0");
    // Any serial number other than 0 (the original refuses only 1).
    else if (dwSerialNo != 0)
        SMLog(SM_LOG_WARNING, "SerialNo is not 0");
    else if (!byType)
        SMLog(SM_LOG_WARNING, "please select punishment type");
    else if (!pShard)
        SMLog(SM_LOG_WARNING, "please select shard");
    else
    {
        SendPunishmentJob(UP_PUNISHMENT_JOB_REGISTER, dwSerialNo, dwUserJID, byType, pShard);
        SetState(UP_STATE_REGISTERING);
    }
    return 0;
}

// 0x10005AE0: the selected punishment with the fields (0x7408 job 1).
LRESULT CPunishmentWindow::OnUpdate(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    if (MessageBoxA(NULL, "are you sure?", "warnning", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return 0;
    DWORD dwSerialNo = GetItemInt(IDC_PN_SERIAL_NO, true);
    DWORD dwUserJID = GetItemInt(IDC_PN_USER_JID, true);
    BYTE byType = (BYTE)ComboBox_GetCurSelData(m_hType);
    CERT_SHARD* pShard = (CERT_SHARD*)ComboBox_GetCurSelData(m_hShard);
    if (!dwUserJID)
        SMLog(SM_LOG_WARNING, "user jid is 0");
    else if (!dwSerialNo)
        SMLog(SM_LOG_WARNING, "SerialNo is 0");
    else if (!byType)
        SMLog(SM_LOG_WARNING, "please select punishment type");
    else if (!pShard)
        SMLog(SM_LOG_WARNING, "please select shard");
    else
    {
        SendPunishmentJob(UP_PUNISHMENT_JOB_UPDATE, dwSerialNo, dwUserJID, byType, pShard);
        SetState(UP_STATE_UPDATING);
    }
    return 0;
}

// 0x100062C0: the executor is the logged-in user, the sentence time now.
LRESULT CPunishmentWindow::OnTimer(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    SetItemText(IDC_PN_EXECUTOR, g_pSMSetting->szUserID);
    SYSTEMTIME st;
    GetLocalTime(&st);
    Dlg_SetDateTimePickers(m_hWnd, IDC_PN_PUNISH_DATE, IDC_PN_PUNISH_TIME, &st);
    return 0;
}

// 0x10006310
void CPunishmentWindow::OnPunishmentJobAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    BYTE byResult;
    BYTE byJob;
    *pMsg >> byResult;
    *pMsg >> byJob;
    if (byResult == 1)
    {
        if (byJob == UP_PUNISHMENT_JOB_REGISTER)
        {
            SMLog(SM_LOG_NOTIFY, "successfully punishment registered");
            SetState(UP_STATE_REGISTERED);
        }
        else if (byJob == UP_PUNISHMENT_JOB_UPDATE)
        {
            SetState(UP_STATE_UPDATED);
            SMLog(SM_LOG_NOTIFY, "successfully punishment updated");
        }
        else
        {
            SetState(UP_STATE_INVALID_JOB);
        }
        ClearFields();
        return;
    }
    BYTE byError;
    *pMsg >> byError;
    // A job or an error outside the table shows an empty text (the binary reads past it).
    const size_t nTexts = sizeof(s_aszJobText) / sizeof(s_aszJobText[0]);
    SMLog(SM_LOG_NOTIFY, "punishment job[^2%s^0] is failed : ^2%s",
          byJob < nTexts ? s_aszJobText[byJob] : "",
          1 + (size_t)byError < nTexts ? s_aszJobText[1 + byError] : "");
    if (byJob == UP_PUNISHMENT_JOB_REGISTER)
        SetState(UP_STATE_REGISTER_FAILED);
    else if (byJob == UP_PUNISHMENT_JOB_UPDATE)
        SetState(UP_STATE_UPDATE_FAILED);
    else
        SetState(UP_STATE_INVALID_JOB);
    ClearFields();
}

// 0x100064B0
LRESULT CPunishmentWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    if (wParam == IDC_PN_LOG && ((NMHDR*)lParam)->code == LVN_ITEMCHANGED)
        OnSelectPunishment();
    return 0;
}

// 0x100064E0
int CPunishmentWindow::OnSelectPunishment()
{
    int nItem = (int)ListView_GetFirstSelectedItem(m_hLog);
    UP_PUNISHMENT_ROW* pRow = (UP_PUNISHMENT_ROW*)ListView_GetItemParam(m_hLog, nItem);
    if (!pRow)
    {
        SetState(UP_STATE_NO_ROW);
        return 9;
    }
    ShowPunishment(pRow);
    if (pRow->byStatus == UP_PUNISHMENT_EXECUTING || pRow->byStatus == UP_PUNISHMENT_UPDATED)
        SetState(UP_STATE_EDIT);
    else
        SetState(UP_STATE_VIEW);
    return 0;
}

// 0x10006550: begin now, end after the days and hours of the fields.
LRESULT CPunishmentWindow::OnSetDuration(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    int nDays = (int)GetItemInt(IDC_PN_DAYS, true);
    int nHours = (int)GetItemInt(IDC_PN_HOURS, true);
    CDateTime dt = CDateTime::GetCurrent();
    CTimeSpan span(nDays, nHours, 0, 0);
    SYSTEMTIME stBegin;
    SYSTEMTIME stEnd;
    dt.GetAsSystemTime(stBegin);
    dt += span;
    dt.GetAsSystemTime(stEnd);
    Dlg_SetDateTimePickers(m_hWnd, IDC_PN_BEGIN_DATE, IDC_PN_BEGIN_TIME, &stBegin);
    Dlg_SetDateTimePickers(m_hWnd, IDC_PN_END_DATE, IDC_PN_END_TIME, &stEnd);
    return 0;
}

// 0x10006610: begin now, end in a hundred years.
LRESULT CPunishmentWindow::OnSetInfiniteDuration(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    SYSTEMTIME stBegin;
    SYSTEMTIME stEnd;
    GetLocalTime(&stBegin);
    GetLocalTime(&stEnd);
    stEnd.wYear += 100;
    Dlg_SetDateTimePickers(m_hWnd, IDC_PN_BEGIN_DATE, IDC_PN_BEGIN_TIME, &stBegin);
    Dlg_SetDateTimePickers(m_hWnd, IDC_PN_END_DATE, IDC_PN_END_TIME, &stEnd);
    return 0;
}

// 0x10006680: the mail of the template to the account's address. The times are those of the
// last executing punishment of the log.
LRESULT CPunishmentWindow::OnSendMail(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    std::string strRecipient = GetItemText(IDC_PN_EMAIL);
    UP_MAIL_TEMPLATE* pTemplate = (UP_MAIL_TEMPLATE*)ComboBox_GetCurSelData(m_hMailTemplate);
    if (!pTemplate)
    {
        SMLog(SM_LOG_WARNING, "please select template");
        return 0;
    }
    std::string strBegin("[[NOT Blocked Currently]]");
    std::string strEnd("[[NOT Blocked Currently]]");
    if (m_listRow.size())
    {
        for (UPPunishmentRowList::reverse_iterator it = m_listRow.rbegin();
             it != m_listRow.rend(); ++it)
        {
            UP_PUNISHMENT_ROW* pRow = *it;
            if (pRow->byStatus == UP_PUNISHMENT_EXECUTING)
            {
                SYSTEMTIME st;
                strBegin.assign(Time_FormatLocalDateTime(
                                    Timestamp_ToSystemTime(&st, &pRow->BlockStartTime)),
                                0, std::string::npos);
                strEnd.assign(Time_FormatLocalDateTime(
                                  Timestamp_ToSystemTime(&st, &pRow->BlockEndTime)),
                              0, std::string::npos);
                break;
            }
        }
    }
    m_Mail.Send(pTemplate, m_strUserID.c_str(), strBegin.c_str(), strRecipient.c_str(),
                strEnd.c_str());
    return 0;
}

// 0x10006AD0: CBN_SELCHANGE of the hidden template combo box (never filled, its handle is never
// set): the template's guide, type and duration into the fields.
LRESULT CPunishmentWindow::OnTemplateChange(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    UP_PUNISH_TEMPLATE* pTemplate = (UP_PUNISH_TEMPLATE*)ComboBox_GetCurSelData(m_hTemplate);
    SetItemText(IDC_PN_GUIDE, pTemplate->strGuide.c_str());
    SYSTEMTIME stBegin;
    SYSTEMTIME stEnd;
    GetLocalTime(&stBegin);
    GetLocalTime(&stEnd);
    CDateTime dt = CDateTime::GetCurrent();
    // Not set for an unknown unit.
    CTimeSpan span;
    switch (pTemplate->dwUnit)
    {
    case UP_DURATION_MINUTE:
        span = CTimeSpan(0, 0, pTemplate->dwCount, 0);
        break;
    case UP_DURATION_HOUR:
        span = CTimeSpan(0, pTemplate->dwCount, 0, 0);
        break;
    case UP_DURATION_DAY:
        span = CTimeSpan(pTemplate->dwCount, 0, 0, 0);
        break;
    case UP_DURATION_MONTH:
        if (pTemplate->dwCount + stEnd.wMonth > 12)
        {
            ++stEnd.wYear;
            stEnd.wMonth = (WORD)(pTemplate->dwCount - 12 + stEnd.wMonth);
        }
        else
        {
            stEnd.wMonth = (WORD)(pTemplate->dwCount + stEnd.wMonth);
        }
        break;
    case UP_DURATION_YEAR:
        stEnd.wYear = (WORD)(stEnd.wYear + pTemplate->dwCount);
        break;
    }
    if (pTemplate->dwUnit != UP_DURATION_MONTH && pTemplate->dwUnit != UP_DURATION_YEAR)
    {
        dt.GetAsSystemTime(stBegin);
        dt += span;
        dt.GetAsSystemTime(stEnd);
    }
    Dlg_SetDateTimePickers(m_hWnd, IDC_PN_BEGIN_DATE, IDC_PN_BEGIN_TIME, &stBegin);
    Dlg_SetDateTimePickers(m_hWnd, IDC_PN_END_DATE, IDC_PN_END_TIME, &stEnd);
    // The original compares the type with "login1", "login2", "trade" and "chat" and drops the
    // results; the type text is then looked for among the type names, which it never matches.
    ComboBox_SelectStringExact(m_hType, pTemplate->strType.c_str());
    return 0;
}
