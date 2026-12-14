#include "AlarmWindow.h"
#include "resource.h"

#include <commctrl.h>
#include <mmsystem.h>
#include <stdarg.h>
#include <stdio.h>

namespace
{
    const WORD AlarmDialog = 101;
    const WORD AlarmSound = 102;
    const UINT AlarmTimer = 100;
}

// 0x10001570
CAlarmWindow::CAlarmWindow() : m_alarm(0), m_noMoreAlarm(0), m_progressEnabled(0)
{
}

// 0x100012C0
CAlarmWindow::CAlarmWindow(const CAlarmWindow& other)
    : CWin32Dialog(other), m_alarm(other.m_alarm), m_noMoreAlarm(other.m_noMoreAlarm),
      m_progressEnabled(other.m_progressEnabled), m_list(other.m_list),
      m_progress(other.m_progress), m_stopNoMore(other.m_stopNoMore),
      m_progressPosition(other.m_progressPosition), m_frequency(other.m_frequency)
{
}

// 0x100015A0, deleting destructor 0x100013D0
CAlarmWindow::~CAlarmWindow()
{
}

// 0x10001350
CAlarmWindow& CAlarmWindow::operator=(const CAlarmWindow& other)
{
    CWin32Dialog::operator=(other);
    m_alarm = other.m_alarm;
    m_noMoreAlarm = other.m_noMoreAlarm;
    m_progressEnabled = other.m_progressEnabled;
    m_list = other.m_list;
    m_progress = other.m_progress;
    m_stopNoMore = other.m_stopNoMore;
    m_progressPosition = other.m_progressPosition;
    m_frequency = other.m_frequency;
    return *this;
}

