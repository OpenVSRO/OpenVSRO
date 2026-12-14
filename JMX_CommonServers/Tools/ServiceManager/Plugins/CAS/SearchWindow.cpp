#include "SearchWindow.h"

#include <string.h>
#include <string>

#include "BSLib/Util/DateTimeUtil.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "CAS.h"
#include "resource.h"

using namespace ServerFramework;

// The controls of the dialog 108 whose IDs the other dialogs use for other controls.
enum
{
    IDC_SE_CLEAR    = IDC_MEMO,     // 1036 "Clear"
    IDC_SE_COPY     = IDC_ANSWER,   // 1037 "CopyToClipboard"
};

// The list columns.
enum
{
    SE_COLUMN_SERIAL,
    SE_COLUMN_STATUS,
    SE_COLUMN_CATEGORY,
    SE_COLUMN_SHARD,
    SE_COLUMN_REPORTER,
    SE_COLUMN_TARGET,
    SE_COLUMN_ISSUED_TIME,
    SE_COLUMN_DELAY,
    SE_COLUMN_GM,
    SE_COLUMN_USER_DELETED,
};

// Longest texts of the search.
enum
{
    SE_ACCOUNT_MAX      = 0x80,
    SE_CHAR_NAME_MAX    = 0x11,
};

// 0x1000F9B0
CSearchWindow::CSearchWindow()
{
    m_nColumns = 0;
}

// 0x1000FA50: the items are freed with the map.
CSearchWindow::~CSearchWindow()
{
}

// 0x1000FAC0
bool CSearchWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_SEARCH, pParent))
        return false;
    InsertMsgHandler(WM_SIZE, &CSearchWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CSearchWindow::OnNotify);
    InsertCommandHandler(IDC_SE_CLEAR, &CSearchWindow::OnClear);
    InsertCommandHandler(IDC_SEARCH, &CSearchWindow::OnSearch);
    InsertCommandHandler(IDC_SE_COPY, &CSearchWindow::OnCopy);
    m_hList = GetItem(IDC_RESULT_LIST);
    m_hShard = GetItem(IDC_SHARD);
    m_hCategory = GetItem(IDC_CATEGORY);
    m_hStatus = GetItem(IDC_SE_STATUS);
    // The list follows every border, the answer the left, right and bottom ones.
    AddAnchor(m_hList, 0xF);
    AddAnchor(GetItem(IDC_SE_ANSWER), 0xD);
    SendMessageA(m_hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "Serial", 70, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "Status", 95, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "Category", 100, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "Shard", 100, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "Report Char", 100, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "Target Char", 100, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "IssuedTime", 120, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "DelayedTime(Min)", 95, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "GM", 90, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "UserDeleted", 80, 0);
    CertShardList* pList = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        CERT_SHARD* pShard = *it;
        // The name goes through "%s" (the binary passes it as the format).
        ComboBox_AddStringFmtWithData(m_hShard, pShard->wID, "%s", (const char*)pShard + 4);
    }
    for (BYTE byCategory = 0; byCategory <= 6; ++byCategory)
    {
        ComboBox_AddStringFmtWithData(m_hCategory, byCategory,
                                      CAS_GetCategoryName(byCategory).c_str());
    }
    ComboBox_AddStringFmtWithData(m_hStatus, CAS_STATUS_ISSUED, "Issued");
    ComboBox_AddStringFmtWithData(m_hStatus, CAS_STATUS_PROCESSING, "Processing");
    ComboBox_AddStringFmtWithData(m_hStatus, CAS_STATUS_COMPLETED, "Completed");
    ComboBox_AddStringFmtWithData(m_hStatus, CAS_STATUS_UNABLE, "UnableToProcess");
    OnClear(0, 0);
    return true;
}

// 0x100100F0
LRESULT CSearchWindow::ClearItems()
{
    m_mapItem.clear();
    return SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
}

// 0x10010140
LRESULT CSearchWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LayoutAnchors();
    return 0;
}

