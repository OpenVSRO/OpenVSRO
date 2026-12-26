#pragma once

#include <windows.h>
#include <set>

#include "ServerFramework/Win32Dialog.h"

// Alarm window of the ServerControl plugin (vftable 0x10050A4C, 0xA0 bytes): the modeless
// dialog 117 ("Alarm") with the list of the bodies that raised an alarm, a progress bar and the
// current time. While an alarm is on it plays the WAVE resource 122 in a loop and beeps with a
// rising pitch every second.
//
// It is the plugin's own class, compiled into ServerControl.dll: the CAlarmWindow that
// CommonGuiControl.dll (6fd40d05) exports is another class of the same name (not a dialog,
// Create(HWND, int), no body list) and ServerControl does not import that DLL. The method names
// follow the exports of the CommonGuiControl class where both do the same thing.
class CAlarmWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10001000
    CAlarmWindow();
    // 0x100010F0 (deleting 0x10001080)
    virtual ~CAlarmWindow();

    // 0x10001330 (slot 3; also the "Stop" button, IDOK): stops the alarm. 0.
    virtual LRESULT OnOK(WPARAM wParam, LPARAM lParam);

    // 0x10001160: the dialog (hidden), its anchors and handlers and the five list columns.
    bool Create(HINSTANCE hInstance, HWND hParent);

    // 0x10001360: bOn raises the alarm for the body (the formatted text is its description; the
    // body is listed once until the alarm stops), !bOn stops it. Nothing once "Stop and No More
    // Alarm" was pressed.
    void Alarm(WORD wBodyID, BOOL bOn, const char* pszFormat, ...);

    // 0x10001340 ("Stop and No More Alarm", IDC 1008): stops the alarm and refuses new ones.
    LRESULT OnStop_n_NoMoreAlarm(WPARAM wParam, LPARAM lParam);
    // 0x10001820 WM_TIMER (100, every second): progress, time and beep.
    LRESULT OnTimer(WPARAM wParam, LPARAM lParam);
    // 0x10001930 WM_SIZE
    LRESULT OnSize(WPARAM wParam, LPARAM lParam);
    // 0x10001940 WM_NOTIFY: custom draw of the list (selected rows yellow, columns 1..3 red).
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);

protected:
    // 0x100014D0: timer, sound, progress 0, time, empty list, shows the window.
    void StartAlarm();
    // 0x100015F0: empties the list, stops the timer and the sound, hides the window.
    void StopAlarm();
    // 0x10001660: a list row for the body unless it already has one. True when it had.
    bool InsertAlarmItem(WORD wBodyID, const char* pszModule, const char* pszDesc);

public:
    BOOL                m_bAlarm;           // +7C  an alarm is on
    BOOL                m_bNoMoreAlarm;     // +80  "Stop and No More Alarm" was pressed; the
                                            //      architecture view clears it ("Reactivate
                                            //      Alarm") and shows "alarm deactivated !!"
    HWND                m_hList;            // +84  IDC 116 (SysListView32)
    HWND                m_hProgress;        // +88  IDC 1000 (msctls_progress32)
    int                 m_nProgress;        // +8C  0..100
    DWORD               m_dwBeepFrequency;  // +90  1000 Hz, 25 more every second
    std::set<WORD>      m_setAlarmBody;     // +94  bodies with a row
};
