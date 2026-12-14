#include "MainWindow.h"

#include <commctrl.h>
#include <string>

#include "BSLib/Util/DateTimeUtil.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "ConcurrentUserLog.h"
#include "resource.h"

using namespace ServerFramework;

// Column widths of the log list.
enum
{
    CUL_WIDTH_TIME      = 150,
    CUL_WIDTH_USERCOUNT = 200,
    CUL_WIDTH_SHARD     = 100,
};

// Item data of the "All Shards" item of the shard combo box.
static const WORD CUL_ALL_SHARDS = 0;

// 0x100011C0
CMainWindow::CMainWindow()
{
    memset(m_aHandler, 0, sizeof(m_aHandler));
}

// 0x10001250
CMainWindow::~CMainWindow()
{
}

// 0x100012A0
bool CMainWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_CONCURRENTUSERLOG, hParent))
        return false;
    m_hList = GetItem(IDC_LOG_LIST);
    m_hShard = GetItem(IDC_SHARD);
    m_hPeriod = GetItem(IDC_PERIOD);
    m_hBeginDate = GetItem(IDC_BEGIN_DATE);
    m_hBeginTime = GetItem(IDC_BEGIN_TIME);
    m_hEndDate = GetItem(IDC_END_DATE);
    m_hEndTime = GetItem(IDC_END_TIME);
    SetLocaleFont(m_hList, 12);
    SendMessageA(m_hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    AddAnchor(m_hList, 0xF);

    ComboBox_AddStringFmtWithData(m_hShard, CUL_ALL_SHARDS, "All Shards");
    CertShardList* pShardList = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShardList->begin(); it != pShardList->end(); ++it)
    {
        CERT_SHARD* pShard = *it;
        // The name goes through "%s" (the binary passes it as the format).
        ComboBox_AddStringFmtWithData(m_hShard, pShard->wID, "%s", pShard->szName);
    }
    SendMessageA(m_hShard, CB_SETCURSEL, 0, 0);

    // The period combo box gets no selection: "Query" sends CUL_PERIOD_HOUR until one is chosen.
    ComboBox_AddStringFmtWithData(m_hPeriod, CUL_PERIOD_HOUR, "Per Hour");
    ComboBox_AddStringFmtWithData(m_hPeriod, CUL_PERIOD_DAY, "Per Day");
    ComboBox_AddStringFmtWithData(m_hPeriod, CUL_PERIOD_WEEK, "Per Week");
    ComboBox_AddStringFmtWithData(m_hPeriod, CUL_PERIOD_MONTH, "Per Month");

    InsertMsgHandler(WM_SIZE, &CMainWindow::OnSize);
    InsertCommandHandler(IDC_QUERY, &CMainWindow::OnQuery);
    InsertCommandHandler(IDC_COPY_TO_CLIPBOARD, &CMainWindow::OnCopyToClipboard);
    Show(SW_SHOW);
    Update();
    m_aHandler[CUL_OP_QUERY_LOG_ACK] = &CMainWindow::OnQueryLogAck;
    m_nColumns = 0;
    return true;
}

// 0x100014C0
bool CMainWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
    {
        PFN_CUL_MSG_HANDLER pfnHandler = m_aHandler[pMsg->GetOpcode()];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(pMsg, NULL);
        return true;
    }
    if (pMassive)
    {
        PFN_CUL_MSG_HANDLER pfnHandler = m_aHandler[pMassive->m_wOpcode];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(NULL, pMassive);
    }
    return true;
}

// 0x10002470
void CMainWindow::EnableControls(bool bEnable)
{
    EnableItem(IDC_SHARD, bEnable);
    EnableItem(IDC_QUERY, bEnable);
    EnableItem(IDC_BEGIN_DATE, bEnable);
    EnableItem(IDC_BEGIN_TIME, bEnable);
    EnableItem(IDC_END_DATE, bEnable);
    EnableItem(IDC_END_TIME, bEnable);
    EnableItem(IDC_PERIOD, bEnable);
    EnableItem(IDC_LOG_LIST, bEnable);
    EnableItem(IDC_COPY_TO_CLIPBOARD, bEnable);
    EnableItem(IDC_RELOAD_STATISTICS, bEnable);
}

// 0x10001500
LRESULT CMainWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LayoutAnchors();
    return 0;
}

// 0x10001510: the controls stay disabled until the answer.
LRESULT CMainWindow::OnQuery(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    WORD wShardID = (WORD)ComboBox_GetCurSelData(m_hShard);
    BYTE byPeriod = (BYTE)ComboBox_GetCurSelData(m_hPeriod);
    std::string strBegin = DateTimePicker_FormatDateTimeString(m_hBeginDate, m_hBeginTime);
    std::string strEnd = DateTimePicker_FormatDateTimeString(m_hEndDate, m_hEndTime);
    CMsg* pMsg = g_pSMNet->AllocMsg(CUL_OP_QUERY_LOG);
    *pMsg << wShardID;
    *pMsg << byPeriod;
    *pMsg << strBegin.c_str();
    *pMsg << strEnd.c_str();
    g_pSMNet->SendMsg(pMsg);
    EnableControls(false);
    return 0;
}

