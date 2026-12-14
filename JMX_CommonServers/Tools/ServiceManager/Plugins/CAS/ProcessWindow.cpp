#include "ProcessWindow.h"

#include <string.h>
#include <string>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "ServerFramework/Win32PopupMenu.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "CAS.h"
#include "GMCallManager.h"
#include "resource.h"

using namespace ServerFramework;

// The controls of the dialog 101 whose IDs the other dialogs use for other controls.
enum
{
    IDC_PR_UPDATE_CATEGORY  = IDC_BEGIN_DATE,   // 1002 "Update Category"
    IDC_PR_ACTION           = IDC_BEGIN_TIME,   // 1003 combo box
    IDC_PR_CONFIRM          = IDC_END_DATE,     // 1004 "Confirm"
    IDC_PR_REPORTER         = IDC_CHAR_NAME,    // 1009
};

// The actions of "Confirm" (the item data of the action combo box).
enum
{
    PR_ACTION_COMPLETED     = 0,    // "Set Completed"
    PR_ACTION_UNABLE        = 1,    // "Set UnableToProcess", with the permission
    PR_ACTION_WAIT_LIST     = 2,    // "Move To Wait List"
};

// The list columns.
enum
{
    PR_COLUMN_SERIAL,
    PR_COLUMN_CATEGORY,
    PR_COLUMN_SHARD,
    PR_COLUMN_REPORTER,
    PR_COLUMN_ISSUED_TIME,
    PR_COLUMN_DELAY,
    PR_COLUMN_GM,
};

// The delay of the list grows every minute.
enum
{
    PR_TIMER_ID         = 0x100,
    PR_TIMER_ELAPSE     = 60000,
};

// The menu command of the list's popup menu.
enum
{
    PR_MENU_ITEM = 1,
};

// 0x1000CC30: the text into the field: at most cchMax - 1 characters, then the terminator (the
// binary copies cchMax characters and puts the terminator one byte after the field).
static void CopyItemText(char* pszDest, const std::string& strSrc, unsigned int cchMax)
{
    const char* pszSrc = strSrc.c_str();
    char* p = pszDest;
    while (*pszSrc && cchMax > 1)
    {
        --cchMax;
        *p++ = *pszSrc++;
    }
    *p = 0;
}

// 0x1000A5B0
CProcessWindow::CProcessWindow()
{
    m_dwSerial = 0;
    m_bListed = 0;
}

// 0x1000A6A0: the items are freed with the map.
CProcessWindow::~CProcessWindow()
{
}

// 0x1000A710
bool CProcessWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_PROCESS, pParent))
        return false;
    InsertMsgHandler(WM_SIZE, &CProcessWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CProcessWindow::OnNotify);
    InsertMsgHandler(WM_TIMER, &CProcessWindow::OnTimer);
    InsertCommandHandler(IDC_PR_REFRESH_WAIT_LIST, &CProcessWindow::OnRefreshWaitList);
    InsertCommandHandler(IDC_PR_UPDATE_CATEGORY, &CProcessWindow::OnUpdateCategory);
    InsertCommandHandler(IDC_PR_TALK_REPORTER, &CProcessWindow::OnTalkReporter);
    InsertCommandHandler(IDC_PR_TALK_TARGET, &CProcessWindow::OnTalkTarget);
    InsertCommandHandler(IDC_PR_CONFIRM, &CProcessWindow::OnConfirm);
    InsertCommandHandler(IDC_PR_REFRESH_STATUS, &CProcessWindow::OnRefreshStatus);
    m_hList = GetItem(IDC_PR_LIST);
    m_hCategory = GetItem(IDC_PR_CATEGORY);
    m_hAction = GetItem(IDC_PR_ACTION);
    for (BYTE byCategory = 0; byCategory <= 6; ++byCategory)
    {
        // The names have no "%": as format strings they are their own text.
        ComboBox_AddStringFmtWithData(m_hCategory, byCategory,
                                      CAS_GetCategoryName(byCategory).c_str());
    }
    ComboBox_AddStringFmtWithData(m_hAction, PR_ACTION_COMPLETED, "Set Completed");
    if (g_pSMArch->HasPermission("CAS_SetItemUnable"))
        ComboBox_AddStringFmtWithData(m_hAction, PR_ACTION_UNABLE, "Set UnableToProcess");
    ComboBox_AddStringFmtWithData(m_hAction, PR_ACTION_WAIT_LIST, "Move To Wait List");
    ListView_InsertColumnA_2(m_hList, PR_COLUMN_SERIAL, "Serial", 60, LVCFMT_CENTER);
    ListView_InsertColumnA_2(m_hList, PR_COLUMN_CATEGORY, "Category", 100, LVCFMT_CENTER);
    ListView_InsertColumnA_2(m_hList, PR_COLUMN_SHARD, "Shard", 80, LVCFMT_CENTER);
    ListView_InsertColumnA_2(m_hList, PR_COLUMN_REPORTER, "ReportChar", 90, LVCFMT_CENTER);
    ListView_InsertColumnA_2(m_hList, PR_COLUMN_ISSUED_TIME, "IssuedTime", 120, LVCFMT_CENTER);
    ListView_InsertColumnA_2(m_hList, PR_COLUMN_DELAY, "Delayed(Min)", 90, LVCFMT_CENTER);
    ListView_InsertColumnA_2(m_hList, PR_COLUMN_GM, "GM", 80, LVCFMT_CENTER);
    SendMessageA(m_hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    SetTimer(m_hWnd, PR_TIMER_ID, PR_TIMER_ELAPSE, NULL);
    return true;
}