// 0x10010150: the fields empty, the period from a day ago to now, "Search" on.
LRESULT CSearchWindow::OnClear(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    m_mapItem.clear();
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    ComboBox_SetCurSel(m_hShard, -1);
    ComboBox_SetCurSel(m_hCategory, -1);
    ComboBox_SetCurSel(m_hStatus, -1);
    SetItemText(IDC_SERIAL, "");
    SetItemText(IDC_SE_REPORT_USER, "");
    SetItemText(IDC_SE_REPORT_CHAR, "");
    SetItemText(IDC_SE_TARGET_CHAR, "");
    SetItemText(IDC_SE_ANSWER, "");
    SetItemText(IDC_CONVERSATION_LOG, "");
    SetItemText(IDC_SE_MEMO, "");
    SetItemText(IDC_STATEMENT, "");
    CDateTime dtNow = CDateTime::GetCurrent();
    CDateTime dtBegin = dtNow - CTimeSpan(86400);
    SYSTEMTIME stBegin;
    SYSTEMTIME stEnd;
    dtBegin.GetAsSystemTime(stBegin);
    dtNow.GetAsSystemTime(stEnd);
    Dlg_SetDateTimePickers(m_hWnd, IDC_BEGIN_DATE, IDC_BEGIN_TIME, &stBegin);
    Dlg_SetDateTimePickers(m_hWnd, IDC_END_DATE, IDC_END_TIME, &stEnd);
    EnableItem(IDC_SEARCH, true);
    return 0;
}

// 0x10010700: 0x7419 {string begin, string end, BYTE category, BYTE state, WORD shard (0xFF /
// 0xFFFF: any), DWORD serial (-1: any), string account, string reporter, string target}.
LRESULT CSearchWindow::OnSearch(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    std::string strBegin = DateTimePicker_FormatDateTimeString(GetItem(IDC_BEGIN_DATE),
                                                               GetItem(IDC_BEGIN_TIME));
    std::string strEnd = DateTimePicker_FormatDateTimeString(GetItem(IDC_END_DATE),
                                                             GetItem(IDC_END_TIME));
    BYTE byCategory = 0xFF;
    BYTE byStatus = 0xFF;
    WORD wShardID = 0xFFFF;
    if (ComboBox_GetCurSel(m_hCategory) != -1)
        byCategory = (BYTE)ComboBox_GetCurSelData(m_hCategory);
    if (ComboBox_GetCurSel(m_hStatus) != -1)
        byStatus = (BYTE)ComboBox_GetCurSelData(m_hStatus);
    if (ComboBox_GetCurSel(m_hShard) != -1)
        wShardID = (WORD)ComboBox_GetCurSelData(m_hShard);
    DWORD dwSerial = (DWORD)-1;
    std::string strSerial = GetItemText(IDC_SERIAL);
    if (strSerial.size())
        StringToNumber(strSerial, &dwSerial);
    std::string strAccount = GetItemText(IDC_SE_REPORT_USER);
    std::string strReporter = GetItemText(IDC_SE_REPORT_CHAR);
    std::string strTarget = GetItemText(IDC_SE_TARGET_CHAR);
    if (strAccount.size() > SE_ACCOUNT_MAX)
    {
        SMLog(SM_LOG_WARNING, "The length of User Account must be less than 128");
        return 0;
    }
    if (strReporter.size() > SE_CHAR_NAME_MAX || strTarget.size() > SE_CHAR_NAME_MAX)
    {
        SMLog(SM_LOG_WARNING, "The length of character name must be less than 16");
        return 0;
    }
    CMsg* pMsg = g_pSMNet->AllocMsg(CAS_OP_SEARCH_REQ);
    *pMsg << strBegin.c_str();
    *pMsg << strEnd.c_str();
    *pMsg << byCategory;
    *pMsg << byStatus;
    *pMsg << wShardID;
    *pMsg << dwSerial;
    *pMsg << strAccount.c_str();
    *pMsg << strReporter.c_str();
    *pMsg << strTarget.c_str();
    g_pSMNet->SendMsg(pMsg);
    EnableItem(IDC_SEARCH, false);
    return 0;
}

// 0x10010310
void CSearchWindow::AddRow(const CAS_ITEM* pItem)
{
    int nItem = (int)ListView_AppendItemText(m_hList, "", pItem->dwSerial);
    ListView_SetItemTextF(m_hList, nItem, SE_COLUMN_SERIAL, "%d", pItem->dwSerial);
    ListView_SetItemTextF(m_hList, nItem, SE_COLUMN_STATUS, "%s",
                          CAS_GetStatusName(pItem->byStatus).c_str());
    ListView_SetItemTextF(m_hList, nItem, SE_COLUMN_CATEGORY, "%s",
                          CAS_GetCategoryName(pItem->byCategory).c_str());
    ListView_SetItemTextF(m_hList, nItem, SE_COLUMN_SHARD, "%s",
                          CAS_GetShardName(pItem->wShardID).c_str());
    ListView_SetItemTextF(m_hList, nItem, SE_COLUMN_REPORTER, "%s", pItem->szReporter);
    ListView_SetItemTextF(m_hList, nItem, SE_COLUMN_TARGET, "%s", pItem->szTarget);
    ListView_SetItemTextF(m_hList, nItem, SE_COLUMN_ISSUED_TIME, "%s",
                          Timestamp_Format(&pItem->timeIssued).c_str());
    ListView_SetItemTextF(m_hList, nItem, SE_COLUMN_DELAY, "%s",
                          pItem->FormatDelay().c_str());
    ListView_SetItemTextF(m_hList, nItem, SE_COLUMN_GM, "%s", pItem->szGM);
    ListView_SetItemTextF(m_hList, nItem, SE_COLUMN_USER_DELETED, "%s",
                          pItem->byUserDeleted ? "Yes" : "No");
    m_mapItem.insert(std::make_pair(pItem->dwSerial, *pItem));
}

