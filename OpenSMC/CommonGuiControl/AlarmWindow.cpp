#include "AlarmWindow.h"
#include <commctrl.h>
#include <stdio.h>
#include <stdarg.h>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "user32.lib")

CAlarmWindow::CAlarmWindow()
    : m_hWnd(NULL), m_hList(NULL), m_bAlarm(0), m_bNoMoreAlarm(0), m_nProgress(0),
      m_dwBeepFreq(880), m_dwBeepDuration(120)
{
}

CAlarmWindow::CAlarmWindow(const CAlarmWindow& other)
    : m_hWnd(other.m_hWnd),
      m_hList(other.m_hList),
      m_bAlarm(other.m_bAlarm),
      m_bNoMoreAlarm(other.m_bNoMoreAlarm),
      m_nProgress(other.m_nProgress),
      m_dwBeepFreq(other.m_dwBeepFreq),
      m_dwBeepDuration(other.m_dwBeepDuration)
{
}

CAlarmWindow& CAlarmWindow::operator=(const CAlarmWindow& other)
{
    if (this != &other)
    {
        m_hWnd         = other.m_hWnd;
        m_hList        = other.m_hList;
        m_bAlarm       = other.m_bAlarm;
        m_bNoMoreAlarm = other.m_bNoMoreAlarm;
        m_nProgress    = other.m_nProgress;
    }
    return *this;
}

CAlarmWindow::~CAlarmWindow()
{
    Release();
}

bool CAlarmWindow::Create(HWND hParent, int nCtrlId)
{
    m_hList = CreateWindowExA(WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
        0, 0, 400, 200, hParent, (HMENU)(INT_PTR)nCtrlId, GetModuleHandleA(NULL), NULL);
    m_hWnd = hParent;
    return m_hList != NULL;
}

void CAlarmWindow::ListClear()
{
    if (m_hList)
        ListView_DeleteAllItems(m_hList);
}

void CAlarmWindow::Release()
{
    if (m_hList)
    {
        DestroyWindow(m_hList);
        m_hList = NULL;
    }
}

void CAlarmWindow::Alarm(int nEnable)
{
    SetAlarm(nEnable);
    if (nEnable && !m_bNoMoreAlarm)
        StartAlarm();
    else
        StopAlarm();
}

int CAlarmWindow::IsNoMoreAlarm() const
{
    return m_bNoMoreAlarm;
}

void CAlarmWindow::SetNoMoreAlarm(int nEnable)
{
    m_bNoMoreAlarm = nEnable;
}

void CAlarmWindow::EnableStopNoMoreAlarm(int) {}

void CAlarmWindow::InsertColumnToList(int nCol, const char* pszTitle, int nWidth, DWORD)
{
    if (!m_hList)
        return;
    LVCOLUMNA col = { 0 };
    col.mask    = LVCF_TEXT | LVCF_WIDTH;
    col.cx      = nWidth;
    col.pszText = const_cast<char*>(pszTitle);
    ListView_InsertColumn(m_hList, nCol, &col);
}

int CAlarmWindow::InsertItemToList(const char* pszText, LPARAM lParam)
{
    if (!m_hList)
        return -1;
    LVITEMA item = { 0 };
    item.mask    = LVIF_TEXT | LVIF_PARAM;
    item.iItem   = ListView_GetItemCount(m_hList);
    item.pszText = const_cast<char*>(pszText);
    item.lParam  = lParam;
    return ListView_InsertItem(m_hList, &item);
}

int CAlarmWindow::IsAlarmTrue() const { return m_bAlarm; }
LRESULT CAlarmWindow::OnNotify(WPARAM, LPARAM) { return 0; }
LRESULT CAlarmWindow::OnSize(WPARAM, LPARAM lParam)
{
    if (m_hList)
        MoveWindow(m_hList, 0, 0, LOWORD(lParam), HIWORD(lParam), TRUE);
    return 0;
}
LRESULT CAlarmWindow::OnStop(WPARAM, LPARAM) { StopAlarm(); return 0; }
LRESULT CAlarmWindow::OnStop_n_NoMoreAlarm(WPARAM, LPARAM) { StopAlarm(); SetNoMoreAlarm(1); return 0; }
LRESULT CAlarmWindow::OnTimer(WPARAM, LPARAM)
{
    if (m_bAlarm && !m_bNoMoreAlarm)
        Beep(m_dwBeepFreq, m_dwBeepDuration);
    return 0;
}

void CAlarmWindow::ProcessBeep(DWORD dwFreq, DWORD dwDuration)
{
    m_dwBeepFreq = dwFreq;
    m_dwBeepDuration = dwDuration;
    Beep(dwFreq, dwDuration);
}

void CAlarmWindow::ProcessProgress()
{
    m_nProgress = (m_nProgress + 10) % 100;
}
void CAlarmWindow::SetAlarm(int nEnable) { m_bAlarm = nEnable; }
void CAlarmWindow::SetCurrentTime()
{
    if (!m_hList)
        return;
    SYSTEMTIME st;
    GetLocalTime(&st);
    int nCount = ListView_GetItemCount(m_hList);
    if (nCount > 0)
        SetItemTextToList(nCount - 1, 0, "%04d-%02d-%02d %02d:%02d:%02d",
            st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
}

void __cdecl CAlarmWindow::SetItemTextToList(int nItem, int nSubItem, const char* pszFormat, ...)
{
    if (!m_hList || !pszFormat)
        return;
    char szBuf[512] = { 0 };
    va_list args;
    va_start(args, pszFormat);
    vsprintf_s(szBuf, sizeof(szBuf), pszFormat, args);
    va_end(args);
    ListView_SetItemText(m_hList, nItem, nSubItem, szBuf);
}

void CAlarmWindow::SetProgress(int nPos) { m_nProgress = nPos; }
void CAlarmWindow::StartAlarm()
{
    m_bAlarm = 1;
    Beep(m_dwBeepFreq, m_dwBeepDuration);
}
void CAlarmWindow::StopAlarm() { m_bAlarm = 0; }
