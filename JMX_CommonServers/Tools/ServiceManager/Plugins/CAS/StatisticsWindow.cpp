#include "StatisticsWindow.h"

#include <sqltypes.h>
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

// The controls of the dialog 111 whose IDs the other dialogs use for other controls.
enum
{
    IDC_ST_QUERY    = IDC_SE_TARGET_CHAR,       // 1044 "Query"
    IDC_ST_COPY     = IDC_PR_REFRESH_STATUS,    // 1046 "CopyToClipboard"
};

// The kinds of statistics (the item data of the combo box).
enum
{
    ST_KIND_YESTERDAY       = 0,
    ST_KIND_LAST_7_DAYS     = 1,
    ST_KIND_BY_HOUR         = 2,
    ST_KIND_BY_SHARD        = 3,
    ST_KIND_BY_CATEGORY     = 4,
    ST_KIND_BY_GM           = 5,
    ST_KIND_BY_GM_PROCESS   = 6,
};

// Longest period of "By Hour", in hours.
enum
{
    ST_BY_HOUR_MAX_HOURS = 168,
};

#pragma pack(push, 1)
// The rows of 0xB41A.
struct ST_ROW_CATEGORY      // 21 bytes: "Yesterday", "Last 7 Days", "By Category"
{
    BYTE    byCategory;     // +0
    DWORD   dwTotal;        // +1
    DWORD   dwNotProcessed; // +5
    DWORD   dwProcessing;   // +9
    DWORD   dwProcessed;    // +13
    DWORD   dwUnable;       // +17
};
struct ST_ROW_HOUR          // 52 bytes: "By Hour"
{
    TIMESTAMP_STRUCT    timeBegin;      // +0
    TIMESTAMP_STRUCT    timeEnd;        // +16
    DWORD               dwTotal;        // +32
    DWORD               dwNotProcessed; // +36
    DWORD               dwProcessing;   // +40
    DWORD               dwProcessed;    // +44
    DWORD               dwUnable;       // +48
};
struct ST_ROW_SHARD         // 22 bytes: "By Shard"
{
    WORD    wShardID;       // +0
    DWORD   dwTotal;        // +2
    DWORD   dwNotProcessed; // +6
    DWORD   dwProcessing;   // +10
    DWORD   dwProcessed;    // +14
    DWORD   dwUnable;       // +18
};
struct ST_ROW_GM            // 40 bytes: "By GM", "By GM Process"
{
    char    szGM[20];       // +0
    DWORD   dwTotal;        // +20
    DWORD   dwProcessed;    // +24
    DWORD   dwUnable;       // +28
    DWORD   dwOver2Hours;   // +32
    DWORD   dwOver1Hour;    // +36
};
#pragma pack(pop)

C_ASSERT(sizeof(ST_ROW_CATEGORY) == 21);
C_ASSERT(sizeof(ST_ROW_HOUR) == 52);
C_ASSERT(sizeof(ST_ROW_SHARD) == 22);
C_ASSERT(sizeof(ST_ROW_GM) == 40);

static const char* const s_apszKind[] =
{
    "Yesterday", "Last 7 Days", "By Hour", "By Shard", "By Category", "By GM", "By GM Process",
};

// 0x100113D0
CStatisticsWindow::CStatisticsWindow()
{
    m_nColumns = 0;
    m_hList = NULL;
    m_hKind = NULL;
}

// 0x10011460
CStatisticsWindow::~CStatisticsWindow()
{
}

// 0x100114B0
bool CStatisticsWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_STATISTICS, pParent))
        return false;
    InsertMsgHandler(WM_SIZE, &CStatisticsWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CStatisticsWindow::OnNotify);
    InsertCommandHandler(IDC_ST_CLEAR, &CStatisticsWindow::OnClear);
    InsertCommandHandler(IDC_ST_QUERY, &CStatisticsWindow::OnQuery);
    InsertCommandHandler(IDC_ST_COPY, &CStatisticsWindow::OnCopy);
    InsertCommandHandlerWithCode(this, IDC_CATEGORY, CBN_SELCHANGE,
                                 static_cast<PFN_WINDOW_HANDLER>(
                                     &CStatisticsWindow::OnKindChange));
    m_hList = GetItem(IDC_ST_LIST);
    m_hKind = GetItem(IDC_CATEGORY);
    AddAnchor(m_hList, 0xF);
    SendMessageA(m_hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    for (int i = ST_KIND_YESTERDAY; i <= ST_KIND_BY_GM_PROCESS; ++i)
        ComboBox_AddStringFmtWithData(m_hKind, i, s_apszKind[i]);
    ComboBox_SelectStringExact(m_hKind, "Yesterday");
    SetFocus(m_hKind);
    return true;
}

