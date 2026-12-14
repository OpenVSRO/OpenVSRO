#include "AlarmWindow.h"

#include <commctrl.h>
#include <mmsystem.h>
#include <stdarg.h>
#include <stdio.h>
#include <string>

#include "BSLib/Util/DateTimeUtil.h"
#include "ServerFramework/GdiUtil.h"
#include "ServerControl.h"
#include "resource.h"

using namespace ServerFramework;

enum
{
    ALARM_TIMER_ID          = 100,
    ALARM_TIMER_ELAPSE      = 1000,
    ALARM_BEEP_FREQUENCY    = 1000,
    ALARM_BEEP_STEP         = 25,
    ALARM_BEEP_DURATION     = 300,
};

// The list columns.
enum
{
    ALARM_COLUMN_ID,
    ALARM_COLUMN_SHARD,
    ALARM_COLUMN_MODULE,
    ALARM_COLUMN_DESCRIPTION,
    ALARM_COLUMN_TIME,
};

// 0x10014710 (2009 framework, not in the port's 2008 GdiUtil): the formatted text (4 KB) as the
// text of a list view cell.
static LRESULT ListView_SetItemTextF(HWND hList, int nItem, int nSubItem, const char* pszFormat,
                                     ...)
{
    char szText[4096];
    va_list args;
    va_start(args, pszFormat);
    int nLen = _vsnprintf_s(szText, sizeof(szText), sizeof(szText) - 1, pszFormat, args);
    va_end(args);
    if (nLen < 0 || nLen >= (int)sizeof(szText) - 1)
        szText[sizeof(szText) - 1] = 0;

    LVITEMA item;
    memset(&item, 0, sizeof(item));
    item.mask = LVIF_TEXT;
    item.iItem = nItem;
    item.iSubItem = nSubItem;
    item.pszText = szText;
    item.cchTextMax = (int)strlen(szText);
    return SendMessageA(hList, LVM_SETITEMA, 0, (LPARAM)&item);
}

// 0x10001000
CAlarmWindow::CAlarmWindow()
{
    m_bAlarm = FALSE;
    m_bNoMoreAlarm = FALSE;
}

// 0x100010F0
CAlarmWindow::~CAlarmWindow()
{
}

// 0x10001160
bool CAlarmWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_ALARM, hParent))
        return false;
    m_hProgress = GetItem(IDC_ALARM_PROGRESS);
    m_hList = GetItem(IDC_ALARM_LIST);
    AddAnchor(GetItem(IDC_ALARM_TIME_LABEL), 9);
    AddAnchor(GetItem(IDC_ALARM_TIME), 9);
    AddAnchor(GetItem(IDC_ALARM_STOP_NO_MORE), 0xA);
    AddAnchor(GetItem(IDOK), 0xA);
    AddAnchor(GetItem(IDC_ALARM_PROGRESS), 0xB);
    AddAnchor(m_hList, 0xF);
    InsertMsgHandler(WM_TIMER, &CAlarmWindow::OnTimer);
    InsertMsgHandler(WM_SIZE, &CAlarmWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CAlarmWindow::OnNotify);
    // The "Stop" button: the virtual OnOK (a vcall thunk in the original).
    InsertCommandHandler(IDOK, &CWin32Dialog::OnOK);
    InsertCommandHandler(IDC_ALARM_STOP_NO_MORE, &CAlarmWindow::OnStop_n_NoMoreAlarm);
    SendMessageA(m_hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    ListView_InsertColumnA_2(m_hList, ALARM_COLUMN_ID, "ID", 80, LVCFMT_LEFT);
    ListView_InsertColumnA_2(m_hList, ALARM_COLUMN_SHARD, "Shard", 150, LVCFMT_LEFT);
    ListView_InsertColumnA_2(m_hList, ALARM_COLUMN_MODULE, "Module", 150, LVCFMT_LEFT);
    ListView_InsertColumnA_2(m_hList, ALARM_COLUMN_DESCRIPTION, "Description", 150, LVCFMT_LEFT);
    ListView_InsertColumnA_2(m_hList, ALARM_COLUMN_TIME, "Time", 250, LVCFMT_LEFT);
    Show(SW_HIDE);
    Update();
    return true;
}