// 0x1000B3C0
LRESULT CProcessWindow::ClearItems()
{
    m_mapItem.clear();
    return SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
}

// 0x1000AC20
void CProcessWindow::ClearForm()
{
    ComboBox_SetCurSel(m_hAction, -1);
    ComboBox_SetCurSel(m_hCategory, -1);
    SetItemText(IDC_SERIAL, "");
    SetItemText(IDC_PR_SHARD, "");
    SetItemText(IDC_MEMO, "");
    SetItemText(IDC_ANSWER, "");
    SetItemText(IDC_PR_REPORTER, "");
    SetItemText(IDC_PR_REPORTER_STATUS, "");
    SetItemText(IDC_PR_TARGET, "");
    SetItemText(IDC_PR_TARGET_STATUS, "");
    SetItemText(IDC_STATEMENT, "");
    SetItemText(IDC_CONVERSATION_LOG, "");
    EnableItem(IDC_MEMO, false);
    EnableItem(IDC_ANSWER, false);
    EnableItem(IDC_PR_TALK_REPORTER, false);
    EnableItem(IDC_PR_TALK_TARGET, false);
    EnableItem(IDC_PR_REFRESH_STATUS, false);
}

// 0x1000AD50
void CProcessWindow::EnableForm()
{
    EnableItem(IDC_PR_CATEGORY, true);
    EnableItem(IDC_MEMO, true);
    EnableItem(IDC_PR_ACTION, true);
    EnableItem(IDC_PR_UPDATE_CATEGORY, true);
    EnableItem(IDC_PR_TALK_REPORTER, true);
    EnableItem(IDC_PR_TALK_TARGET, true);
    EnableItem(IDC_ANSWER, true);
    EnableItem(IDC_PR_CONFIRM, true);
    EnableItem(IDC_PR_REFRESH_STATUS, true);
    EnableItem(IDC_MEMO, true);
    EnableItem(IDC_ANSWER, true);
}

// 0x1000AE10
void CProcessWindow::UpdateCount()
{
    SetItemInt(IDC_PR_REMAINED_COUNT, (UINT)m_mapItem.size(), true);
}

// 0x1000AE30: the row's item data is the serial (its high byte is the colour code of the cells
// but the column 1).
void CProcessWindow::AddRow(const CAS_ITEM* pItem)
{
    int nItem = (int)ListView_AppendItemText(m_hList, "", pItem->dwSerial);
    ListView_SetItemTextF(m_hList, nItem, PR_COLUMN_SERIAL, "%d", pItem->dwSerial);
    ListView_SetItemTextF(m_hList, nItem, PR_COLUMN_CATEGORY, "%s",
                          CAS_GetCategoryName(pItem->byCategory).c_str());
    ListView_SetItemTextF(m_hList, nItem, PR_COLUMN_SHARD, "%s",
                          CAS_GetShardName(pItem->wShardID).c_str());
    ListView_SetItemTextF(m_hList, nItem, PR_COLUMN_REPORTER, "%s", pItem->szReporter);
    ListView_SetItemTextF(m_hList, nItem, PR_COLUMN_ISSUED_TIME, "%s",
                          Timestamp_Format(&pItem->timeIssued).c_str());
    ListView_SetItemTextF(m_hList, nItem, PR_COLUMN_DELAY, "%s",
                          CAS_FormatDelayFromNow(&pItem->timeIssued).c_str());
    ListView_SetItemTextF(m_hList, nItem, PR_COLUMN_GM, "%s", pItem->szGM);
}