// 0x100015B0
bool CAlarmWindow::Create(HWND parent, int progressEnabled)
{
    if (!CWin32Dialog::Create(GetModuleHandleA("CommonGUIControl"), AlarmDialog, parent))
        return false;

    m_progressEnabled = progressEnabled;
    m_progress = GetItem(IDC_1006);
    m_list = GetItem(IDC_1003);
    m_stopNoMore = GetItem(IDC_1002);
    AddAnchor(GetItem(IDC_1004), 0x09);
    AddAnchor(GetItem(IDC_1005), 0x09);
    AddAnchor(GetItem(IDC_1002), 0x0A);
    AddAnchor(GetItem(IDC_1001), 0x0A);
    AddAnchor(GetItem(IDC_1006), 0x0B);
    AddAnchor(m_list, 0x0F);
    InsertMsgHandler(WM_TIMER, &CAlarmWindow::OnTimer);
    InsertMsgHandler(WM_SIZE, &CAlarmWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CAlarmWindow::OnNotify);
    InsertCommandHandler(IDC_1001, &CAlarmWindow::OnStop);
    InsertCommandHandler(IDC_1002, &CAlarmWindow::OnStop_n_NoMoreAlarm);
    SendMessageA(m_list, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    Show(SW_HIDE);
    Update();
    return true;
}

// 0x100012B0 (both slots share the same body)
void CAlarmWindow::Release()
{
}

void CAlarmWindow::ListClear()
{
}

// 0x100017E0
void CAlarmWindow::Alarm(int enabled)
{
    if (m_noMoreAlarm == 1 || (m_alarm == 1 && enabled == 1))
        return;
    if (m_alarm == 0 && enabled == 1)
        StartAlarm();
    else if (m_alarm == 1 && enabled == 0)
        StopAlarm();
    m_alarm = enabled;
}

// 0x10001250
int CAlarmWindow::IsNoMoreAlarm() const
{
    return m_noMoreAlarm;
}

// 0x10001260
void CAlarmWindow::SetNoMoreAlarm(int disabled)
{
    m_noMoreAlarm = disabled;
}

// 0x10001270
void CAlarmWindow::EnableStopNoMoreAlarm(int enabled)
{
    EnableWindow(m_stopNoMore, enabled);
}

// 0x10001290
int CAlarmWindow::IsAlarmTrue() const
{
    return m_alarm;
}

// 0x100012A0
void CAlarmWindow::SetAlarm(int enabled)
{
    m_alarm = enabled;
}

// 0x10001830
void CAlarmWindow::StartAlarm()
{
    SetTimer(m_hWnd, AlarmTimer, 1000, NULL);
    PlaySoundA(MAKEINTRESOURCEA(AlarmSound), m_hInstance,
               SND_RESOURCE | SND_ASYNC | SND_LOOP);
    SetProgress(1);
    SetCurrentTime();
    m_frequency = 1000;
    SendMessageA(m_list, LVM_DELETEALLITEMS, 0, 0);
    Show(SW_SHOWNORMAL);
}

// 0x100018D0
void CAlarmWindow::StopAlarm()
{
    SendMessageA(m_list, LVM_DELETEALLITEMS, 0, 0);
    ListClear();
    KillTimer(m_hWnd, AlarmTimer);
    PlaySoundA(NULL, NULL, 0);
    Show(SW_HIDE);
    m_alarm = 0;
}

// 0x10001920
void CAlarmWindow::SetProgress(int enabled)
{
    m_progressEnabled = enabled;
    EnableWindow(m_progress, enabled);
    if (enabled)
    {
        m_progressPosition = 0;
        SendMessageA(m_progress, PBM_SETPOS, 0, 0);
    }
}

// 0x10001970
void CAlarmWindow::ProcessProgress()
{
    if (m_progressEnabled == 1)
    {
        if (++m_progressPosition > 100)
            m_progressPosition = 0;
        SendMessageA(m_progress, PBM_SETPOS, m_progressPosition, 0);
    }
}

// 0x100019C0
void CAlarmWindow::ProcessBeep(DWORD duration, DWORD step)
{
    Beep(m_frequency, duration);
    m_frequency += step;
}

// 0x100019F0 and date formatting 0x10005EB0
void CAlarmWindow::SetCurrentTime()
{
    SYSTEMTIME local;
    char datePattern[MAX_PATH] = "";
    char timePattern[MAX_PATH] = "";
    char date[MAX_PATH] = "";
    char time[MAX_PATH] = "";
    GetLocalTime(&local);
    GetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_USE_CP_ACP | LOCALE_SSHORTDATE,
                   datePattern, MAX_PATH);
    GetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_USE_CP_ACP | LOCALE_STIMEFORMAT,
                   timePattern, MAX_PATH);
    GetTimeFormatA(LOCALE_USER_DEFAULT, LOCALE_USE_CP_ACP, &local, timePattern,
                   time, MAX_PATH);
    GetDateFormatA(LOCALE_USER_DEFAULT, LOCALE_USE_CP_ACP, &local, datePattern,
                   date, MAX_PATH);
    const std::string text = std::string(date) + ' ' + time;
    SetItemText(IDC_1005, text.c_str());
}

// 0x10001AA0
LRESULT CAlarmWindow::OnTimer(WPARAM, LPARAM)
{
    ProcessProgress();
    SetCurrentTime();
    ProcessBeep(300, 25);
    return 0;
}

// 0x10001B10
LRESULT CAlarmWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x10001730
LRESULT CAlarmWindow::OnStop(WPARAM, LPARAM)
{
    StopAlarm();
    return 0;
}

// 0x10001780
LRESULT CAlarmWindow::OnStop_n_NoMoreAlarm(WPARAM, LPARAM)
{
    StopAlarm();
    m_noMoreAlarm = 1;
    return 0;
}

