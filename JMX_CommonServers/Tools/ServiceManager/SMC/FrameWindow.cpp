#include "FrameWindow.h"

#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strsafe.h>

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "ServerFramework/Win32PopupMenu.h"
#include "Tools/ServiceManager/Framework/SMCSetting.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "Tools/ServiceManager/Framework/WindowClass.h"
#include "resource.h"
#include "ServerArchitecture.h"
#include "SMNet.h"
#include "SMProcess.h"

using namespace ServerFramework;

extern sSMCSetting g_SMCSetting;

HWND g_hFrameWnd = NULL;

enum
{
    // Commands of the log list's context menu.
    ID_LOG_SAVE_AND_CLEAR   = 0x100,
    ID_LOG_SAVE             = 0x101,
    ID_LOG_CLEAR            = 0x102,
};

// 0x401070
CFrameWindow::CFrameWindow()
{
    g_pfnSMLog = PostLog;
}

// 0x401130
CFrameWindow::~CFrameWindow()
{
}

// 0x401010
void __cdecl CFrameWindow::PostLog(DWORD dwFlags, const char* pszText)
{
    if (!IsWindow(g_hFrameWnd))
        return;
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->WriteBytes(&dwFlags, 4);
    *pMsg << pszText;
    PostMessageA(g_hFrameWnd, WM_SM_LOG, 0, (LPARAM)pMsg);
}

// 0x4011C0
bool CFrameWindow::Create(HINSTANCE hInstance)
{
    char szText[MAX_PATH];
    // No cursor; background brush 15 (system colour 14, COLOR_HIGHLIGHTTEXT).
    if (!SMC_RegisterWindowClass(hInstance, NULL, "SMC", (HBRUSH)(COLOR_HIGHLIGHTTEXT + 1)))
        return false;
    HMENU hMenu = LoadMenuA(hInstance, MAKEINTRESOURCEA(IDR_MAINMENU));
    RECT rc = { 0, 0, 1024, 768 };
    if (!CWin32SizeRuler::Create(0, "SMC", "SMC", WS_OVERLAPPEDWINDOW, rc, NULL, hMenu, hInstance))
        return false;
    m_TabWindow.Create(m_hWnd, hInstance);
    if (!m_LogWindow.Create(m_hWnd, hInstance))
    {
        if (StringCchPrintfA(szText, MAX_PATH, "0x%x", GetLastError()) == S_OK)
        {
            MessageBoxA(m_hWnd, szText, "wfwef", MB_OK);
            Clipboard_SetText(szText);
        }
        return false;
    }
    AddSplitPane(m_TabWindow.m_hWnd, m_LogWindow.m_hWnd, 0.8f);
    InsertCommandHandler(ID_APP_EXIT, &CFrameWindow::OnExit);
    InsertCommandHandler(ID_APP_LOADPLUGINS, &CFrameWindow::OnLoadPlugins);
    InsertMsgHandler(WM_ERASEBKGND, &CFrameWindow::OnEraseBkgnd);
    InsertMsgHandler(WM_NOTIFY, &CFrameWindow::OnNotify);
    InsertMsgHandler(WM_SM_LOG, &CFrameWindow::OnLog);
    InsertMsgHandler(WM_SM_DISPATCH, &CFrameWindow::OnDispatch);
    InsertMsgHandler(WM_SM_CONNECTED, &CFrameWindow::OnConnected);
    InsertMsgHandler(WM_SM_DISCONNECTED, &CFrameWindow::OnDisconnected);
    InsertMsgHandler(WM_MEASUREITEM, &CFrameWindow::OnMeasureItem);
    InsertMsgHandler(WM_DRAWITEM, &CFrameWindow::OnDrawItem);
    CenterOnParent();
    Show(SW_SHOW);
    Update();
    g_hFrameWnd = m_hWnd;
    BYTE byError = g_SMNet.Start(m_hWnd);
    if (!byError)
        return true;
    if (StringCchPrintfA(szText, MAX_PATH, "cannot start smnet : %d", byError) == S_OK)
        MessageBoxA(NULL, szText, "fatal error", MB_ICONHAND);
    return false;
}

// 0x4013E0
void CFrameWindow::ClearPlugins()
{
    m_listPlugin.clear();
}

