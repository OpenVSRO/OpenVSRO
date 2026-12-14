#include "GMCallSearchWindow.h"

#include <string.h>
#include <string>

#include "BSLib/Util/DateTimeUtil.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "CAS.h"
#include "CASUtil.h"
#include "resource.h"

using namespace ServerFramework;

// The controls of the dialog 112 whose IDs the other dialogs use for other controls.
enum
{
    IDC_GS_CLEAR = IDC_MEMO,    // 1036 "Clear"
};

// The list columns.
enum
{
    GS_COLUMN_SERIAL,
    GS_COLUMN_GM,
    GS_COLUMN_SHARD,
    GS_COLUMN_CHARACTER,
    GS_COLUMN_CAS_SERIAL,
    GS_COLUMN_ISSUED_TIME,
};

// The kinds of query (the item data of the combo box 1043).
enum
{
    GS_QUERY_BY_GM          = 0,
    GS_QUERY_BY_CHARACTER   = 1,
    GS_QUERY_BY_CAS_SERIAL  = 2,
};

// Longest query text.
enum
{
    GS_QUERY_MAX = 0x14,
};

// 0x100077A0
CGMCallSearchWindow::CGMCallSearchWindow()
{
    m_nColumns = 0;
}

// 0x10007890: the rows are freed with the map.
CGMCallSearchWindow::~CGMCallSearchWindow()
{
}

// 0x10007900
bool CGMCallSearchWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_GMCALL_SEARCH, pParent))
        return false;
    InsertMsgHandler(WM_SIZE, &CGMCallSearchWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CGMCallSearchWindow::OnNotify);
    InsertCommandHandler(IDC_GS_CLEAR, &CGMCallSearchWindow::OnClear);
    InsertCommandHandler(IDC_SEARCH, &CGMCallSearchWindow::OnSearch);
    m_hList = GetItem(IDC_RESULT_LIST);
    m_hShard = GetItem(IDC_SHARD);
    m_hQueryBy = GetItem(IDC_CATEGORY);
    // The list follows every border, the chat the left, right and bottom ones.
    AddAnchor(m_hList, 0xF);
    AddAnchor(GetItem(IDC_GS_CHAT_LOG), 0xD);
    SendMessageA(m_hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "Serial", 70, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "GM", 95, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "Shard", 100, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "Character", 100, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "CasSerial", 100, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "IssuedTime", 120, 0);
    CertShardList* pList = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        CERT_SHARD* pShard = *it;
        // The name goes through "%s" (the binary passes it as the format).
        ComboBox_AddStringFmtWithData(m_hShard, pShard->wID, "%s", (const char*)pShard + 4);
    }
    ComboBox_AddStringFmtWithData(m_hQueryBy, GS_QUERY_BY_GM, "GM");
    ComboBox_AddStringFmtWithData(m_hQueryBy, GS_QUERY_BY_CHARACTER, "Character");
    ComboBox_AddStringFmtWithData(m_hQueryBy, GS_QUERY_BY_CAS_SERIAL, "Cas Serial");
    OnClear(0, 0);
    return true;
}

// 0x10007B70
LRESULT CGMCallSearchWindow::ClearRows()
{
    m_mapRow.clear();
    return SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
}

// 0x10007BC0
LRESULT CGMCallSearchWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LayoutAnchors();
    return 0;
}

// 0x10007BF0: the fields empty (the first shard and "GM"), the period from a day ago to now,
// "Search" on and the list off.
LRESULT CGMCallSearchWindow::OnClear(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    m_mapRow.clear();
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    ComboBox_SetCurSel(m_hShard, 0);
    ComboBox_SetCurSel(m_hQueryBy, 0);
    SetItemText(IDC_GS_QUERY_STRING, "");
    SetItemText(IDC_GS_CHAT_LOG, "");
    CDateTime dtNow = CDateTime::GetCurrent();
    CDateTime dtBegin = dtNow - CTimeSpan(86400);
    SYSTEMTIME stBegin;
    SYSTEMTIME stEnd;
    dtBegin.GetAsSystemTime(stBegin);
    dtNow.GetAsSystemTime(stEnd);
    Dlg_SetDateTimePickers(m_hWnd, IDC_BEGIN_DATE, IDC_BEGIN_TIME, &stBegin);
    Dlg_SetDateTimePickers(m_hWnd, IDC_END_DATE, IDC_END_TIME, &stEnd);
    EnableItem(IDC_SEARCH, true);
    EnableItem(IDC_RESULT_LIST, false);
    return 0;
}