// 0x1000B0A0
LRESULT CProcessWindow::UpdateRow(const CAS_ITEM* pItem)
{
    LRESULT nItem = SendMessageA(m_hList, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_ALL);
    while (nItem != -1)
    {
        if ((DWORD)ListView_GetItemParam(m_hList, (int)nItem) == pItem->dwSerial)
        {
            int i = (int)nItem;
            ListView_SetItemTextF(m_hList, i, PR_COLUMN_SERIAL, "%d", pItem->dwSerial);
            ListView_SetItemTextF(m_hList, i, PR_COLUMN_CATEGORY, "%s",
                                  CAS_GetCategoryName(pItem->byCategory).c_str());
            ListView_SetItemTextF(m_hList, i, PR_COLUMN_SHARD, "%s",
                                  CAS_GetShardName(pItem->wShardID).c_str());
            ListView_SetItemTextF(m_hList, i, PR_COLUMN_REPORTER, "%s", pItem->szReporter);
            ListView_SetItemTextF(m_hList, i, PR_COLUMN_ISSUED_TIME, "%s",
                                  Timestamp_Format(&pItem->timeIssued).c_str());
            ListView_SetItemTextF(m_hList, i, PR_COLUMN_DELAY, "%s",
                                  CAS_FormatDelayFromNow(&pItem->timeIssued).c_str());
            return ListView_SetItemTextF(m_hList, i, PR_COLUMN_GM, "%s", pItem->szGM);
        }
        nItem = SendMessageA(m_hList, LVM_GETNEXTITEM, nItem, LVNI_ALL);
    }
    return nItem;
}

// 0x1000B340
LRESULT CProcessWindow::DeleteRow(const CAS_ITEM* pItem)
{
    LRESULT nItem = SendMessageA(m_hList, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_ALL);
    while (nItem != -1)
    {
        if ((DWORD)ListView_GetItemParam(m_hList, (int)nItem) == pItem->dwSerial)
            return SendMessageA(m_hList, LVM_DELETEITEM, nItem, 0);
        nItem = SendMessageA(m_hList, LVM_GETNEXTITEM, nItem, LVNI_ALL);
    }
    return nItem;
}

// 0x1000B410
LRESULT CProcessWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LayoutAnchors();
    return 0;
}

// 0x1000B420: every row's delay one minute more (whatever the timer).
LRESULT CProcessWindow::OnTimer(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LRESULT nItem = SendMessageA(m_hList, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_ALL);
    while (nItem != -1)
    {
        int nMinutes;
        std::string strDelay = CAS_StripColorCodes(
            ListView_GetItemTextString(m_hList, (int)nItem, PR_COLUMN_DELAY).c_str());
        if (StringToNumber(strDelay, &nMinutes))
        {
            ++nMinutes;
            const char* pszFormat;
            if (nMinutes < 60)
                pszFormat = "%d";
            else if (nMinutes < 120)
                pszFormat = "^1%d^0";
            else
                pszFormat = "^2%d^0";
            ListView_SetItemTextF(m_hList, (int)nItem, PR_COLUMN_DELAY, pszFormat, nMinutes);
        }
        nItem = SendMessageA(m_hList, LVM_GETNEXTITEM, nItem, LVNI_ALL);
    }
    return 0;
}

// 0x1000B5D0
LRESULT CProcessWindow::OnRefreshStatus(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    DWORD dwSerial;
    StringToNumber(GetItemText(IDC_SERIAL), &dwSerial);
    CasItemMap::iterator it = m_mapItem.find(dwSerial);
    if (it == m_mapItem.end())
    {
        SMLog(SM_LOG_FATAL, "Cannot Find CAS Data [ErrCode : ORS %d]", dwSerial);
        return 0;
    }
    QueryOnlineStatus(it->second.wShardID);
    return 0;
}

// 0x1000B6D0: 0x7413 {BYTE 0}.
LRESULT CProcessWindow::OnRefreshWaitList(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    m_mapItem.clear();
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    ClearForm();
    CMsg* pMsg = g_pSMNet->AllocMsg(CAS_OP_QUERY_WAIT_LIST_REQ);
    BYTE byZero = 0;
    *pMsg << byZero;
    g_pSMNet->SendMsg(pMsg);
    return 0;
}

// 0x1000B760: 0x3414 {BYTE 1, DWORD serial, BYTE category}.
LRESULT CProcessWindow::OnUpdateCategory(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    DWORD dwSerial;
    StringToNumber(GetItemText(IDC_SERIAL), &dwSerial);
    BYTE byCategory = (BYTE)ComboBox_GetCurSelData(m_hCategory);
    CMassiveMsg* pMassive = CMassiveMsg::Alloc(MASSIVE_MODE_WRITE);
    pMassive->SetOpcode(CAS_OP_UPDATE_ITEM_REQ);
    BYTE byUpdate = CAS_UPDATE_CATEGORY;
    pMassive->Write(&byUpdate, 1);
    pMassive->Write(&dwSerial, 4);
    pMassive->Write(&byCategory, 1);
    pMassive->SendTo(g_pSMNet->GetDivisionManagerSessionID(), FALSE);
    return 0;
}