// 0x4014C0
bool CFrameWindow::LoadPlugins()
{
    char szPattern[MAX_PATH];
    if (StringCchPrintfA(szPattern, MAX_PATH, ".\\SMPlugins\\*.dll") != S_OK)
        return false;
    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA(szPattern, &fd);
    if (hFind == INVALID_HANDLE_VALUE)
        return true;
    do
    {
        if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..")
            || (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            continue;
        char szName[MAX_PATH];
        _splitpath_s(fd.cFileName, NULL, 0, NULL, 0, szName, MAX_PATH, NULL, 0);
        char szSecurityDesc[MAX_PATH];
        sprintf_s(szSecurityDesc, MAX_PATH, "SMC_Plugin_%s", szName);
        // A debug build ("<name>d.dll") goes under the name without the 'd', but only when the
        // full name has no permission (the original always cuts it, so a plugin whose name ends
        // in 'd' loses that letter and its permission name).
        if (!g_ServerArchitecture.HasPermission(szSecurityDesc) && strstr(fd.cFileName, "d.dll"))
        {
            szName[strlen(szName) - 1] = 0;
            sprintf_s(szSecurityDesc, MAX_PATH, "SMC_Plugin_%s", szName);
        }
        if (!g_ServerArchitecture.HasPermission(szSecurityDesc))
        {
            SMLog(SM_LOG_WARNING, "permission denied, plugin: %s, SecurityDesc: %s",
                  fd.cFileName, szSecurityDesc);
            continue;
        }
        char szPath[MAX_PATH];
        sprintf_s(szPath, MAX_PATH, ".\\SMPlugins\\%s", fd.cFileName);
        HMODULE hModule = LoadLibraryA(szPath);
        PFN_CREATE_PLUGIN pfnCreatePlugin =
            (PFN_CREATE_PLUGIN)GetProcAddress(hModule, SM_CREATE_PLUGIN_EXPORT);
        if (!pfnCreatePlugin)
        {
            FreeLibrary(hModule);
            continue;
        }
        sPluginCreateInfo info;
        info.hParent = m_TabWindow.m_hWnd;
        info.pNet = g_pSMNet;
        info.pArch = g_pServerArchitecture;
        info.pSetting = &g_SMCSetting;
        info.pszName = szName;
        info.pfnLog = g_pfnSMLog;
        info.hConsole = GetModuleHandleA(NULL);
        info.hPlugin = hModule;
        info.dwReserved = 0;
        if (!pfnCreatePlugin(&info))
        {
            FreeLibrary(hModule);
            continue;
        }
        SMLog(SM_LOG_NOTIFY, "plugin loaded : ^4%s", fd.cFileName);
        SM_PLUGIN* pPlugin = new SM_PLUGIN;
        pPlugin->hModule = hModule;
        pPlugin->pPlugin = info.pPlugin;
        pPlugin->strName = info.pszName;
        m_listPlugin.push_back(pPlugin);
        m_TabWindow.AddTab(info.pszName, info.pPlugin->GetHWnd());
    } while (FindNextFileA(hFind, &fd));
    FindClose(hFind);
    return true;
}

// 0x401420
LRESULT CFrameWindow::OnExit(WPARAM, LPARAM)
{
    PostMessageA(m_hWnd, WM_CLOSE, 0, 0);
    return 0;
}

// 0x401440: once, after the login answer.
LRESULT CFrameWindow::OnLoadPlugins(WPARAM, LPARAM)
{
    if (!g_SMCSetting.bLoggedIn)
        return 0;
    EnableMenuItem(GetMenu(m_hWnd), ID_APP_LOADPLUGINS, MF_GRAYED | MF_DISABLED);
    SMLog(SM_LOG_NOTIFY, "LoadPlugins...");
    LoadPlugins();
    SMLog(SM_LOG_NOTIFY, "Plugin was Loaded.");
    return 0;
}

// 0x401490: the tab window covers the client area once there is a tab.
LRESULT CFrameWindow::OnEraseBkgnd(WPARAM wParam, LPARAM lParam)
{
    if ((int)m_TabWindow.m_listTab.size() > 0)
        return 1;
    return DefWindowProcA(m_hWnd, WM_ERASEBKGND, wParam, lParam);
}

// 0x401820: the log list's context menu and its custom drawing (each line in the colour of
// its severity; the Log column draws its own colour codes).
LRESULT CFrameWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    if (wParam != SMC_LOG_LIST_ID)
        return 0;
    NMHDR* pHdr = (NMHDR*)lParam;
    if (pHdr->code == NM_RCLICK)
    {
        CWin32Control_PopupMenu menu;
        menu.AppendItemF(MF_STRING, ID_LOG_SAVE_AND_CLEAR, "Save && Clear");
        menu.AppendItemF(MF_SEPARATOR, 0, "");
        menu.AppendItemF(MF_STRING, ID_LOG_SAVE, "Save");
        menu.AppendItemF(MF_STRING, ID_LOG_CLEAR, "Clear");
        POINT pt;
        GetCursorPos(&pt);
        switch (menu.TrackAtCursor(m_hWnd))
        {
        case ID_LOG_SAVE_AND_CLEAR:
            m_LogWindow.Save();
            m_LogWindow.Clear();
            break;
        case ID_LOG_SAVE:
            m_LogWindow.Save();
            break;
        case ID_LOG_CLEAR:
            m_LogWindow.Clear();
            break;
        }
        return 0;
    }
    if (pHdr->code != NM_CUSTOMDRAW)
        return 0;
    NMLVCUSTOMDRAW* pDraw = (NMLVCUSTOMDRAW*)lParam;
    DWORD dwStage = pDraw->nmcd.dwDrawStage;
    if (dwStage == CDDS_PREPAINT || dwStage == CDDS_ITEMPREPAINT)
        return CDRF_NOTIFYSUBITEMDRAW;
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
    SendMessageA(m_LogWindow.m_hWnd, LVM_GETITEMA, 0, (LPARAM)&item);
    RECT rc;
    rc.top = item.iSubItem;
    rc.left = LVIR_BOUNDS;
    SendMessageA(m_LogWindow.m_hWnd, LVM_GETSUBITEMRECT, item.iItem, (LPARAM)&rc);
    if (SendMessageA(m_LogWindow.m_hWnd, LVM_GETITEMSTATE, item.iItem, LVIS_SELECTED))
        Gdi_DrawRectFillOutline(pDraw->nmcd.hdc, &rc, RGB(255, 255, 200), RGB(255, 255, 200));
    else
        Gdi_DrawRectFillOutline(pDraw->nmcd.hdc, &rc, RGB(255, 255, 255), RGB(255, 255, 255));
    if (pDraw->iSubItem == 1)
    {
        // The texts go through "%s" (the binary passes them as the format).
        Gdi_TextOutColoredf(pDraw->nmcd.hdc, rc.left, rc.top, 0, "%s", szText);
    }
    else
    {
        Gdi_TextOutColoredf(pDraw->nmcd.hdc, rc.left, rc.top, 0, "^%d%s", item.lParam >> 24,
                            szText);
    }
    return CDRF_SKIPDEFAULT;
}

