#include "SR_UserLog.h"

#include <commctrl.h>
#include "BSLib/Util/DateTimeUtil.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "resource.h"

using namespace ServerFramework;

namespace
{
const WORD QuerySMLog = 0x7404;
const WORD QuerySMLogReply = 0xB404;

struct LogCategory
{
    BYTE byID;
    const char* pszText;
};

const LogCategory Categories[] =
{
    {0, "All"}, {1, "GM Command"}, {9, "LoginLogout"}, {10, "ModulePatch"},
    {11, "Notice"}, {12, "Security"}, {13, "ServerControl"}, {14, "UserControl"},
    {15, "UserStatstics"}, {20, "SR_Notice"}, {21, "SR_UserData"}, {22, "SR_UserEdit"},
    {23, "SR_UserLog"}, {24, "SR_UserPunishment"},
};

#pragma pack(push, 1)
struct SMLogRow
{
    char szUser[128];
    BYTE byCategory;
    char szLog[256];
    TIMESTAMP_STRUCT time;
};
#pragma pack(pop)

const char* CategoryName(BYTE byID)
{
    switch (byID)
    {
    case 0: return "Unknown";
    case 9: return "Login/Logout";
    case 16: return "CAS";
    case 17: return "ConcurrentUserLog";
    }
    for (size_t i = 0; i < _countof(Categories); ++i)
        if (Categories[i].byID == byID)
            return Categories[i].pszText;
    return "Unknown";
}
}

// 0x10025290
CSMLogWindow::CSMLogWindow() : m_bWaiting(false)
{
}

// 0x10025390
CSMLogWindow::~CSMLogWindow()
{
}

// 0x10025490
bool CSMLogWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    if (!CWin32Dialog::Create(hInstance, 101, hParent))
        return false;

    const HWND hList = GetItem(IDC_1007);
    const HWND hQueryBy = GetItem(IDC_1015);
    const HWND hCategory = GetItem(IDC_1016);
    SendMessageA(hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    AddAnchor(hList, 0xF);

    const char* const columns[] = {"UserName", "Catagory", "Log", "Time"};
    const int widths[] = {100, 100, 600, 200};
    for (size_t i = 0; i < _countof(columns); ++i)
        ListView_InsertColumnA_2(hList, (int)i, columns[i], widths[i], LVCFMT_LEFT);
    ComboBox_AddStringFmtWithData(hQueryBy, 0, "%s", "User Name");
    ComboBox_AddStringFmtWithData(hQueryBy, 1, "%s", "Catagory");
    SendMessageA(hQueryBy, CB_SETCURSEL, 0, 0);
    for (size_t i = 0; i < _countof(Categories); ++i)
        ComboBox_AddStringFmtWithData(hCategory, Categories[i].byID, "%s", Categories[i].pszText);
    SendMessageA(hCategory, CB_SETCURSEL, 0, 0);

    InsertMsgHandler(WM_SIZE, &CSMLogWindow::OnSize);
    InsertCommandHandler(IDC_1000, &CSMLogWindow::OnQuery);
    InsertCommandHandler(IDC_1006, &CSMLogWindow::OnCopy);
    InsertCommandHandlerWithCode(this, IDC_1015, CBN_SELCHANGE, &CSMLogWindow::OnQueryByChanged);
    SYSTEMTIME end;
    GetLocalTime(&end);
    FILETIME time;
    SystemTimeToFileTime(&end, &time);
    ULARGE_INTEGER ticks;
    ticks.LowPart = time.dwLowDateTime;
    ticks.HighPart = time.dwHighDateTime;
    ticks.QuadPart -= 30ui64 * 24 * 60 * 60 * 10000000;
    time.dwLowDateTime = ticks.LowPart;
    time.dwHighDateTime = ticks.HighPart;
    SYSTEMTIME begin;
    FileTimeToSystemTime(&time, &begin);
    SendMessageA(GetItem(IDC_1002), DTM_SETSYSTEMTIME, GDT_VALID, (LPARAM)&begin);
    SendMessageA(GetItem(IDC_1003), DTM_SETSYSTEMTIME, GDT_VALID, (LPARAM)&begin);
    SendMessageA(GetItem(IDC_1004), DTM_SETSYSTEMTIME, GDT_VALID, (LPARAM)&end);
    SendMessageA(GetItem(IDC_1005), DTM_SETSYSTEMTIME, GDT_VALID, (LPARAM)&end);
    ShowWindow(GetItem(IDC_1008), SW_HIDE);
    return true;
}