// 0x1000B860 / 0x1000B960
LRESULT CProcessWindow::TalkTo(bool bTarget)
{
    CasItemMap::iterator it = m_mapItem.find(m_dwSerial);
    if (it == m_mapItem.end())
    {
        SMLog(SM_LOG_FATAL, bTarget ? "Cannot Find CAS Data [ErrCode : OTT %d]"
                                    : "Cannot Find CAS Data [ErrCode : OTR %d]", m_dwSerial);
        return 0;
    }
    const CAS_ITEM& item = it->second;
    CMsg* pMsg = g_pSMNet->AllocMsg(CAS_OP_RELAY_TO_BODY);
    WORD wManagerID = CAS_GetShardManagerID(item.wShardID);
    WORD wOpcode = CAS_OP_ONLINE_CHAR_JID_REQ;
    BYTE byFor = CAS_JID_FOR_PROCESS;
    *pMsg << wManagerID;
    *pMsg << wOpcode;
    *pMsg << byFor;
    *pMsg << (bTarget ? item.szTarget : item.szReporter);
    g_pSMNet->SendMsg(pMsg);
    return 0;
}

// 0x1000B860
LRESULT CProcessWindow::OnTalkReporter(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    return TalkTo(false);
}

// 0x1000B960
LRESULT CProcessWindow::OnTalkTarget(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    return TalkTo(true);
}

// 0x1000BA60: 0x3414 {5, serial, GM, memo, answer}, {4, serial, GM, memo} or {3, serial, GM,
// memo}.
LRESULT CProcessWindow::OnConfirm(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    DWORD dwSerial;
    StringToNumber(GetItemText(IDC_SERIAL), &dwSerial);
    CasItemMap::iterator it = m_mapItem.find(dwSerial);
    if (it == m_mapItem.end())
    {
        SMLog(SM_LOG_FATAL, "Cannot Find CAS Data [ErrCode : OC %d]", dwSerial);
        return 0;
    }
    const CAS_ITEM& item = it->second;
    CMassiveMsg* pMassive = CMassiveMsg::Alloc(MASSIVE_MODE_WRITE);
    pMassive->SetOpcode(CAS_OP_UPDATE_ITEM_REQ);
    BYTE byUpdate;
    switch (ComboBox_GetCurSelData(m_hAction))
    {
    case PR_ACTION_COMPLETED:
        {
            std::string strAnswer = GetItemText(IDC_ANSWER);
            if (strAnswer.size() == 0)
            {
                // The massive message is freed (the binary keeps it).
                SMLog(SM_LOG_WARNING, "You must fill answer to complete item!");
                pMassive->Free();
                return 0;
            }
            byUpdate = CAS_UPDATE_PROCESSED;
            std::string strMemo = GetItemText(IDC_MEMO);
            pMassive->Write(&byUpdate, 1);
            pMassive->Write(&dwSerial, 4);
            WriteMassiveString(pMassive, item.szGM);
            WriteMassiveStdString(pMassive, strMemo);
            WriteMassiveString(pMassive, strAnswer.c_str());
        }
        break;
    case PR_ACTION_UNABLE:
        {
            byUpdate = CAS_UPDATE_UNABLE;
            std::string strMemo = GetItemText(IDC_MEMO);
            pMassive->Write(&byUpdate, 1);
            pMassive->Write(&dwSerial, 4);
            WriteMassiveString(pMassive, item.szGM);
            WriteMassiveStdString(pMassive, strMemo);
        }
        break;
    case PR_ACTION_WAIT_LIST:
        {
            byUpdate = CAS_UPDATE_DROP_CHARGE;
            std::string strMemo = GetItemText(IDC_MEMO);
            pMassive->Write(&byUpdate, 1);
            pMassive->Write(&dwSerial, 4);
            WriteMassiveString(pMassive, item.szGM);
            WriteMassiveStdString(pMassive, strMemo);
        }
        break;
    default:
        // The massive message is freed (the binary keeps it).
        SMLog(SM_LOG_WARNING, "Invalid Action!");
        pMassive->Free();
        return 0;
    }
    pMassive->SendTo(g_pSMNet->GetDivisionManagerSessionID(), FALSE);
    EnableItem(IDC_PR_ACTION, false);
    EnableItem(IDC_PR_CONFIRM, false);
    EnableItem(IDC_PR_CATEGORY, false);
    EnableItem(IDC_PR_UPDATE_CATEGORY, false);
    EnableItem(IDC_PR_REFRESH_STATUS, false);
    return 0;
}

// 0x1000BE90
void CProcessWindow::TakeCharge(DWORD dwSerial)
{
    CMassiveMsg* pMassive = CMassiveMsg::Alloc(MASSIVE_MODE_WRITE);
    pMassive->SetOpcode(CAS_OP_UPDATE_ITEM_REQ);
    BYTE byUpdate = CAS_UPDATE_TAKE_CHARGE;
    pMassive->Write(&byUpdate, 1);
    pMassive->Write(&dwSerial, 4);
    pMassive->SendTo(g_pSMNet->GetDivisionManagerSessionID(), FALSE);
}