// 0x10001330
LRESULT CAlarmWindow::OnOK(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    StopAlarm();
    return 0;
}

// 0x10001340
LRESULT CAlarmWindow::OnStop_n_NoMoreAlarm(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    StopAlarm();
    m_bNoMoreAlarm = TRUE;
    return 0;
}

// 0x10001360
void CAlarmWindow::Alarm(WORD wBodyID, BOOL bOn, const char* pszFormat, ...)
{
    if (m_bNoMoreAlarm)
        return;

    char szDesc[MAX_PATH];
    char szModule[MAX_PATH];
    memset(szDesc, 0, sizeof(szDesc));
    memset(szModule, 0, sizeof(szModule));
    if (wBodyID && pszFormat)
    {
        va_list args;
        va_start(args, pszFormat);
        vsprintf_s(szDesc, sizeof(szDesc), pszFormat, args);
        va_end(args);
        SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
        if (!pBody)
        {
            SMLog(SM_LOG_FATAL, "cannot alarm : invalid server body %d", wBodyID);
            return;
        }
        strcpy_s(szModule, sizeof(szModule), pBody->pModule->szName);
    }

    if (m_bAlarm)
    {
        if (bOn)
        {
            if (wBodyID > 0 && pszFormat)
                InsertAlarmItem(wBodyID, szModule, szDesc);
            return;
        }
    }
    else if (bOn)
    {
        StartAlarm();
        InsertAlarmItem(wBodyID, szModule, szDesc);
        m_bAlarm = bOn;
        return;
    }
    if (m_bAlarm == TRUE && !bOn)
        StopAlarm();
    m_bAlarm = bOn;
}

// 0x100014D0
void CAlarmWindow::StartAlarm()
{
    SetTimer(m_hWnd, ALARM_TIMER_ID, ALARM_TIMER_ELAPSE, NULL);
    PlaySoundA(MAKEINTRESOURCEA(IDR_WAVE_ALARM), m_hInstance,
               SND_RESOURCE | SND_ASYNC | SND_LOOP);
    m_nProgress = 0;
    SendMessageA(m_hProgress, PBM_SETPOS, 0, 0);
    SYSTEMTIME stNow;
    GetLocalTime(&stNow);
    std::string strTime = Time_FormatLocalDateTime(&stNow);
    SetItemText(IDC_ALARM_TIME, strTime.c_str());
    m_dwBeepFrequency = ALARM_BEEP_FREQUENCY;
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    Show(SW_SHOWNORMAL);
}

// 0x100015F0
void CAlarmWindow::StopAlarm()
{
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    m_setAlarmBody.clear();
    KillTimer(m_hWnd, ALARM_TIMER_ID);
    PlaySoundA(NULL, NULL, 0);
    Show(SW_HIDE);
    m_bAlarm = FALSE;
}

// 0x10001660
bool CAlarmWindow::InsertAlarmItem(WORD wBodyID, const char* pszModule, const char* pszDesc)
{
    if (m_setAlarmBody.find(wBodyID) != m_setAlarmBody.end())
        return true;

    SERVER_BODY* pBody = g_pSMArch->FindServerBody(wBodyID);
    int nItem = (int)ListView_AppendItemText(m_hList, pszModule, (LPARAM)pBody);
    ListView_SetItemTextF(m_hList, nItem, ALARM_COLUMN_ID, "%d", wBodyID);
    ListView_SetItemTextF(m_hList, nItem, ALARM_COLUMN_SHARD, "%s",
                          pBody->pShard ? pBody->pShard->szName : "###");
    // The texts go through "%s" (the binary passes them as the format).
    ListView_SetItemTextF(m_hList, nItem, ALARM_COLUMN_MODULE, "%s", pszModule);
    ListView_SetItemTextF(m_hList, nItem, ALARM_COLUMN_DESCRIPTION, "%s", pszDesc);
    SYSTEMTIME stNow;
    GetLocalTime(&stNow);
    std::string strTime = Time_FormatLocalDateTime(&stNow);
    ListView_SetItemTextF(m_hList, nItem, ALARM_COLUMN_TIME, "%s", strTime.c_str());
    m_setAlarmBody.insert(wBodyID);
    return false;
}

