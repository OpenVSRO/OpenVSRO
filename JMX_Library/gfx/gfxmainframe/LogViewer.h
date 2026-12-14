#pragma once

// LogViewer.h: CLogViewer, one debug log window of the gfxmainframe library (sro_client
// 0xBBAE30..0xBBB6A1; file name from the class, no path string). A top-level window with a
// read-only multi-line edit control filling it; text is appended at the end, the optional
// "File(F) / Save(S)" menu writes the lines to "[[Log_<handle>]]_<name>.txt". The windows are
// created and owned by CLogViewerMgr (LogViewerMgr.h), keyed by a handle.
// Nothing in sro_client creates a CLogViewerMgr (no caller of its constructor, no reference to
// its vftable outside its own functions): the whole log window code is dead in the client.

#include <windows.h>

#include "BSLib/PoolStl.h"          // the client's containers use the pooled allocator

class CLogViewerMgr;

// CLogViewer (vftable 0xE0AA80, 1 slot), size 0x5C. Allocated by CLogViewerMgr::Create.
class CLogViewer
{
public:
    // 0xBBB3D0: the window fields stay uninitialised until Create.
    CLogViewer();
    // 0xBBB140 (scalar deleting dtor 0xBBB330): the strings only; the window is not destroyed.
    virtual ~CLogViewer();                                                      // 0

    // 0xBBB460: registers the window class szName (icon of cmd.exe, background hbrBackground)
    // and creates the window at the right edge of the screen, nWidth x nHeight. Returns FALSE
    // without a manager (after storing the handle, bEnableSave and the manager) or when the
    // window cannot be created; the class stays registered.
    BOOL Create(CLogViewerMgr* pManager, DWORD dwHandle, BOOL bEnableSave, int nWidth,
                int nHeight, const char* szName, const char* szLogFolder, HBRUSH hbrBackground);
    // 0xBBAE30: destroys the window. Returns 1.
    BOOL Close();
    // 0xBBAE60: empties the edit control. Returns the SetWindowTextA result.
    BOOL ClearLog();
    // 0xBBAE70: appends szText at the end of the edit control. Returns 1.
    BOOL AddLog(const char* szText);
    // 0xBBAEC0: appends "[ szTitle ]" and the local date and time, one line each. Returns 1.
    BOOL AddHeader(const char* szTitle);
    // 0xBBAF90: writes every line of the edit control to "[[Log_<handle>]]_<name>.txt" (in the
    // log folder when one is set). Returns 0 when the file cannot be created, else 1.
    BOOL SaveLog();

    // 0xBBB350 (the class's window procedure): WM_CREATE goes to the window being created
    // (s_pCreating, the window does not know its object yet); every other message to the
    // object stored in GWL_USERDATA.
    static LRESULT CALLBACK StaticWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

private:
    // 0xBBB1A0 (__stdcall member: this is the first stack argument).
    LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

public:
    HWND            m_hWnd;             // +04
    HWND            m_hEdit;            // +08 the edit control (child id 100)
    HBRUSH          m_hEditBrush;       // +0C black, returned for WM_CTLCOLOREDIT / WM_CTLCOLORSTATIC
    int             m_nWidth;           // +10
    int             m_nHeight;          // +14
    DWORD           m_dwHandle;         // +18 key in the manager
    BOOL            m_bEnableSave;      // +1C the window has the Save menu
    LString         m_strName;          // +20 window class name and title, part of the log file name
    LString         m_strLogFolder;     // +3C folder of the saved log ("" = current directory)
    CLogViewerMgr*  m_pManager;         // +58

    // 0x11116B0: the object whose window CreateWindowExA is creating (Create sets it around the call).
    static CLogViewer* s_pCreating;
};

C_ASSERT(sizeof(CLogViewer) == (sizeof(void*) == 8 ? 120 : 0x5C));