// 0x1000BEE0: 0x7203 {WORD the shard's manager, WORD 0x4009, string character}.
void CProcessWindow::QueryOnlineStatus(WORD wShardID)
{
    WORD wManagerID = 0xFFFF;
    CertShardList* pList = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        if ((*it)->wID == wShardID)
        {
            wManagerID = (*it)->wManagerID;
            break;
        }
    }
    if (wManagerID == 0xFFFF)
    {
        SMLog(SM_LOG_WARNING, "cannot find shard information: %d", wShardID);
        return;
    }
    WORD wOpcode = CAS_OP_CHAR_ONLINE_STATUS_REQ;
    std::string strReporter = GetItemText(IDC_PR_REPORTER);
    CMsg* pMsg = g_pSMNet->AllocMsg(CAS_OP_RELAY_TO_BODY);
    *pMsg << wManagerID;
    *pMsg << wOpcode;
    *pMsg << strReporter.c_str();
    g_pSMNet->SendMsg(pMsg);
    std::string strTarget = GetItemText(IDC_PR_TARGET);
    if (strTarget.size())
    {
        pMsg = g_pSMNet->AllocMsg(CAS_OP_RELAY_TO_BODY);
        *pMsg << wManagerID;
        *pMsg << wOpcode;
        *pMsg << strTarget.c_str();
        g_pSMNet->SendMsg(pMsg);
    }
}

// 0x1000C250
void CProcessWindow::ShowItem(DWORD dwSerial)
{
    m_dwSerial = dwSerial;
    ClearForm();
    CasItemMap::iterator it = m_mapItem.find(dwSerial);
    if (it == m_mapItem.end())
    {
        SMLog(SM_LOG_FATAL, "Cannot Find CAS Data [ErrCode : OPI %d]", dwSerial);
        return;
    }
    const CAS_ITEM& item = it->second;
    SetItemInt(IDC_SERIAL, item.dwSerial, true);
    SetItemText(IDC_PR_SHARD, CAS_GetShardName(item.wShardID).c_str());
    ComboBox_SelectStringExact(m_hCategory, CAS_GetCategoryName(item.byCategory).c_str());
    SetItemText(IDC_MEMO, item.szMemo);
    ComboBox_SetCurSel(m_hAction, -1);
    SetItemText(IDC_PR_REPORTER, item.szReporter);
    SetItemText(IDC_PR_REPORTER_STATUS, "UNKNOWN");
    SetItemText(IDC_PR_TARGET, item.szTarget);
    SetItemText(IDC_PR_TARGET_STATUS, "UNKNOWN");
    SetItemText(IDC_STATEMENT, item.szStatement);
    SetItemText(IDC_CONVERSATION_LOG, item.szChatLog);
    EnableItem(IDC_PR_TALK_REPORTER, false);
    EnableItem(IDC_PR_TALK_TARGET, false);
    EnableForm();
    QueryOnlineStatus(item.wShardID);
}

// 0x1000C4C0
LRESULT CProcessWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    if (wParam != IDC_PR_LIST)
        return 0;
    NMHDR* pHeader = (NMHDR*)lParam;
    if (pHeader->code == NM_RCLICK)
    {
        OnListRClick(IDC_PR_LIST);
        return 0;
    }
    if (pHeader->code != NM_CUSTOMDRAW)
        return 0;
    return CAS_ListCustomDraw(m_hWnd, (NMLVCUSTOMDRAW*)lParam);
}

// 0x1000C6F0
LRESULT CProcessWindow::OnListRClick(int nCtrlID)
{
    if (m_hList != GetItem(nCtrlID))
        return 0;
    CWin32Control_PopupMenu menu;
    LRESULT nItem = ListView_GetFirstSelectedItem(m_hList);
    if (nItem != -1)
    {
        DWORD dwSerial = (DWORD)ListView_GetItemParam(m_hList, (int)nItem);
        CasItemMap::iterator it = m_mapItem.find(dwSerial);
        if (it == m_mapItem.end())
        {
            SMLog(SM_LOG_FATAL, "Cannot Find CAS Data [ErrCode : ORC %d]", dwSerial);
        }
        else if (it->second.byStatus)
        {
            if (!strcmp(g_pSMSetting->szUserID, it->second.szGM))
            {
                menu.AppendItemF(0, PR_MENU_ITEM, "Process This Item");
                if (menu.TrackAtCursor(m_hWnd) == PR_MENU_ITEM)
                    ShowItem(dwSerial);
            }
        }
        else
        {
            menu.AppendItemF(0, PR_MENU_ITEM, "Take Charge Of This Item");
            if (menu.TrackAtCursor(m_hWnd) == PR_MENU_ITEM)
                TakeCharge(dwSerial);
        }
    }
    return 0;
}