// 0x10001820
LRESULT CAlarmWindow::OnTimer(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    if (++m_nProgress > 100)
        m_nProgress = 0;
    SendMessageA(m_hProgress, PBM_SETPOS, m_nProgress, 0);
    SYSTEMTIME stNow;
    GetLocalTime(&stNow);
    std::string strTime = Time_FormatLocalDateTime(&stNow);
    SetItemText(IDC_ALARM_TIME, strTime.c_str());
    Beep(m_dwBeepFrequency, ALARM_BEEP_DURATION);
    m_dwBeepFrequency += ALARM_BEEP_STEP;
    return 0;
}

// 0x10001930
LRESULT CAlarmWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LayoutAnchors();
    return 0;
}

// 0x10001940
LRESULT CAlarmWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    NMLVCUSTOMDRAW* pDraw = (NMLVCUSTOMDRAW*)lParam;
    if (wParam != IDC_ALARM_LIST || pDraw->nmcd.hdr.code != NM_CUSTOMDRAW)
        return 0;
    DWORD dwStage = pDraw->nmcd.dwDrawStage;
    if (dwStage == CDDS_PREPAINT || dwStage == CDDS_ITEMPREPAINT)
        return CDRF_NOTIFYITEMDRAW;
    if (dwStage != (CDDS_ITEMPREPAINT | CDDS_SUBITEM))
        return 0;

    char szText[MAX_PATH];
    LVITEMA item;
    memset(&item, 0, sizeof(item));
    item.mask = LVIF_TEXT | LVIF_PARAM | LVIF_STATE;
    item.iItem = (int)pDraw->nmcd.dwItemSpec;
    item.iSubItem = pDraw->iSubItem;
    item.pszText = szText;
    item.cchTextMax = MAX_PATH;
    SendMessageA(m_hList, LVM_GETITEMA, 0, (LPARAM)&item);

    RECT rc;
    rc.top = item.iSubItem;
    rc.left = LVIR_BOUNDS;
    SendMessageA(m_hList, LVM_GETSUBITEMRECT, item.iItem, (LPARAM)&rc);
    if (SendMessageA(m_hList, LVM_GETITEMSTATE, item.iItem, LVIS_SELECTED))
        Gdi_DrawRectFillOutline(pDraw->nmcd.hdc, &rc, RGB(255, 255, 200), RGB(255, 255, 200));
    else
        Gdi_DrawRectFillOutline(pDraw->nmcd.hdc, &rc, RGB(255, 255, 255), RGB(255, 255, 255));

    int nSubItem = pDraw->iSubItem;
    if (nSubItem == ALARM_COLUMN_SHARD || nSubItem == ALARM_COLUMN_MODULE ||
        nSubItem == ALARM_COLUMN_DESCRIPTION)
        SetTextColor(pDraw->nmcd.hdc, RGB(255, 0, 0));
    else
        SetTextColor(pDraw->nmcd.hdc, RGB(0, 0, 0));
    // The texts go through "%s" (the binary passes them as the format).
    Gdi_TextOutf(pDraw->nmcd.hdc, rc.left, rc.top, 0, "%s", szText);
    SetTextColor(pDraw->nmcd.hdc, RGB(0, 0, 0));
    return CDRF_SKIPDEFAULT;
}
