#include "ScheduleLog.h"

#include <commctrl.h>
#include <stdio.h>
#include <string.h>

#include "BSLib/Util/DateTimeUtil.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "ScheduleData.h"
#include "SR_Scheduler.h"
#include "resource.h"

using namespace ServerFramework;

// Columns of the log list.
enum
{
    SL_COLUMN_LOG_IDX           = 0,
    SL_COLUMN_SERVER_TYPE       = 1,
    SL_COLUMN_SERVER_BODY_ID    = 2,
    SL_COLUMN_DEFINE_NAME       = 3,
    SL_COLUMN_SCHEDULE_IDX      = 4,
    SL_COLUMN_OCCURRENCE_TYPE   = 5,
    SL_COLUMN_OCCURRENCE_TIME   = 6,
    SL_COLUMN_COUNT             = 7,
};

// The relay of the division manager to a body.
static const WORD SL_OP_RELAY_TO_BODY = 0x7203;

// SERVER_BODY::nState from which the shard's manager takes the request.
static const int SL_BODY_STATE_READY = 4;

// "%02d-%02d-%02d %02d:%02d:%02d" of the time (sprintf_s into 128 characters), inlined twice
// in OnQuery.
static std::string FormatRangeTime(const SYSTEMTIME* pTime)
{
    char szText[0x80];
    memset(szText, 0, sizeof(szText));
    sprintf_s(szText, sizeof(szText), "%02d-%02d-%02d %02d:%02d:%02d", (short)pTime->wYear,
              pTime->wMonth, pTime->wDay, pTime->wHour, pTime->wMinute, pTime->wSecond);
    return std::string(szText);
}

// 0x100069B0
CScheduleLog::CScheduleLog()
{
    memset(m_aHandler, 0, sizeof(m_aHandler));
}

// 0x10006A40
CScheduleLog::~CScheduleLog()
{
}

// 0x10006A90
bool CScheduleLog::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_SCHEDULE_LOG, pParent))
        return false;
    Init();
    Show(SW_SHOW);
    Update();
    return true;
}

// 0x10006B10: "Copy To Clipboard" keeps its place when the page is resized.
bool CScheduleLog::Init()
{
    m_hShard = GetItem(IDC_SL_SHARD);
    AddAnchor(m_hShard, 5);
    ShowWindow(m_hShard, SW_SHOW);
    static const int s_anAnchored[] =
    {
        IDC_SL_BEGIN_DATE, IDC_SL_BEGIN_TIME, IDC_SL_END_DATE, IDC_SL_END_TIME, IDC_SL_QUERY,
    };
    for (int i = 0; i < sizeof(s_anAnchored) / sizeof(s_anAnchored[0]); ++i)
    {
        HWND hControl = GetItem(s_anAnchored[i]);
        AddAnchor(hControl, 5);
        ShowWindow(hControl, SW_SHOW);
    }
    m_hList = GetItem(IDC_SL_LOG_LIST);
    AddAnchor(m_hList, 0xF);
    SendMessageA(m_hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    ShowWindow(m_hList, SW_SHOW);
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    ListView_InsertColumnA_2(m_hList, SL_COLUMN_LOG_IDX, "Log Idx", 70, 0);
    ListView_InsertColumnA_2(m_hList, SL_COLUMN_SERVER_TYPE, "Server Type", 130, 0);
    ListView_InsertColumnA_2(m_hList, SL_COLUMN_SERVER_BODY_ID, "ServerBodyID", 100, 0);
    ListView_InsertColumnA_2(m_hList, SL_COLUMN_DEFINE_NAME, "Schedule Define Name", 300, 0);
    ListView_InsertColumnA_2(m_hList, SL_COLUMN_SCHEDULE_IDX, "Schedule Idx", 100, 0);
    ListView_InsertColumnA_2(m_hList, SL_COLUMN_OCCURRENCE_TYPE, "Occurrence Type", 120, 0);
    ListView_InsertColumnA_2(m_hList, SL_COLUMN_OCCURRENCE_TIME, "Occurrence Time", 150, 0);
    InsertMsgHandler(WM_SIZE, &CScheduleLog::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CScheduleLog::OnNotify);
    InsertCommandHandler(IDC_SL_QUERY, &CScheduleLog::OnQuery);
    InsertCommandHandler(IDC_SL_COPY_TO_CLIPBOARD, &CScheduleLog::OnCopyToClipboard);
    m_aHandler[SH_OP_SCHEDULE_LOG_ACK] = &CScheduleLog::OnScheduleLogAck;
    FillShardCombo();
    return true;
}

// 0x10006AD0
bool CScheduleLog::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
    {
        PFN_SH_LOG_MSG_HANDLER pfnHandler = m_aHandler[pMsg->GetOpcode()];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(pMsg, NULL);
        return true;
    }
    if (pMassive)
    {
        PFN_SH_LOG_MSG_HANDLER pfnHandler = m_aHandler[pMassive->m_wOpcode];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(NULL, pMassive);
    }
    return true;
}

// 0x10006FB0
void CScheduleLog::FillShardCombo()
{
    CertShardList* pShardList = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShardList->begin(); it != pShardList->end(); ++it)
    {
        CERT_SHARD* pShard = *it;
        // The name goes through "%s" (the binary passes it as the format).
        ComboBox_AddStringFmtWithData(m_hShard, pShard->wID, "%s", pShard->szName);
    }
    ShowWindow(m_hShard, SW_SHOW);
}