// 0x1000C890
void CProcessWindow::OnOnlineCharJIDAck(CMassiveMsg* pMassive)
{
    std::string strCharName;
    DWORD dwJID;
    ReadMassiveString(pMassive, strCharName);
    pMassive->Read(&dwJID, 4);
    if (dwJID == (DWORD)-1)
    {
        SMLog(SM_LOG_WARNING, "Character [%s] is not exists or offline.", strCharName.c_str());
        return;
    }
    CasItemMap::iterator it = m_mapItem.find(m_dwSerial);
    if (it == m_mapItem.end())
    {
        SMLog(SM_LOG_FATAL, "Cannot Find CAS Data [ErrCode : OCJA %d]", m_dwSerial);
        return;
    }
    const CAS_ITEM& item = it->second;
    if (strCharName.compare(item.szReporter) && strCharName.compare(item.szTarget))
    {
        SMLog(SM_LOG_WARNING, "Character name is not match for current CAS item");
        return;
    }
    CGMCallManager::GetInstance()->Invite(strCharName, item.wShardID, m_hInstance,
                                          item.dwSerial, dwJID);
}

// 0x1000CA80
void CProcessWindow::OnCharOnlineStatusAck(CMassiveMsg* pMassive)
{
    std::string strCharName;
    BYTE byOnline;
    ReadMassiveString(pMassive, strCharName);
    pMassive->Read(&byOnline, 1);
    std::string strReporter = GetItemText(IDC_PR_REPORTER);
    std::string strTarget = GetItemText(IDC_PR_TARGET);
    if (strCharName == strReporter)
    {
        SetItemText(IDC_PR_REPORTER_STATUS, byOnline == 1 ? "Online" : "Offline");
        EnableItem(IDC_PR_TALK_REPORTER, byOnline == 1);
    }
    else if (strCharName == strTarget)
    {
        SetItemText(IDC_PR_TARGET_STATUS, byOnline == 1 ? "Online" : "Offline");
        EnableItem(IDC_PR_TALK_TARGET, byOnline == 1);
    }
}

// Reads a CAS item of a massive message (inlined in 0x1000CCA0 and 0x10010B60; 0x1000D260 copies
// the strings with sprintf_s, see there).
static void ReadItemFields(CMassiveMsg* pMassive, CAS_ITEM* pItem, std::string* pstrReporter,
                           std::string* pstrTarget, std::string* pstrAccount,
                           std::string* pstrStatement, std::string* pstrGM,
                           std::string* pstrMemo, std::string* pstrAnswer,
                           std::string* pstrChatLog)
{
    pMassive->Read(&pItem->dwSerial, 4);
    pMassive->Read(&pItem->byCategory, 1);
    pMassive->Read(&pItem->timeIssued, sizeof(TIMESTAMP_STRUCT));
    pMassive->Read(&pItem->wShardID, 2);
    pMassive->Read(&pItem->dw23, 4);
    ReadMassiveString(pMassive, *pstrReporter);
    ReadMassiveString(pMassive, *pstrTarget);
    ReadMassiveString(pMassive, *pstrAccount);
    ReadMassiveString(pMassive, *pstrStatement);
    pMassive->Read(&pItem->byStatus, 1);
    pMassive->Read(&pItem->timeCharge, sizeof(TIMESTAMP_STRUCT));
    ReadMassiveString(pMassive, *pstrGM);
    ReadMassiveString(pMassive, *pstrMemo);
    ReadMassiveString(pMassive, *pstrAnswer);
    pMassive->Read(&pItem->byUserDeleted, 1);
    ReadMassiveString(pMassive, *pstrChatLog);
}

// The item on the stack with the byte after it (the binary's CopyItemText could write there).
struct CAS_ITEM_BUFFER
{
    CAS_ITEM    item;
    char        chAfter;
};

// 0x1000CCA0: an item that does not fit in memory ends the list.
void CProcessWindow::OnQueryWaitListAck(CMassiveMsg* pMassive)
{
    DWORD dwCount = 0;
    m_bListed = 1;
    std::string strReporter;
    std::string strTarget;
    std::string strAccount;
    std::string strStatement;
    std::string strGM;
    std::string strMemo;
    std::string strAnswer;
    std::string strChatLog;
    CAS_ITEM_BUFFER buf;
    try
    {
        for (;;)
        {
            BYTE byMore;
            pMassive->Read(&byMore, 1);
            if (!byMore)
                break;
            CAS_ITEM* pItem = &buf.item;
            ReadItemFields(pMassive, pItem, &strReporter, &strTarget, &strAccount,
                           &strStatement, &strGM, &strMemo, &strAnswer, &strChatLog);
            CopyItemText(pItem->szReporter, strReporter, CAS_CHAR_NAME_LEN);
            CopyItemText(pItem->szTarget, strTarget, CAS_CHAR_NAME_LEN);
            CopyItemText(pItem->szAccount, strAccount, CAS_ACCOUNT_LEN);
            CopyItemText(pItem->szStatement, strStatement, CAS_STATEMENT_LEN);
            CopyItemText(pItem->szGM, strGM, CAS_GM_NAME_LEN);
            CopyItemText(pItem->szMemo, strMemo, CAS_MEMO_LEN);
            CopyItemText(pItem->szAnswer, strAnswer, CAS_ANSWER_LEN);
            CopyItemText(pItem->szChatLog, strChatLog, CAS_CHAT_LOG_LEN);
            AddRow(pItem);
            m_mapItem.insert(std::make_pair(pItem->dwSerial, *pItem));
            ++dwCount;
        }
        UpdateCount();
        SMLog(SM_LOG_NOTIFY, "%u Cas Items were listed", dwCount);
    }
    catch (...)
    {
        SMLog(SM_LOG_WARNING, "Too many items [%u items]!! Not enough memory!!!",
              (DWORD)m_mapItem.size());
        UpdateCount();
    }
}