// 0x10007F10: 0x741B {WORD shard, BYTE kind of query, string query, string begin, string end}.
LRESULT CGMCallSearchWindow::OnSearch(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    std::string strBegin = DateTimePicker_FormatDateTimeString(GetItem(IDC_BEGIN_DATE),
                                                               GetItem(IDC_BEGIN_TIME));
    std::string strEnd = DateTimePicker_FormatDateTimeString(GetItem(IDC_END_DATE),
                                                             GetItem(IDC_END_TIME));
    if (ComboBox_GetCurSel(m_hQueryBy) == -1)
    {
        SMLog(SM_LOG_WARNING, "Select Category plz");
        return 0;
    }
    BYTE byQueryBy = (BYTE)ComboBox_GetCurSelData(m_hQueryBy);
    if (ComboBox_GetCurSel(m_hShard) == -1)
    {
        SMLog(SM_LOG_WARNING, "Select Shard plz");
        return 0;
    }
    WORD wShardID = (WORD)ComboBox_GetCurSelData(m_hShard);
    std::string strQuery = GetItemText(IDC_GS_QUERY_STRING);
    if (strQuery.size() > GS_QUERY_MAX)
    {
        SMLog(SM_LOG_WARNING, "Too long query string!");
        return 0;
    }
    CMsg* pMsg = g_pSMNet->AllocMsg(CAS_OP_GMCALL_SEARCH_REQ);
    *pMsg << wShardID;
    *pMsg << byQueryBy;
    *pMsg << strQuery.c_str();
    *pMsg << strBegin.c_str();
    *pMsg << strEnd.c_str();
    g_pSMNet->SendMsg(pMsg);
    EnableItem(IDC_SEARCH, false);
    return 0;
}

// 0x10007D30: the row's item data is the serial.
void CGMCallSearchWindow::AddRow(const GMCALL_LOG_ROW* pRow)
{
    int nItem = (int)ListView_AppendItemText(m_hList, "", pRow->dwSerial);
    ListView_SetItemTextF(m_hList, nItem, GS_COLUMN_SERIAL, "%d", pRow->dwSerial);
    ListView_SetItemTextF(m_hList, nItem, GS_COLUMN_GM, "%s", pRow->szGM);
    ListView_SetItemTextF(m_hList, nItem, GS_COLUMN_SHARD, "%s",
                          CAS_GetShardName(pRow->wShardID).c_str());
    ListView_SetItemTextF(m_hList, nItem, GS_COLUMN_CHARACTER, "%s", pRow->szCharName);
    ListView_SetItemTextF(m_hList, nItem, GS_COLUMN_CAS_SERIAL, "%d", pRow->dwCASSerial);
    ListView_SetItemTextF(m_hList, nItem, GS_COLUMN_ISSUED_TIME, "%s",
                          Timestamp_Format(&pRow->timeIssued).c_str());
    m_mapRow.insert(std::make_pair(pRow->dwSerial, *pRow));
}

// 0x10008260
void CGMCallSearchWindow::ShowChatLog(DWORD dwSerial)
{
    GMCallLogMap::iterator it = m_mapRow.find(dwSerial);
    if (it != m_mapRow.end())
        SetItemText(IDC_GS_CHAT_LOG, it->second.szChatLog);
}

// 0x100082C0: a row that does not fit in memory ends the list.
void CGMCallSearchWindow::OnSearchAck(CMassiveMsg* pMassive)
{
    // The map is emptied with the list (the binary keeps the earlier search's chats).
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    m_mapRow.clear();
    std::string strGM;
    std::string strCharName;
    std::string strChatLog;
    GMCALL_LOG_ROW row;
    try
    {
        for (;;)
        {
            BYTE byMore;
            pMassive->Read(&byMore, 1);
            if (!byMore)
                break;
            pMassive->Read(&row.dwSerial, 4);
            ReadMassiveString(pMassive, strGM);
            pMassive->Read(&row.wShardID, 2);
            ReadMassiveString(pMassive, strCharName);
            pMassive->Read(&row.dwCASSerial, 4);
            ReadMassiveString(pMassive, strChatLog);
            pMassive->Read(&row.timeIssued, sizeof(TIMESTAMP_STRUCT));
            strcpy_s(row.szGM, sizeof(row.szGM), strGM.c_str());
            strcpy_s(row.szCharName, sizeof(row.szCharName), strCharName.c_str());
            strcpy_s(row.szChatLog, sizeof(row.szChatLog), strChatLog.c_str());
            AddRow(&row);
        }
        SMLog(SM_LOG_NOTIFY, "CAS Search result received");
        EnableItem(IDC_RESULT_LIST, true);
    }
    catch (...)
    {
        SMLog(SM_LOG_WARNING, "Too many items [%u items]! Not enough memory!!!!",
              (DWORD)m_mapRow.size());
        EnableItem(IDC_RESULT_LIST, true);
    }
}

// 0x10008540: a click on a row shows its chat.
LRESULT CGMCallSearchWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    if (wParam != IDC_RESULT_LIST)
        return 0;
    NMHDR* pHeader = (NMHDR*)lParam;
    if (pHeader->code == NM_CLICK)
    {
        NMITEMACTIVATE* pItem = (NMITEMACTIVATE*)lParam;
        ShowChatLog((DWORD)ListView_GetItemParam(m_hList, pItem->iItem));
        return 0;
    }
    if (pHeader->code != NM_CUSTOMDRAW)
        return 0;
    return CAS_ListCustomDraw(m_hWnd, (NMLVCUSTOMDRAW*)lParam);
}