// 0x10006D40
WORD CScheduleLog::GetShardManagerID()
{
    WORD wShardID = (WORD)ComboBox_GetCurSelData(m_hShard);
    CERT_SHARD* pShard = g_pSMArch->FindShard(wShardID);
    if (!pShard)
        return 0;
    return pShard->wManagerID;
}

// 0x10006D80
LRESULT CScheduleLog::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LayoutAnchors();
    return 0;
}

// 0x10006D90 (a piece of the code after OnSize in the original, without its own function)
LRESULT CScheduleLog::OnNotify(WPARAM wParam, LPARAM lParam)
{
    if (wParam == IDC_SL_LOG_LIST && ((NMHDR*)lParam)->code == NM_CUSTOMDRAW)
        return Schedule_OnListCustomDraw(m_hWnd, (NMLVCUSTOMDRAW*)lParam);
    return 0;
}

// 0x10007020: "Query" stays disabled until the answer.
LRESULT CScheduleLog::OnQuery(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    WORD wManagerID = GetShardManagerID();
    if (!wManagerID)
    {
        SMLog(SM_LOG_FATAL, "^2Shard is not clicked !!");
        return 0;
    }
    SYSTEMTIME st;
    Dlg_GetDateTimeFromPickers(m_hWnd, IDC_SL_BEGIN_DATE, IDC_SL_BEGIN_TIME, &st);
    SYSTEMTIME stFrom = st;
    Dlg_GetDateTimeFromPickers(m_hWnd, IDC_SL_END_DATE, IDC_SL_END_TIME, &st);
    std::string strFrom = FormatRangeTime(&stFrom);
    std::string strTo = FormatRangeTime(&st);
    SERVER_BODY* pBody = g_pSMArch->FindServerBody(wManagerID);
    if (!pBody)
    {
        SMLog(SM_LOG_FATAL | 1, "Not found Shard");
        return 0;
    }
    if (pBody->nState < SL_BODY_STATE_READY)
    {
        SMLog(SM_LOG_FATAL, "^2Shard do not ready, Wait for some minutes and Retry !! ");
        return 0;
    }
    CMsg* pMsg = g_pSMNet->AllocMsg(SL_OP_RELAY_TO_BODY);
    *pMsg << wManagerID;
    *pMsg << (WORD)SH_OP_SCHEDULE_LOG;
    *pMsg << strFrom;
    *pMsg << strTo;
    g_pSMNet->SendMsg(pMsg);
    EnableItem(IDC_SL_QUERY, false);
    return 0;
}

// 0x10007420
LRESULT CScheduleLog::OnCopyToClipboard(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    ListView_CopyAllToClipboard(m_hList, SL_COLUMN_COUNT);
    SMLog(SM_LOG_WARNING, "Data Copy is Successed !!");
    return 0;
}

// 0x10007450
void CScheduleLog::OnScheduleLogAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    char szText[0x80];
    BYTE byMore = 0;
    BYTE byResult = 0;
    memset(szText, 0, sizeof(szText));
    SH_SCHEDULE_LOG_ROW row;
    pMassive->Read(&byResult, 1);
    pMassive->Read(&byMore, 1);
    if (byResult != 1)
    {
        // "Query" is enabled again (the original leaves it disabled).
        SMLog(SM_LOG_FATAL, "^2Result is Failed !! ");
        EnableItem(IDC_SL_QUERY, true);
        return;
    }
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    while (byMore)
    {
        // The plain fields are cleared one by one (the binary memsets the row over its three
        // strings and leaks a text longer than 15 characters).
        row.dwLogIdx = 0;
        row.dwServerBodyID = 0;
        row.dwScheduleIdx = 0;
        memset(&row.tsOccurrence, 0, sizeof(row.tsOccurrence));
        pMassive->Read(&row.dwLogIdx, 4);
        ReadMassiveString(pMassive, row.strServerType);
        pMassive->Read(&row.dwServerBodyID, 4);
        ReadMassiveString(pMassive, row.strDefineName);
        pMassive->Read(&row.dwScheduleIdx, 4);
        ReadMassiveString(pMassive, row.strOccurrenceType);
        pMassive->Read(&row.tsOccurrence, sizeof(row.tsOccurrence));
        int nItem = (int)ListView_AppendItemText(m_hList, "", 0);
        sprintf_s(szText, sizeof(szText), "%d", row.dwLogIdx);
        ListView_SetItemTextF(m_hList, nItem, SL_COLUMN_LOG_IDX, szText);
        // The texts go through "%s" (the binary passes them as the format).
        ListView_SetItemTextF(m_hList, nItem, SL_COLUMN_SERVER_TYPE,
                              "%s", row.strServerType.c_str());
        sprintf_s(szText, sizeof(szText), "%d", row.dwServerBodyID);
        ListView_SetItemTextF(m_hList, nItem, SL_COLUMN_SERVER_BODY_ID, "%s", szText);
        ListView_SetItemTextF(m_hList, nItem, SL_COLUMN_DEFINE_NAME,
                              "%s", row.strDefineName.c_str());
        sprintf_s(szText, sizeof(szText), "%d", row.dwScheduleIdx);
        ListView_SetItemTextF(m_hList, nItem, SL_COLUMN_SCHEDULE_IDX, "%s", szText);
        ListView_SetItemTextF(m_hList, nItem, SL_COLUMN_OCCURRENCE_TYPE,
                              "%s", row.strOccurrenceType.c_str());
        ListView_SetItemTextF(m_hList, nItem, SL_COLUMN_OCCURRENCE_TIME,
                              "%s", Timestamp_Format(&row.tsOccurrence).c_str());
        pMassive->Read(&byMore, 1);
    }
    EnableItem(IDC_SL_QUERY, true);
}
