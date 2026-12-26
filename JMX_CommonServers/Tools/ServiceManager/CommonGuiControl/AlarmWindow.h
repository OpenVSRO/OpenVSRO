#pragma once

#include "ServerFramework/Win32Dialog.h"

// CommonGuiControl.dll, vftable 0x10015D04. The exported layout is 0x9C bytes.
class CAlarmWindow : public ServerFramework::CWin32Dialog
{
public:
    CAlarmWindow();
    CAlarmWindow(const CAlarmWindow& other);
    virtual ~CAlarmWindow();
    CAlarmWindow& operator=(const CAlarmWindow& other);

    virtual bool Create(HWND parent, int progressEnabled); // slot 18
    virtual void Release();                               // slot 19

    void Alarm(int enabled);
    int IsNoMoreAlarm() const;
    void SetNoMoreAlarm(int disabled);

protected:
    virtual void ListClear();                             // slot 20
    void EnableStopNoMoreAlarm(int enabled);
    int IsAlarmTrue() const;
    void SetAlarm(int enabled);
    void StartAlarm();
    void StopAlarm();
    void SetProgress(int enabled);
    void ProcessProgress();
    void ProcessBeep(DWORD duration, DWORD step);
    void SetCurrentTime();
    void InsertColumnToList(int index, const char* title, int width, DWORD format);
    int InsertItemToList(const char* text, long data);
    void SetItemTextToList(int index, int column, const char* format, ...);
    LRESULT OnTimer(WPARAM timer, LPARAM extra);
    LRESULT OnSize(WPARAM type, LPARAM size);
    LRESULT OnNotify(WPARAM control, LPARAM notification);
    LRESULT OnStop(WPARAM control, LPARAM extra);
    LRESULT OnStop_n_NoMoreAlarm(WPARAM control, LPARAM extra);

    int m_alarm;                    // +0x7C
    int m_noMoreAlarm;              // +0x80
    int m_progressEnabled;          // +0x84
    HWND m_list;                    // +0x88
    HWND m_progress;                // +0x8C
    HWND m_stopNoMore;              // +0x90
    int m_progressPosition;         // +0x94
    DWORD m_frequency;              // +0x98
};