// 0x100258B0
LRESULT CSMLogWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x100258C0
LRESULT CSMLogWindow::OnQueryByChanged(WPARAM, LPARAM)
{
    const bool bByCategory = ComboBox_GetCurSelData(GetItem(IDC_1015)) == 1;
    if (bByCategory)
        SetItemText(IDC_1001, "");
    EnableItem(IDC_1001, !bByCategory);
    return 0;
}

// 0x10025A00
LRESULT CSMLogWindow::OnQuery(WPARAM, LPARAM)
{
    if (m_bWaiting)
    {
        SMLog(SM_LOG_WARNING, "blocked. wait for response");
        return 0;
    }

    std::string strUser;
    if (ComboBox_GetCurSelData(GetItem(IDC_1015)) == 0)
        strUser = GetItemText(IDC_1001);
    const BYTE byCategory = (BYTE)ComboBox_GetCurSelData(GetItem(IDC_1016));
    const std::string strBegin = DateTimePicker_FormatDateTimeString(GetItem(IDC_1002), GetItem(IDC_1003));
    const std::string strEnd = DateTimePicker_FormatDateTimeString(GetItem(IDC_1004), GetItem(IDC_1005));
    CMsg* pRequest = g_pSMNet->AllocMsg(QuerySMLog);
    *pRequest << strUser << byCategory << strBegin << strEnd;
    g_pSMNet->SendMsg(pRequest);
    m_bWaiting = true;
    return 0;
}

// 0x10025C90
LRESULT CSMLogWindow::OnCopy(WPARAM, LPARAM)
{
    const HWND hList = GetItem(IDC_1007);
    if (ListView_GetItemCount(hList))
    {
        std::string strText("UserName\tCatagory\tLog\tDateTime\r\n");
        const int nItems = ListView_GetItemCount(hList);
        for (int nItem = 0; nItem < nItems; ++nItem)
        {
            strText += ListView_GetItemTextString(hList, nItem, 0);
            for (int nColumn = 1; nColumn < 4; ++nColumn)
            {
                strText += '\t';
                strText += ListView_GetItemTextString(hList, nItem, nColumn);
            }
            strText += "\r\n";
        }
        Clipboard_SetText(strText.c_str());
        SMLog(SM_LOG_NOTIFY, "log data copy to clipboard");
    }
    else
        SMLog(SM_LOG_WARNING, "there is no data to copy to clipboard");
    return 0;
}

// 0x10025920
bool CSMLogWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
        return false;
    if (!pMassive)
        return true;
    if (pMassive->GetOpcode() != QuerySMLogReply)
        return false;
    ReadReply(*pMassive);
    return true;
}

// 0x10025F60
void CSMLogWindow::ReadReply(CMassiveMsg& reply)
{
    const HWND hList = GetItem(IDC_1007);
    ListView_DeleteAllItems(hList);
    m_bWaiting = false;

    BYTE byStatus;
    reply >> byStatus;
    if (byStatus == 2)
    {
        SMLog(SM_LOG_WARNING, "query SMLog failed");
        return;
    }

    int nCount = 0;
    BYTE byMore;
    for (reply >> byMore; byMore; reply >> byMore)
    {
        SMLogRow row;
        reply >> row;
        ++nCount;
        const int n = (int)ListView_AppendItemText(hList, "", 0);
        ListView_SetItemTextF(hList, n, 0, "%.*s", sizeof(row.szUser), row.szUser);
        ListView_SetItemTextF(hList, n, 1, "%s", CategoryName(row.byCategory));
        ListView_SetItemTextF(hList, n, 2, "%.*s", sizeof(row.szLog), row.szLog);
        ListView_SetItemTextF(hList, n, 3, "%s", Timestamp_Format(&row.time).c_str());
    }
    if (nCount == 100)
        SMLog(SM_LOG_WARNING, "query SMLOG count is limited : ^2100");
    SMLog(SM_LOG_NOTIFY, "^4%d^0 log found", nCount);
}