// 0x100016B0 (a piece of the code after Create in the original, without its own function)
LRESULT CMainWindow::OnCopyToClipboard(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    ListView_CopyAllToClipboard(m_hList, m_nColumns);
    return 0;
}

// 0x100016D0: one shard: a row per record ("Begin Time", "End Time", "UserCount"). All shards:
// a row per begin time ("Begin Time", "End Time", a column per shard, "Total"), sorted by the
// text of the begin time.
void CMainWindow::OnQueryLogAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    BYTE byMore = 0;
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    for (int i = 0; i < m_nColumns; ++i)
        SendMessageA(m_hList, LVM_DELETECOLUMN, 0, 0);
    m_nColumns = 0;

    WORD wShardID;
    pMassive->Read(&wShardID, 2);
    if (wShardID != CUL_ALL_SHARDS)
    {
        ListView_InsertColumnA_2(m_hList, m_nColumns++, "Begin Time", CUL_WIDTH_TIME, 0);
        ListView_InsertColumnA_2(m_hList, m_nColumns++, "End Time", CUL_WIDTH_TIME, 0);
        ListView_InsertColumnA_2(m_hList, m_nColumns++, "UserCount", CUL_WIDTH_USERCOUNT, 0);
        pMassive->Read(&byMore, 1);
        while (byMore)
        {
            CUL_LOG_RECORD record;
            pMassive->Read(&record, sizeof(record));
            int nItem = (int)ListView_AppendItemText(m_hList, "", 0);
            ListView_SetItemTextF(m_hList, nItem, 0, "%s",
                                  Timestamp_Format(&record.tsBegin).c_str());
            ListView_SetItemTextF(m_hList, nItem, 1, "%s",
                                  Timestamp_Format(&record.tsEnd).c_str());
            ListView_SetItemTextF(m_hList, nItem, 2, "%d", record.dwUserCount);
            pMassive->Read(&byMore, 1);
        }
        EnableControls(true);
        return;
    }

    CulPeriodRowMap mapRow;
    pMassive->Read(&byMore, 1);
    while (byMore)
    {
        CUL_LOG_RECORD record;
        pMassive->Read(&record, sizeof(record));
        CulPeriodRowMap::iterator it = mapRow.find(Timestamp_Format(&record.tsBegin));
        if (it == mapRow.end())
        {
            CUL_PERIOD_ROW* pRow = new CUL_PERIOD_ROW;
            pRow->tsBegin = record.tsBegin;
            pRow->tsEnd = record.tsEnd;
            mapRow.insert(CulPeriodRowMap::value_type(Timestamp_Format(&record.tsBegin), pRow));
            it = mapRow.find(Timestamp_Format(&record.tsBegin));
        }
        // A record of an unknown shard is dropped; a second record of the same shard and
        // period keeps the first count.
        CERT_SHARD* pShard = g_pSMArch->FindShard(record.wShardID);
        if (pShard && pShard->wID)
        {
            it->second->mapUserCount.insert(
                std::map<WORD, DWORD>::value_type(record.wShardID, record.dwUserCount));
        }
        pMassive->Read(&byMore, 1);
    }

    ListView_InsertColumnA_2(m_hList, m_nColumns++, "Begin Time", CUL_WIDTH_TIME, 0);
    ListView_InsertColumnA_2(m_hList, m_nColumns++, "End Time", CUL_WIDTH_TIME, 0);
    bool bShardColumns = false;
    for (CulPeriodRowMap::iterator it = mapRow.begin(); it != mapRow.end(); ++it)
    {
        CUL_PERIOD_ROW* pRow = it->second;
        if (!bShardColumns)
        {
            // The shard columns are those of the first row only: a later row with other shards
            // writes its counts under the wrong headers (as in the original).
            for (std::map<WORD, DWORD>::iterator itCount = pRow->mapUserCount.begin();
                 itCount != pRow->mapUserCount.end(); ++itCount)
            {
                CERT_SHARD* pShard = g_pSMArch->FindShard(itCount->first);
                ListView_InsertColumnA_2(m_hList, m_nColumns++, pShard->szName,
                                         CUL_WIDTH_SHARD, 0);
            }
            ListView_InsertColumnA_2(m_hList, m_nColumns++, "Total", CUL_WIDTH_SHARD, 0);
            bShardColumns = true;
        }
        int nItem = (int)ListView_AppendItemText(m_hList, "", 0);
        ListView_SetItemTextF(m_hList, nItem, 0, "%s", Timestamp_Format(&pRow->tsBegin).c_str());
        ListView_SetItemTextF(m_hList, nItem, 1, "%s", Timestamp_Format(&pRow->tsEnd).c_str());
        int nColumn = 2;
        DWORD dwTotal = 0;
        for (std::map<WORD, DWORD>::iterator itCount = pRow->mapUserCount.begin();
             itCount != pRow->mapUserCount.end(); ++itCount)
        {
            dwTotal += itCount->second;
            ListView_SetItemTextF(m_hList, nItem, nColumn++, "%d", itCount->second);
        }
        ListView_SetItemTextF(m_hList, nItem, nColumn, "%d", dwTotal);
    }
    for (CulPeriodRowMap::iterator it = mapRow.begin(); it != mapRow.end(); ++it)
        delete it->second;
    EnableControls(true);
}