// 0x10001B20
LRESULT CAlarmWindow::OnNotify(WPARAM control, LPARAM notification)
{
    const NMLVCUSTOMDRAW& draw = *reinterpret_cast<const NMLVCUSTOMDRAW*>(notification);
    if (control != IDC_1003 || draw.nmcd.hdr.code != NM_CUSTOMDRAW)
        return CDRF_DODEFAULT;
    if (draw.nmcd.dwDrawStage == CDDS_PREPAINT || draw.nmcd.dwDrawStage == CDDS_ITEMPREPAINT)
        return CDRF_NOTIFYITEMDRAW;
    if (draw.nmcd.dwDrawStage != (CDDS_ITEMPREPAINT | CDDS_SUBITEM))
        return CDRF_DODEFAULT;

    char text[MAX_PATH] = "";
    LVITEMA item = {0};
    item.mask = LVIF_TEXT | LVIF_PARAM | LVIF_STATE;
    item.iItem = static_cast<int>(draw.nmcd.dwItemSpec);
    item.iSubItem = draw.iSubItem;
    item.pszText = text;
    item.cchTextMax = MAX_PATH;
    SendMessageA(m_list, LVM_GETITEMA, 0, reinterpret_cast<LPARAM>(&item));
    RECT bounds = { LVIR_BOUNDS, 0, 0, 0 };
    SendMessageA(m_list, LVM_GETSUBITEMRECT, item.iItem, reinterpret_cast<LPARAM>(&bounds));
    const COLORREF fill = SendMessageA(m_list, LVM_GETITEMSTATE, item.iItem, LVIS_SELECTED)
                          ? 13172735 : RGB(255, 255, 255);
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, fill);
    HDC dc = draw.nmcd.hdc;
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    Rectangle(dc, bounds.left, bounds.top, bounds.right, bounds.bottom);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(pen);
    DeleteObject(brush);
    SetTextColor(dc, RGB(0, 0, 0));
    const UINT alignment = SetTextAlign(dc, TA_LEFT | TA_TOP);
    // The original draws at the subitem index along Y (0x10001C5B).
    TextOutA(dc, bounds.left, item.iSubItem, text, static_cast<int>(strlen(text)));
    SetTextAlign(dc, alignment);
    SetTextColor(dc, RGB(0, 0, 0));
    return CDRF_SKIPDEFAULT;
}

// 0x10001CC0 and 0x10005E40
void CAlarmWindow::InsertColumnToList(int index, const char* title, int width, DWORD format)
{
    LVCOLUMNA column = {0};
    column.mask = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM;
    column.fmt = format;
    column.cx = width;
    column.pszText = const_cast<char*>(title);
    column.cchTextMax = 4;
    column.iSubItem = index;
    SendMessageA(m_list, LVM_INSERTCOLUMNA, index, reinterpret_cast<LPARAM>(&column));
}

// 0x10001CF0 and 0x10005CD0
int CAlarmWindow::InsertItemToList(const char* text, long data)
{
    LVITEMA item = {0};
    item.mask = LVIF_TEXT | LVIF_PARAM;
    item.pszText = const_cast<char*>(text);
    item.cchTextMax = static_cast<int>(strlen(text));
    item.lParam = data;
    item.iItem = static_cast<int>(SendMessageA(m_list, LVM_GETITEMCOUNT, 0, 0));
    return static_cast<int>(SendMessageA(m_list, LVM_INSERTITEMA, 0, reinterpret_cast<LPARAM>(&item)));
}

// 0x10001D10 and 0x10005D60
void CAlarmWindow::SetItemTextToList(int index, int column, const char* format, ...)
{
    char text[4096];
    va_list args;
    va_start(args, format);
    if (static_cast<unsigned>(_vsnprintf_s(text, sizeof(text), sizeof(text) - 1, format, args)) > 4094)
        text[4095] = '\0';
    va_end(args);
    LVITEMA item = {0};
    item.mask = LVIF_TEXT;
    item.iItem = index;
    item.iSubItem = column;
    item.pszText = text;
    item.cchTextMax = static_cast<int>(strlen(text));
    SendMessageA(m_list, LVM_SETITEMA, 0, reinterpret_cast<LPARAM>(&item));
}