// 0x1000D260: {BYTE update, BYTE result}, then for a success the update's fields. Only after
// the waiting list has arrived.
void CProcessWindow::OnUpdateItemNotify(CMassiveMsg* pMassive)
{
    BYTE byUpdate = 0;
    BYTE byResult;
    pMassive->Read(&byUpdate, 1);
    pMassive->Read(&byResult, 1);
    if (byResult == CAS_RESULT_FAIL)
    {
        std::string strText;
        switch (byUpdate)
        {
        case CAS_UPDATE_ADD_ITEM:
            strText.assign("Failed To Update [Add Item]");
            break;
        case CAS_UPDATE_CATEGORY:
            strText.assign("Failed To Update [Category]");
            break;
        case CAS_UPDATE_TAKE_CHARGE:
            strText.assign("Failed To Update [Take Charge]");
            break;
        case CAS_UPDATE_DROP_CHARGE:
            strText.assign("Failed To Update [Drop Charge]");
            break;
        case CAS_UPDATE_UNABLE:
            strText.assign("Failed To Update [Unable]");
            break;
        case CAS_UPDATE_PROCESSED:
            strText.assign("Failed To Update [Processed]");
            break;
        default:
            strText.assign("Failed!, Unknown Update Code!", 0x1D);
            break;
        }
        // The text (a constant without "%") is the format string of the log line.
        SMLog(SM_LOG_WARNING, strText.c_str());
        return;
    }

    switch (byUpdate)
    {
    case CAS_UPDATE_ADD_ITEM:
        if (m_bListed)
        {
            std::string strReporter;
            std::string strTarget;
            std::string strAccount;
            std::string strStatement;
            std::string strGM;
            std::string strMemo;
            std::string strAnswer;
            std::string strChatLog;
            CAS_ITEM item;
            memset(&item, 0, sizeof(item));
            ReadItemFields(pMassive, &item, &strReporter, &strTarget, &strAccount,
                           &strStatement, &strGM, &strMemo, &strAnswer, &strChatLog);
            // The texts are copied, cut to their fields (the binary takes them as the format
            // strings of sprintf_s).
            strncpy_s(item.szReporter, CAS_CHAR_NAME_LEN, strReporter.c_str(), _TRUNCATE);
            strncpy_s(item.szTarget, CAS_CHAR_NAME_LEN, strTarget.c_str(), _TRUNCATE);
            strncpy_s(item.szAccount, CAS_ACCOUNT_LEN, strAccount.c_str(), _TRUNCATE);
            strncpy_s(item.szStatement, CAS_STATEMENT_LEN, strStatement.c_str(), _TRUNCATE);
            strncpy_s(item.szGM, CAS_GM_NAME_LEN, strGM.c_str(), _TRUNCATE);
            strncpy_s(item.szMemo, CAS_MEMO_LEN, strMemo.c_str(), _TRUNCATE);
            strncpy_s(item.szAnswer, CAS_ANSWER_LEN, strAnswer.c_str(), _TRUNCATE);
            strncpy_s(item.szChatLog, CAS_CHAT_LOG_LEN, strChatLog.c_str(), _TRUNCATE);
            AddRow(&item);
            m_mapItem.insert(std::make_pair(item.dwSerial, item));
            SMLog(SM_LOG_NOTIFY, "A new CasItem[%d] issued!", item.dwSerial);
        }
        break;
    case CAS_UPDATE_CATEGORY:
        if (m_bListed)
        {
            DWORD dwSerial;
            BYTE byCategory;
            pMassive->Read(&dwSerial, 4);
            pMassive->Read(&byCategory, 1);
            CasItemMap::iterator it = m_mapItem.find(dwSerial);
            if (it == m_mapItem.end())
            {
                SMLog(SM_LOG_FATAL, "Cannot find CAS DATA (%d, %d, %d)", CAS_UPDATE_CATEGORY,
                      dwSerial, byCategory);
            }
            else
            {
                it->second.byCategory = byCategory;
                UpdateRow(&it->second);
                SMLog(SM_LOG_NOTIFY, "Category of CasItem[%d] was changed!", dwSerial);
            }
        }
        break;
    case CAS_UPDATE_TAKE_CHARGE:
        if (m_bListed)
        {
            DWORD dwSerial;
            std::string strGM;
            std::string strSecond;
            pMassive->Read(&dwSerial, 4);
            ReadMassiveString(pMassive, strGM);
            ReadMassiveString(pMassive, strSecond);
            CasItemMap::iterator it = m_mapItem.find(dwSerial);
            if (it == m_mapItem.end())
            {
                SMLog(SM_LOG_FATAL, "Cannot find CAS DATA (%d, %d, %s, %s)",
                      CAS_UPDATE_TAKE_CHARGE, dwSerial, strGM.c_str(), strSecond.c_str());
            }
            else
            {
                CAS_ITEM& item = it->second;
                strcpy_s(item.szGM, CAS_GM_NAME_LEN, strGM.c_str());
                item.byStatus = CAS_STATUS_PROCESSING;
                SYSTEMTIME st;
                GetLocalTime(&st);
                SystemTime_ToTimestamp(&item.timeCharge, &st);
                UpdateRow(&item);
                SMLog(SM_LOG_NOTIFY, "GM[%s] took charge of CasItem[%d]!", strGM.c_str(),
                      dwSerial);
            }
        }
        break;
    case CAS_UPDATE_DROP_CHARGE:
        if (m_bListed)
        {
            DWORD dwSerial;
            std::string strGM;
            std::string strMemo;
            pMassive->Read(&dwSerial, 4);
            ReadMassiveString(pMassive, strGM);
            ReadMassiveString(pMassive, strMemo);
            CasItemMap::iterator it = m_mapItem.find(dwSerial);
            if (it == m_mapItem.end())
            {
                SMLog(SM_LOG_FATAL, "Cannot find CAS DATA (%d, %d, %s, %s)",
                      CAS_UPDATE_DROP_CHARGE, dwSerial, strGM.c_str(), strMemo.c_str());
            }
            else
            {
                CAS_ITEM& item = it->second;
                item.byStatus = CAS_STATUS_ISSUED;
                // The GM name is compared before it is cleared (the binary compares the cleared
                // name, so the form of the GM who dropped the item is never cleared).
                BOOL bOwnItem = !strcmp(g_pSMSetting->szUserID, item.szGM);
                strcpy_s(item.szMemo, CAS_MEMO_LEN, strMemo.c_str());
                memset(item.szGM, 0, sizeof(item.szGM));
                memset(&item.timeCharge, 0, sizeof(item.timeCharge));
                UpdateRow(&item);
                if (bOwnItem)
                    ClearForm();
                SMLog(SM_LOG_NOTIFY, "GM[%s] dropped charge of CasItem[%d]!", strGM.c_str(),
                      dwSerial);
            }
        }
        break;
    case CAS_UPDATE_UNABLE:
        if (m_bListed)
        {
            DWORD dwSerial;
            std::string strGM;
            std::string strSecond;
            pMassive->Read(&dwSerial, 4);
            ReadMassiveString(pMassive, strGM);
            ReadMassiveString(pMassive, strSecond);
            CasItemMap::iterator it = m_mapItem.find(dwSerial);
            if (it == m_mapItem.end())
            {
                SMLog(SM_LOG_FATAL, "Cannot find CAS DATA (%d, %d, %s, %s)",
                      CAS_UPDATE_UNABLE, dwSerial, strGM.c_str(), strSecond.c_str());
            }
            else
            {
                if (!strcmp(g_pSMSetting->szUserID, it->second.szGM))
                    ClearForm();
                DeleteRow(&it->second);
                m_mapItem.erase(it);
                SMLog(SM_LOG_NOTIFY, "CasItem[%d] was set to unable by GM[%s]", dwSerial,
                      strGM.c_str());
            }
        }
        break;
    case CAS_UPDATE_PROCESSED:
        if (m_bListed)
        {
            DWORD dwSerial;
            pMassive->Read(&dwSerial, 4);
            CasItemMap::iterator it = m_mapItem.find(dwSerial);
            if (it == m_mapItem.end())
            {
                SMLog(SM_LOG_FATAL, "Cannot find CAS DATA (%d, %d)", CAS_UPDATE_PROCESSED,
                      dwSerial);
            }
            else
            {
                if (!strcmp(g_pSMSetting->szUserID, it->second.szGM))
                    ClearForm();
                DeleteRow(&it->second);
                m_mapItem.erase(it);
                SMLog(SM_LOG_NOTIFY, "CasItem[%d] was processed!", dwSerial);
            }
        }
        break;
    }
    UpdateCount();
}