// 0x401CE0
LRESULT CFrameWindow::OnLog(WPARAM, LPARAM lParam)
{
    CMsg* pMsg = (CMsg*)lParam;
    DWORD dwFlags;
    std::string strText;
    *pMsg >> dwFlags;
    *pMsg >> strText;
    m_LogWindow.AddLog(dwFlags, strText.c_str());
    g_pBSNet->ReleaseMsg(pMsg);
    return 0;
}

// 0x401AD0: wParam 0, a CMsg: the plugins until one uses it (every plugin gets 0xB203), the
// user counts 0xB204 go to the architecture; released afterwards. wParam 1, a CMassiveMsg: the
// states 0x2005 and the new security data 0x3306 go to the architecture, then the plugins until
// one uses it; freed afterwards.
LRESULT CFrameWindow::OnDispatch(WPARAM wParam, LPARAM lParam)
{
    if (wParam == 0)
    {
        CMsg* pMsg = (CMsg*)lParam;
        bool bHandled = false;
        for (SMPluginList::iterator it = m_listPlugin.begin(); it != m_listPlugin.end(); ++it)
        {
            if ((*it)->pPlugin->OnMsg(pMsg, NULL) && pMsg->GetOpcode() != 0xB203)
            {
                bHandled = true;
                break;
            }
        }
        if (pMsg->GetOpcode() == 0xB204)
        {
            g_ServerArchitecture.OnUserCount(pMsg);
        }
        else if (!bHandled)
        {
            pMsg->SkipRemaining();
            SMLog(SM_LOG_WARNING, "unhandled msg : ^20x%x", pMsg->GetOpcode());
            g_pSMNet->ReleaseMsg(pMsg);
            return 0;
        }
        if (pMsg->GetUnreadSize())
        {
            pMsg->SkipRemaining();
            SMLog(SM_LOG_WARNING, "msg is not completely used : ^20x%x", pMsg->GetOpcode());
        }
        g_pSMNet->ReleaseMsg(pMsg);
        return 0;
    }
    if (wParam == 1)
    {
        CMassiveMsg* pMassive = (CMassiveMsg*)lParam;
        if (pMassive->m_wOpcode == 0x2005)
            g_ServerArchitecture.OnServerStatus(pMassive);
        if (pMassive->m_wOpcode == 0x3306)
        {
            BYTE byResult;
            pMassive->Read(&byResult, 1);
            if (byResult == 1)
            {
                g_ServerArchitecture.ClearSecurityData();
                g_ServerArchitecture.ReadSecurityData(pMassive);
            }
            else
            {
                SMLog(SM_LOG_FATAL, "fresh security data failed ..!!");
            }
        }
        for (SMPluginList::iterator it = m_listPlugin.begin(); it != m_listPlugin.end(); ++it)
        {
            if ((*it)->pPlugin->OnMsg(NULL, pMassive))
                break;
        }
        pMassive->Free();
    }
    return 0;
}

// 0x401C90
LRESULT CFrameWindow::OnConnected(WPARAM, LPARAM)
{
    SMLog(SM_LOG_NOTIFY, "successfully connected to division manager");
    return 0;
}

// 0x401CB0
LRESULT CFrameWindow::OnDisconnected(WPARAM, LPARAM)
{
    MessageBoxA(NULL, "disconnected from division manager\nshut down SMC now !!", "SMC",
                MB_ICONHAND);
    PostMessageA(m_hWnd, WM_CLOSE, 0, 0);
    return 0;
}

// 0x401E10
LRESULT CFrameWindow::OnMeasureItem(WPARAM, LPARAM)
{
    return 0;
}

// 0x401E20
LRESULT CFrameWindow::OnDrawItem(WPARAM, LPARAM)
{
    return 0;
}