// 0x10012560
LRESULT CStatisticsWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LayoutAnchors();
    return 0;
}

// 0x10012570
LRESULT CStatisticsWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    if (wParam != IDC_ST_LIST || ((NMHDR*)lParam)->code != NM_CUSTOMDRAW)
        return 0;
    return CAS_ListCustomDraw(m_hWnd, (NMLVCUSTOMDRAW*)lParam);
}

// 0x10012010: the rows and the columns go.
LRESULT CStatisticsWindow::OnClear(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    for (int i = 0; i < m_nColumns; ++i)
        SendMessageA(m_hList, LVM_DELETECOLUMN, 0, 0);
    m_nColumns = 0;
    return 0;
}

// 0x10011640
void CStatisticsWindow::SetPeriod(int nDays, bool bToNow)
{
    CDateTime dtEnd = CDateTime::GetCurrent();
    if (!bToNow)
    {
        // The end of yesterday (the day 0 of a month is the last day of the previous one).
        int nYear = dtEnd.GetYear();
        int nMonth = dtEnd.GetMonth();
        int nDay = dtEnd.GetDay();
        dtEnd = CDateTime(DateTime_Make(nYear, nMonth, nDay - 1, 23, 59, 59, -1));
    }
    CDateTime dtBegin = dtEnd - CTimeSpan(nDays * 86400);
    SYSTEMTIME stBegin;
    SYSTEMTIME stEnd;
    dtBegin.GetAsSystemTime(stBegin);
    dtEnd.GetAsSystemTime(stEnd);
    Dlg_SetDateTimePickers(m_hWnd, IDC_BEGIN_DATE, IDC_BEGIN_TIME, &stBegin);
    Dlg_SetDateTimePickers(m_hWnd, IDC_END_DATE, IDC_END_TIME, &stEnd);
}

// 0x10012470: "Yesterday" and "Last 7 Days" fix the period, the others let it be chosen (from a
// day ago to now).
LRESULT CStatisticsWindow::OnKindChange(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    bool bEnable;
    switch (ComboBox_GetCurSelData(m_hKind))
    {
    case ST_KIND_YESTERDAY:
        SetPeriod(1, false);
        bEnable = false;
        break;
    case ST_KIND_LAST_7_DAYS:
        SetPeriod(7, false);
        bEnable = false;
        break;
    default:
        SetPeriod(1, true);
        bEnable = true;
        break;
    }
    EnableItem(IDC_BEGIN_DATE, bEnable);
    EnableItem(IDC_BEGIN_TIME, bEnable);
    EnableItem(IDC_END_DATE, bEnable);
    EnableItem(IDC_END_TIME, bEnable);
    return 0;
}

