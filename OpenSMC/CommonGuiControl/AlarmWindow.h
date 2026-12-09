#pragma once

#include <windows.h>

class __declspec(dllexport) CAlarmWindow
{
public:
    CAlarmWindow();
    CAlarmWindow(const CAlarmWindow& other);
    CAlarmWindow& operator=(const CAlarmWindow& other);
    virtual ~CAlarmWindow();

    virtual bool Create(HWND hParent, int nCtrlId);
    virtual void ListClear();
    virtual void Release();

    void Alarm(int nEnable);
    int  IsNoMoreAlarm() const;
    void SetNoMoreAlarm(int nEnable);

protected:
    void EnableStopNoMoreAlarm(int nEnable);
    void InsertColumnToList(int nCol, const char* pszTitle, int nWidth, DWORD dwAlign);
    int  InsertItemToList(const char* pszText, LPARAM lParam);
    int  IsAlarmTrue() const;
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);
    LRESULT OnSize(WPARAM wParam, LPARAM lParam);
    LRESULT OnStop(WPARAM wParam, LPARAM lParam);
    LRESULT OnStop_n_NoMoreAlarm(WPARAM wParam, LPARAM lParam);
    LRESULT OnTimer(WPARAM wParam, LPARAM lParam);
    void ProcessBeep(DWORD dwFreq, DWORD dwDuration);
    void ProcessProgress();
    void SetAlarm(int nEnable);
    void SetCurrentTime();
    void __cdecl SetItemTextToList(int nItem, int nSubItem, const char* pszFormat, ...);
    void SetProgress(int nPos);
    void StartAlarm();
    void StopAlarm();

private:
    HWND  m_hWnd;
    HWND  m_hList;
    int   m_bAlarm;
    int   m_bNoMoreAlarm;
    int   m_nProgress;
    DWORD m_dwBeepFreq;
    DWORD m_dwBeepDuration;
};
