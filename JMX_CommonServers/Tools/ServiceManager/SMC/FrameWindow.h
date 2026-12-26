#pragma once

#include <windows.h>
#include <list>
#include <string>

#include "ServerFramework/Win32SizeRuler.h"
#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "Tools/ServiceManager/Framework/TabWindow.h"
#include "LogWindow.h"

// A loaded plugin (0x24 bytes).
struct SM_PLUGIN
{
    HMODULE     hModule;        // +0
    ISMPlugin*  pPlugin;        // +4
    std::string strName;        // +8   the tab name the plugin chose
};

typedef std::list<SM_PLUGIN*> SMPluginList;

enum
{
    // A log line for the log list: lParam is a CMsg {DWORD flags, string text} (PostLog).
    WM_SM_LOG               = 0x800,
};

// The console's main window "SMC" (vftable 0x494D50, 0x19C bytes, 1024x768): the plugin tabs
// over the log list, split 0.8 / 0.2. It starts the connection to the division manager, takes
// the task's messages (WM_SM_*) and loads the plugins (menu Application > LoadPlugins).
class CFrameWindow : public ServerFramework::CWin32SizeRuler
{
public:
    // 0x401070: also makes PostLog the log receiver (g_pfnSMLog).
    CFrameWindow();
    // 0x401130 (deleting 0x401110)
    virtual ~CFrameWindow();

    // 0x4011C0: the window, the menu, the panes, the handlers; then CSMNet::Start. False (with
    // a message box) when something fails.
    bool Create(HINSTANCE hInstance);
    // 0x4014C0: every SMPlugins\*.dll the user's security group allows.
    bool LoadPlugins();
    // 0x4013E0: forgets the plugins (the modules stay loaded).
    void ClearPlugins();

    // 0x401010: the console's log receiver (any thread): a CMsg {flags, text} posted to the
    // frame window as WM_SM_LOG.
    static void __cdecl PostLog(DWORD dwFlags, const char* pszText);

    LRESULT OnExit(WPARAM wParam, LPARAM lParam);               // 0x401420 ID_APP_EXIT
    LRESULT OnLoadPlugins(WPARAM wParam, LPARAM lParam);        // 0x401440 ID_APP_LOADPLUGINS
    LRESULT OnEraseBkgnd(WPARAM wParam, LPARAM lParam);         // 0x401490 WM_ERASEBKGND
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);             // 0x401820 WM_NOTIFY
    LRESULT OnLog(WPARAM wParam, LPARAM lParam);                // 0x401CE0 WM_SM_LOG
    LRESULT OnDispatch(WPARAM wParam, LPARAM lParam);           // 0x401AD0 WM_SM_DISPATCH
    LRESULT OnConnected(WPARAM wParam, LPARAM lParam);          // 0x401C90 WM_SM_CONNECTED
    LRESULT OnDisconnected(WPARAM wParam, LPARAM lParam);       // 0x401CB0 WM_SM_DISCONNECTED
    LRESULT OnMeasureItem(WPARAM wParam, LPARAM lParam);        // 0x401E10 WM_MEASUREITEM
    LRESULT OnDrawItem(WPARAM wParam, LPARAM lParam);           // 0x401E20 WM_DRAWITEM

public:
    DWORD           m_dw8C;             // +8C  not used
    CTabWindow      m_TabWindow;        // +90
    CLogWindow      m_LogWindow;        // +120
    SMPluginList    m_listPlugin;       // +190
};

// 0x4ABF7C: the frame window, for PostLog.
extern HWND g_hFrameWnd;