// 0x10012070: 0x741A {BYTE kind, string begin, string end}.
LRESULT CStatisticsWindow::OnQuery(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    if (MessageBoxA(m_hWnd,
                    "Statistics may take huge load for account database,\n"
                    "and in that case users hardly can login game.\n"
                    "\n"
                    "Proceed?",
                    "Warning", MB_YESNO | MB_ICONQUESTION) == IDNO)
        return 0;
    BYTE byKind = (BYTE)ComboBox_GetCurSelData(m_hKind);
    std::string strBegin = DateTimePicker_FormatDateTimeString(GetItem(IDC_BEGIN_DATE),
                                                               GetItem(IDC_BEGIN_TIME));
    std::string strEnd = DateTimePicker_FormatDateTimeString(GetItem(IDC_END_DATE),
                                                             GetItem(IDC_END_TIME));
    if (byKind == ST_KIND_BY_HOUR)
    {
        SYSTEMTIME stBegin;
        SYSTEMTIME stEnd;
        Dlg_GetDateTimeFromPickers(m_hWnd, IDC_BEGIN_DATE, IDC_BEGIN_TIME, &stBegin);
        Dlg_GetDateTimeFromPickers(m_hWnd, IDC_END_DATE, IDC_END_TIME, &stEnd);
        CDateTime dtEnd(stEnd, -1);
        CDateTime dtBegin(stBegin, -1);
        if ((dtEnd - dtBegin).GetTotalHours() > ST_BY_HOUR_MAX_HOURS)
        {
            MessageBoxA(m_hWnd,
                        "Too long period for [Statistics for hour]!\n"
                        "Maximum period of [Statistics for hour] is 1 week!",
                        "Limitation of Period", MB_ICONHAND);
            return 0;
        }
    }
    CMsg* pMsg = g_pSMNet->AllocMsg(CAS_OP_STATISTICS_REQ);
    *pMsg << byKind;
    *pMsg << strBegin.c_str();
    *pMsg << strEnd.c_str();
    g_pSMNet->SendMsg(pMsg);
    return 0;
}

// 0x10012410
LRESULT CStatisticsWindow::OnCopy(WPARAM /*wParam*/, LPARAM /*lParam*/)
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

// 0x10011730
void CStatisticsWindow::SetColumns(BYTE byKind)
{
    m_nColumns = 0;
    switch (byKind)
    {
    case ST_KIND_YESTERDAY:
    case ST_KIND_LAST_7_DAYS:
    case ST_KIND_BY_CATEGORY:
    case ST_KIND_BY_SHARD:
        ListView_InsertColumnA_2(m_hList, m_nColumns++,
                                 byKind == ST_KIND_BY_SHARD ? "Shard" : "Category", 100, 0);
        break;
    case ST_KIND_BY_HOUR:
        ListView_InsertColumnA_2(m_hList, m_nColumns++, "Begin", 200, 0);
        ListView_InsertColumnA_2(m_hList, m_nColumns++, "End", 200, 0);
        break;
    case ST_KIND_BY_GM:
    case ST_KIND_BY_GM_PROCESS:
        ListView_InsertColumnA_2(m_hList, m_nColumns++, "ProcessedGM", 100, 0);
        ListView_InsertColumnA_2(m_hList, m_nColumns++, "Total Processed", 100, 0);
        ListView_InsertColumnA_2(m_hList, m_nColumns++, "Processed", 100, 0);
        ListView_InsertColumnA_2(m_hList, m_nColumns++, "UnableToProcess", 100, 0);
        ListView_InsertColumnA_2(m_hList, m_nColumns++, "Over 2Hours", 100, 0);
        ListView_InsertColumnA_2(m_hList, m_nColumns++, "Over 1Hour", 100, 0);
        return;
    default:
        return;
    }
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "Total Issued", 100, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "Processed", 100, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "UnableToProcess", 100, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "Processing", 100, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "NOT Processed", 100, 0);
}