// 0x10010660
void CSearchWindow::ShowItem(DWORD dwSerial)
{
    CasItemMap::iterator it = m_mapItem.find(dwSerial);
    if (it == m_mapItem.end())
        return;
    const CAS_ITEM& item = it->second;
    SetItemText(IDC_SE_ANSWER, item.szAnswer);
    SetItemText(IDC_CONVERSATION_LOG, item.szChatLog);
    SetItemText(IDC_SE_MEMO, item.szMemo);
    SetItemText(IDC_STATEMENT, item.szStatement);
}

// 0x10010B60
void CSearchWindow::OnSearchAck(CMassiveMsg* pMassive)
{
    // The map is emptied with the list (the binary keeps the earlier search's items).
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    m_mapItem.clear();
    std::string strReporter;
    std::string strTarget;
    std::string strAccount;
    std::string strStatement;
    std::string strGM;
    std::string strMemo;
    std::string strAnswer;
    std::string strChatLog;
    CAS_ITEM item;
    BYTE byMore;
    pMassive->Read(&byMore, 1);
    while (byMore)
    {
        pMassive->Read(&item.dwSerial, 4);
        pMassive->Read(&item.byCategory, 1);
        pMassive->Read(&item.timeIssued, sizeof(TIMESTAMP_STRUCT));
        pMassive->Read(&item.wShardID, 2);
        pMassive->Read(&item.dw23, 4);
        ReadMassiveString(pMassive, strReporter);
        ReadMassiveString(pMassive, strTarget);
        ReadMassiveString(pMassive, strAccount);
        ReadMassiveString(pMassive, strStatement);
        pMassive->Read(&item.byStatus, 1);
        pMassive->Read(&item.timeCharge, sizeof(TIMESTAMP_STRUCT));
        ReadMassiveString(pMassive, strGM);
        ReadMassiveString(pMassive, strMemo);
        ReadMassiveString(pMassive, strAnswer);
        pMassive->Read(&item.byUserDeleted, 1);
        ReadMassiveString(pMassive, strChatLog);
        strcpy_s(item.szReporter, CAS_CHAR_NAME_LEN, strReporter.c_str());
        strcpy_s(item.szTarget, CAS_CHAR_NAME_LEN, strTarget.c_str());
        strcpy_s(item.szAccount, CAS_ACCOUNT_LEN, strAccount.c_str());
        strcpy_s(item.szStatement, CAS_STATEMENT_LEN, strStatement.c_str());
        strcpy_s(item.szGM, CAS_GM_NAME_LEN, strGM.c_str());
        strcpy_s(item.szMemo, CAS_MEMO_LEN, strMemo.c_str());
        strcpy_s(item.szAnswer, CAS_ANSWER_LEN, strAnswer.c_str());
        strcpy_s(item.szChatLog, CAS_CHAT_LOG_LEN, strChatLog.c_str());
        AddRow(&item);
        pMassive->Read(&byMore, 1);
    }
    SMLog(SM_LOG_NOTIFY, "CAS Search result received");
}

// 0x10011110
LRESULT CSearchWindow::OnCopy(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    if (m_nColumns && SendMessageA(m_hList, LVM_GETITEMCOUNT, 0, 0))
    {
        ListView_CopyAllToClipboard(m_hList, m_nColumns);
        SMLog(SM_LOG_NOTIFY, "result data copyed to clipboard");
    }
    else
    {
        SMLog(SM_LOG_WARNING, "there is no data at result");
    }
    return 0;
}

// 0x10011170: a click on a row shows its texts.
LRESULT CSearchWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    if (wParam != IDC_RESULT_LIST)
        return 0;
    NMHDR* pHeader = (NMHDR*)lParam;
    if (pHeader->code == NM_CLICK)
    {
        NMITEMACTIVATE* pItem = (NMITEMACTIVATE*)lParam;
        ShowItem((DWORD)ListView_GetItemParam(m_hList, pItem->iItem));
        return 0;
    }
    if (pHeader->code != NM_CUSTOMDRAW)
        return 0;
    return CAS_ListCustomDraw(m_hWnd, (NMLVCUSTOMDRAW*)lParam);
}