// 0x10011980
void CStatisticsWindow::OnStatisticsAck(CMassiveMsg* pMassive)
{
    OnClear(0, 0);
    BYTE byKind;
    pMassive->Read(&byKind, 1);
    SetColumns(byKind);
    int nCount = 0;
    BYTE byMore;
    switch (byKind)
    {
    case ST_KIND_YESTERDAY:
    case ST_KIND_LAST_7_DAYS:
    case ST_KIND_BY_CATEGORY:
        pMassive->Read(&byMore, 1);
        while (byMore)
        {
            ST_ROW_CATEGORY row;
            pMassive->Read(&row, sizeof(row));
            ++nCount;
            int nItem = (int)ListView_AppendItemText(m_hList, "", 0);
            ListView_SetItemTextF(m_hList, nItem, 0, "%s",
                                  CAS_GetCategoryName(row.byCategory).c_str());
            ListView_SetItemTextF(m_hList, nItem, 1, "%d", row.dwTotal);
            ListView_SetItemTextF(m_hList, nItem, 2, "%d", row.dwProcessed);
            ListView_SetItemTextF(m_hList, nItem, 3, "%d", row.dwUnable);
            ListView_SetItemTextF(m_hList, nItem, 4, "%d", row.dwProcessing);
            ListView_SetItemTextF(m_hList, nItem, 5, "^2%d^0", row.dwNotProcessed);
            pMassive->Read(&byMore, 1);
        }
        break;
    case ST_KIND_BY_HOUR:
        pMassive->Read(&byMore, 1);
        while (byMore)
        {
            ST_ROW_HOUR row;
            pMassive->Read(&row, sizeof(row));
            ++nCount;
            int nItem = (int)ListView_AppendItemText(m_hList, "", 0);
            ListView_SetItemTextF(m_hList, nItem, 0, "%s",
                                  Timestamp_Format(&row.timeBegin).c_str());
            ListView_SetItemTextF(m_hList, nItem, 1, "%s",
                                  Timestamp_Format(&row.timeEnd).c_str());
            ListView_SetItemTextF(m_hList, nItem, 2, "%d", row.dwTotal);
            ListView_SetItemTextF(m_hList, nItem, 3, "%d", row.dwProcessed);
            ListView_SetItemTextF(m_hList, nItem, 4, "%d", row.dwUnable);
            ListView_SetItemTextF(m_hList, nItem, 5, "%d", row.dwProcessing);
            ListView_SetItemTextF(m_hList, nItem, 6, "^1%d^0", row.dwNotProcessed);
            pMassive->Read(&byMore, 1);
        }
        break;
    case ST_KIND_BY_SHARD:
        pMassive->Read(&byMore, 1);
        while (byMore)
        {
            ST_ROW_SHARD row;
            pMassive->Read(&row, sizeof(row));
            ++nCount;
            int nItem = (int)ListView_AppendItemText(m_hList, "", 0);
            ListView_SetItemTextF(m_hList, nItem, 0, "%s",
                                  CAS_GetShardName(row.wShardID).c_str());
            ListView_SetItemTextF(m_hList, nItem, 1, "%d", row.dwTotal);
            ListView_SetItemTextF(m_hList, nItem, 2, "%d", row.dwProcessed);
            ListView_SetItemTextF(m_hList, nItem, 3, "%d", row.dwUnable);
            ListView_SetItemTextF(m_hList, nItem, 4, "%d", row.dwProcessing);
            ListView_SetItemTextF(m_hList, nItem, 5, "^1%d^0", row.dwNotProcessed);
            pMassive->Read(&byMore, 1);
        }
        break;
    case ST_KIND_BY_GM:
    case ST_KIND_BY_GM_PROCESS:
        pMassive->Read(&byMore, 1);
        while (byMore)
        {
            ST_ROW_GM row;
            pMassive->Read(&row, sizeof(row));
            ++nCount;
            int nItem = (int)ListView_AppendItemText(m_hList, "", 0);
            // The GM name goes through a terminated copy (the binary shows the unterminated
            // field of the message).
            char szGM[sizeof(row.szGM) + 1];
            memcpy(szGM, row.szGM, sizeof(row.szGM));
            szGM[sizeof(row.szGM)] = 0;
            ListView_SetItemTextF(m_hList, nItem, 0, "%s", szGM);
            ListView_SetItemTextF(m_hList, nItem, 1, "%d", row.dwTotal);
            ListView_SetItemTextF(m_hList, nItem, 2, "%d", row.dwProcessed);
            ListView_SetItemTextF(m_hList, nItem, 3, "%d", row.dwUnable);
            ListView_SetItemTextF(m_hList, nItem, 4, "^1%d^0", row.dwOver2Hours);
            ListView_SetItemTextF(m_hList, nItem, 5, "^2%d^0", row.dwOver1Hour);
            pMassive->Read(&byMore, 1);
        }
        break;
    default:
        SMLog(SM_LOG_WARNING, "Unknown statistics category!");
        return;
    }
    SMLog(SM_LOG_NOTIFY, "%d statistics data received", nCount);
}
