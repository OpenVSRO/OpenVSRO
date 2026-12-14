#include "SMCNet.h"
#include "BSNet/security/MD5.h"
#include "SMCConfig.h"
#include "LoginDlg.h"
#include "PluginLoader.h"
#include "SMArchStore.h"
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <vector>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "ws2_32.lib")

namespace
{
    const char* const kMainWndClass = "OpenSMC_MainWnd";
    const int IDC_MAIN_TAB       = 1001;
    const int IDC_LOG_LIST       = 1002;
    const int IDM_FILE_RECONNECT = 3001;
    const int IDM_FILE_REFRESH   = 3002;
    const int IDM_FILE_EXIT      = 3003;
    const int IDM_HELP_ABOUT     = 3004;

    const UINT_PTR IDT_NET_POLL  = 1;
    const UINT_PTR IDT_KEEPALIVE = 2;

    const DWORD kSMCProtocolVersion = 24; // 0x18 in SMC.exe 0x423abb & GlobalManager 0x7001
    const int   kSplitterHeight     = 5;
    const int   kMaxLogRows         = 2000;

    struct sBufferedPacket
    {
        WORD wOpcode;
        std::vector<BYTE> vecPayload;
    };

    struct sPendingLogEntry
    {
        DWORD dwTypeFlags;
        std::string strText;
        std::string strTime;
    };

    char           g_szAppDir[MAX_PATH] = { 0 };
    HWND           g_hMainWnd = NULL;
    HWND           g_hTabCtrl = NULL;
    HWND           g_hLogList = NULL;
    HFONT          g_hLogFont = NULL;
    float          g_fSplitRatio = 0.80f; // SMC.exe 0x4011c0 (0x3f4ccccd)
    bool           g_bDraggingSplitter = false;
    sSMCConfig     g_config;
    sSMCAppConfig  g_appConfig = { 0 };
    CSMCNet        g_net;
    CSMArchStore   g_archStore;
    CPluginLoader  g_pluginLoader;
    sSMCLoginCreds g_creds = { 0 };
    bool           g_bLoggedIn = false;

    WORD              g_wMassiveOpcode = 0;
    WORD              g_wMassiveRemain = 0;
    std::vector<BYTE> g_vecMassiveBuf;
    std::vector<sBufferedPacket>  g_bufferedPackets;
    std::vector<sPendingLogEntry> g_pendingLogs;

    void UpdateWindowTitle(HWND hWnd);
    void ResizeTabAndActivePlugin(HWND hWnd);

    const char* MapLogTypeLabel(DWORD dwFlags)
    {
        DWORD dwCode = (dwFlags >> 24) & 0xFF;
        switch (dwCode)
        {
        case 0: return "notify";
        case 1: return "warnning";
        case 2: return "fatal";
        default: return "unknown";
        }
    }

    std::string StripColorTags(const char* pszSrc)
    {
        std::string out;
        if (!pszSrc)
            return out;
        for (size_t i = 0; pszSrc[i] != '\0'; ++i)
        {
            if (pszSrc[i] == '^' && pszSrc[i + 1] >= '0' && pszSrc[i + 1] <= '9')
            {
                ++i;
                continue;
            }
            out.push_back(pszSrc[i]);
        }
        return out;
    }

    void FormatLocalTimestamp(char* pszOut, size_t cchOut)
    {
        SYSTEMTIME st;
        GetLocalTime(&st);
        sprintf_s(pszOut, cchOut, "%04u/%02u/%02u - %02u:%02u:%02u %03u",
            (unsigned)st.wYear, (unsigned)st.wMonth, (unsigned)st.wDay,
            (unsigned)st.wHour, (unsigned)st.wMinute, (unsigned)st.wSecond,
            (unsigned)st.wMilliseconds);
    }

    void InsertLogRowToList(DWORD dwFlags, const std::string& strText, const std::string& strTime)
    {
        if (!g_hLogList)
            return;

        int nCount = ListView_GetItemCount(g_hLogList);
        if (nCount >= kMaxLogRows)
        {
            ListView_DeleteItem(g_hLogList, 0);
            --nCount;
        }

        LVITEMA item = { 0 };
        item.mask    = LVIF_TEXT | LVIF_PARAM;
        item.iItem   = nCount;
        item.pszText = const_cast<char*>(MapLogTypeLabel(dwFlags));
        item.lParam  = (LPARAM)((dwFlags >> 24) & 0xFF);

        int nIdx = ListView_InsertItem(g_hLogList, &item);
        if (nIdx >= 0)
        {
            ListView_SetItemText(g_hLogList, nIdx, 1, const_cast<char*>(strText.c_str()));
            ListView_SetItemText(g_hLogList, nIdx, 2, const_cast<char*>(strTime.c_str()));
            ListView_EnsureVisible(g_hLogList, nIdx, FALSE);
        }
    }

    void FlushPendingLogs()
    {
        if (!g_hLogList || g_pendingLogs.empty())
            return;
        for (size_t i = 0; i < g_pendingLogs.size(); ++i)
            InsertLogRowToList(g_pendingLogs[i].dwTypeFlags, g_pendingLogs[i].strText, g_pendingLogs[i].strTime);
        g_pendingLogs.clear();
    }

    void __cdecl SMCLogCallback(DWORD dwTypeFlags, const char* pszText)
    {
        char szTime[64] = { 0 };
        FormatLocalTimestamp(szTime, sizeof(szTime));
        std::string strClean = StripColorTags(pszText);

        if (!g_hLogList)
        {
            sPendingLogEntry entry;
            entry.dwTypeFlags = dwTypeFlags;
            entry.strText     = strClean;
            entry.strTime     = szTime;
            g_pendingLogs.push_back(entry);
            return;
        }

        FlushPendingLogs();
        InsertLogRowToList(dwTypeFlags, strClean, szTime);
    }

    void __cdecl SMCLogFormat(DWORD dwTypeFlags, const char* pszFmt, ...)
    {
        if (!pszFmt)
            return;
        char szBuf[1024] = { 0 };
        va_list args;
        va_start(args, pszFmt);
        vsprintf_s(szBuf, sizeof(szBuf), pszFmt, args);
        va_end(args);
        SMCLogCallback(dwTypeFlags, szBuf);
    }

    void InitAppDirectory()
    {
        char szExePath[MAX_PATH] = { 0 };
        if (GetModuleFileNameA(NULL, szExePath, sizeof(szExePath)) > 0)
        {
            char* pLastSlash = strrchr(szExePath, '\\');
            if (pLastSlash)
            {
                *pLastSlash = '\0';
                strcpy_s(g_szAppDir, sizeof(g_szAppDir), szExePath);
                return;
            }
        }
        GetCurrentDirectoryA(sizeof(g_szAppDir), g_szAppDir);
    }

    bool LoadConfiguration()
    {
        if (g_szAppDir[0])
        {
            char szCfgPath[MAX_PATH] = { 0 };
            sprintf_s(szCfgPath, sizeof(szCfgPath), "%s\\ServiceManager.cfg", g_szAppDir);
            if (g_config.LoadFromFile(szCfgPath))
                return true;
        }
        return g_config.LoadFromFile("ServiceManager.cfg");
    }

    void ResetMassiveState()
    {
        g_wMassiveOpcode = 0;
        g_wMassiveRemain = 0;
        g_vecMassiveBuf.clear();
    }

    // Reassembles 0x600D CMassiveMsg chunks. Returns true if a complete message is ready in (wOpcode, vecPayload).
    bool HandleMassiveChunk(WORD& wOpcode, std::vector<BYTE>& vecPayload)
    {
        if (wOpcode != 0x600D)
            return true;
        if (vecPayload.empty())
            return false;

        if (vecPayload[0] == 1 && vecPayload.size() >= 5)
        {
            memcpy(&g_wMassiveRemain, &vecPayload[1], 2);
            memcpy(&g_wMassiveOpcode, &vecPayload[3], 2);
            g_vecMassiveBuf.clear();
            if (g_wMassiveRemain == 0)
            {
                wOpcode = g_wMassiveOpcode;
                vecPayload.clear();
                g_wMassiveOpcode = 0;
                return true;
            }
            return false;
        }

        if (vecPayload[0] == 0 && g_wMassiveRemain > 0)
        {
            if (vecPayload.size() > 1)
                g_vecMassiveBuf.insert(g_vecMassiveBuf.end(), vecPayload.begin() + 1, vecPayload.end());
            --g_wMassiveRemain;
            if (g_wMassiveRemain > 0)
                return false;

            wOpcode = g_wMassiveOpcode;
            vecPayload.swap(g_vecMassiveBuf);
            g_wMassiveOpcode = 0;
            g_vecMassiveBuf.clear();
            return true;
        }
        return false;
    }

    bool SendModuleIdentityPacket()
    {
        // SMC.exe 0x423827: sends "ServiceManager" with bNotCertified = 0.
        const char* pszMod = "ServiceManager";
        WORD wLen = (WORD)strlen(pszMod);
        std::vector<BYTE> vecId(2 + wLen + 1, 0);
        memcpy(&vecId[0], &wLen, 2);
        memcpy(&vecId[2], pszMod, wLen);
        vecId[2 + wLen] = 0;
        return g_net.SendPacket(0x2001, &vecId[0], (WORD)vecId.size(), false);
    }

    bool SendSMCLoginPacket()
    {
        if (!g_net.IsConnected())
            return false;

        // Matches SMC.exe (0x421a97..0x421b51): raw Username, lowercase MD5 hex of Password, lowercase MD5 hex of Key.
        CMD5 md5Pass;
        md5Pass.Compute(g_creds.szPassword);
        const char* pszPassHex = md5Pass.GetHexDigest() ? md5Pass.GetHexDigest() : "";

        CMD5 md5Key;
        md5Key.Compute(g_creds.szKey);
        const char* pszKeyHex = md5Key.GetHexDigest() ? md5Key.GetHexDigest() : "";

        WORD wUserLen = (WORD)strlen(g_creds.szUsername);
        WORD wPassLen = (WORD)strlen(pszPassHex);
        WORD wKeyLen  = (WORD)strlen(pszKeyHex);
        DWORD dwVersion = kSMCProtocolVersion;

        std::vector<BYTE> vecLogin(6 + wUserLen + wPassLen + wKeyLen + 4, 0);
        size_t pos = 0;
        memcpy(&vecLogin[pos], &wUserLen, 2); pos += 2;
        if (wUserLen > 0) { memcpy(&vecLogin[pos], g_creds.szUsername, wUserLen); pos += wUserLen; }
        memcpy(&vecLogin[pos], &wPassLen, 2); pos += 2;
        if (wPassLen > 0) { memcpy(&vecLogin[pos], pszPassHex, wPassLen); pos += wPassLen; }
        memcpy(&vecLogin[pos], &wKeyLen, 2);  pos += 2;
        if (wKeyLen > 0)  { memcpy(&vecLogin[pos], pszKeyHex, wKeyLen);  pos += wKeyLen; }
        memcpy(&vecLogin[pos], &dwVersion, 4); pos += 4;
        return g_net.SendPacket(0x7001, &vecLogin[0], (WORD)vecLogin.size(), false);
    }

    bool Parse2001PeerName(const std::vector<BYTE>& vecPayload, std::string& outName)
    {
        outName.clear();
        if (vecPayload.size() < 2)
            return false;
        WORD wLen = 0;
        memcpy(&wLen, &vecPayload[0], 2);
        if (2u + wLen > vecPayload.size())
            return false;
        outName.assign((const char*)&vecPayload[2], wLen);
        return true;
    }

    const char* DescribeLoginError(BYTE byError)
    {
        switch (byError)
        {
        case 1: return "Invalid SMC version (server requires protocol version 24).";
        case 2: return "Invalid user info (check Username, Password, or Security Key).";
        case 3: return "Server internal error while querying user certification.";
        case 4: return "Access denied (user group is not authorized for SMC_Login).";
        default: return "Unknown certification failure.";
        }
    }

    bool PerformConnectAndLogin(HWND hOwner)
    {
        g_bLoggedIn = false;
        ResetMassiveState();
        g_bufferedPackets.clear();
        g_archStore.ClearAll();

        if (!g_config.szDivisionIP[0] || g_config.wDivisionPort == 0)
        {
            MessageBoxA(hOwner, "DivisionManager IP/Port is not configured in ServiceManager.cfg.", "OpenSMC", MB_ICONERROR);
            return false;
        }

        if (!g_net.Connect(g_config.szDivisionIP, g_config.wDivisionPort))
        {
            char szErr[512] = { 0 };
            sprintf_s(szErr, sizeof(szErr),
                "Failed to connect to DivisionManager (%s:%u) [WSA=%d]",
                g_config.szDivisionIP, (unsigned)g_config.wDivisionPort, WSAGetLastError());
            MessageBoxA(hOwner, szErr, "OpenSMC", MB_ICONERROR);
            return false;
        }

        enum eLoginPhase
        {
            PHASE_HANDSHAKE = 0,
            PHASE_IDENTITY  = 1,
            PHASE_LOGIN     = 2,
            PHASE_ARCH      = 3,
            PHASE_COMPLETE  = 4
        };

        eLoginPhase phase = PHASE_HANDSHAKE;
        DWORD dwStartTick = GetTickCount();

        while (phase != PHASE_COMPLETE)
        {
            if (GetTickCount() - dwStartTick > 15000)
            {
                g_net.Disconnect();
                MessageBoxA(hOwner, "Timed out waiting for GlobalManager response.", "OpenSMC", MB_ICONERROR);
                return false;
            }

            if (!g_net.WaitForData(100))
                continue;

            while (g_net.HasPendingData())
            {
                WORD wOpcode = 0;
                std::vector<BYTE> vecPayload;
                if (!g_net.RecvPacket(wOpcode, vecPayload))
                {
                    g_net.Disconnect();
                    MessageBoxA(hOwner, "Connection closed by DivisionManager during authentication.", "OpenSMC", MB_ICONERROR);
                    return false;
                }

                if (wOpcode == 0x5000)
                {
                    if (g_net.IsHandshakeDone() && phase == PHASE_HANDSHAKE)
                    {
                        SMCLogCallback(SMC_LOG_NOTIFY, "successfully connected to division manager");
                        if (!SendModuleIdentityPacket())
                        {
                            g_net.Disconnect();
                            MessageBoxA(hOwner, "Failed to send module identity to GlobalManager.", "OpenSMC", MB_ICONERROR);
                            return false;
                        }
                        phase = PHASE_IDENTITY;
                    }
                    continue;
                }

                if (!HandleMassiveChunk(wOpcode, vecPayload))
                    continue;

                if (wOpcode == 0x2001)
                {
                    std::string strPeer;
                    if (Parse2001PeerName(vecPayload, strPeer) && _stricmp(strPeer.c_str(), "GlobalManager") == 0)
                    {
                        if (phase <= PHASE_IDENTITY)
                        {
                            if (!SendSMCLoginPacket())
                            {
                                g_net.Disconnect();
                                MessageBoxA(hOwner, "Failed to send login credentials.", "OpenSMC", MB_ICONERROR);
                                return false;
                            }
                            phase = PHASE_LOGIN;
                        }
                    }
                    else
                    {
                        g_net.Disconnect();
                        char szMsg[256] = { 0 };
                        sprintf_s(szMsg, sizeof(szMsg), "Unexpected server module '%s' (expected GlobalManager).", strPeer.c_str());
                        MessageBoxA(hOwner, szMsg, "OpenSMC", MB_ICONERROR);
                        return false;
                    }
                }
                else if (wOpcode == 0xB001)
                {
                    BYTE byErr = 0;
                    const BYTE* pBytes = vecPayload.empty() ? NULL : &vecPayload[0];
                    if (!g_archStore.ParseB001(pBytes, vecPayload.size(), byErr))
                    {
                        g_net.Disconnect();
                        char szMsg[512] = { 0 };
                        sprintf_s(szMsg, sizeof(szMsg),
                            "Cannot connect to DivisionManager: %s (error=%u)",
                            DescribeLoginError(byErr), (unsigned)byErr);
                        MessageBoxA(hOwner, szMsg, "OpenSMC - Login Failed", MB_ICONERROR);
                        return false;
                    }
                    g_bLoggedIn = true;
                    g_net.SendPacket(0x7002, NULL, 0, false);
                    phase = PHASE_ARCH;
                }
                else if (wOpcode == 0xB002)
                {
                    const BYTE* pBytes = vecPayload.empty() ? NULL : &vecPayload[0];
                    if (!g_archStore.ParseB002(pBytes, vecPayload.size()))
                    {
                        g_net.Disconnect();
                        MessageBoxA(hOwner, "Cannot parse ServerArchitecture (0xB002).", "OpenSMC", MB_ICONERROR);
                        return false;
                    }

                    // Apply any status packets (0x2005) that arrived before 0xB002 completed.
                    for (size_t i = 0; i < g_bufferedPackets.size(); ++i)
                    {
                        const BYTE* pBuf = g_bufferedPackets[i].vecPayload.empty() ? NULL : &g_bufferedPackets[i].vecPayload[0];
                        g_archStore.ApplyPacket(g_bufferedPackets[i].wOpcode, pBuf, (WORD)g_bufferedPackets[i].vecPayload.size());
                    }

                    g_net.SendPacket(0x7204, NULL, 0, false);
                    SMCLogCallback(SMC_LOG_NOTIFY, "successfully retrieve server architecture information");
                    SMCLogCallback(SMC_LOG_NOTIFY, "server manager login completed");
                    phase = PHASE_COMPLETE;
                    break;
                }
                else if (wOpcode == 0x2005)
                {
                    sBufferedPacket pkt;
                    pkt.wOpcode = wOpcode;
                    pkt.vecPayload.swap(vecPayload);
                    g_bufferedPackets.push_back(pkt);
                }
            }
        }
        return true;
    }

    void ClearTabsAndPlugins()
    {
        if (g_hTabCtrl)
            TabCtrl_DeleteAllItems(g_hTabCtrl);
        g_pluginLoader.UnloadAll();
    }

    void LoadPluginsAndTabs(HWND hWnd)
    {
        if (!g_pluginLoader.GetPlugins().empty())
            return;

        memset(&g_appConfig, 0, sizeof(g_appConfig));
        strcpy_s(g_appConfig.szDivisionIP, sizeof(g_appConfig.szDivisionIP), g_config.szDivisionIP);
        g_appConfig.wDivisionPort = g_config.wDivisionPort;
        g_appConfig.bApplyAutoStartService = g_config.bApplyAutoStartService ? TRUE : FALSE;

        g_net.SetArchProvider(&g_archStore);
        g_pluginLoader.LoadAll(g_hTabCtrl, GetModuleHandleA(NULL), g_szAppDir,
            &g_appConfig, &g_archStore, &g_net, SMCLogCallback);

        const std::vector<sLoadedPlugin>& plugins = g_pluginLoader.GetPlugins();
        for (size_t i = 0; i < plugins.size(); ++i)
        {
            if (plugins[i].pPlugin)
            {
                HWND hPluginWnd = plugins[i].pPlugin->GetWindowHandle();
                if (hPluginWnd && IsWindow(hPluginWnd))
                    SetParent(hPluginWnd, g_hTabCtrl);
            }
            TCITEMA tie = { 0 };
            tie.mask    = TCIF_TEXT;
            tie.pszText = const_cast<char*>(plugins[i].strName.c_str());
            TabCtrl_InsertItem(g_hTabCtrl, (int)i, &tie);
        }

        // Replay any buffered status updates after plugins are loaded.
        for (size_t b = 0; b < g_bufferedPackets.size(); ++b)
        {
            const BYTE* pData = g_bufferedPackets[b].vecPayload.empty() ? NULL : &g_bufferedPackets[b].vecPayload[0];
            g_pluginLoader.DispatchPacket(g_bufferedPackets[b].wOpcode, pData, (WORD)g_bufferedPackets[b].vecPayload.size());
        }
        g_bufferedPackets.clear();

        ResizeTabAndActivePlugin(hWnd);
    }

    void DispatchPacketToSystem(HWND hWnd, WORD wOpcode, const BYTE* pData, WORD wSize)
    {
        g_archStore.ApplyPacket(wOpcode, pData, wSize);
        if (wOpcode == 0xB204 || wOpcode == 0xB010)
            UpdateWindowTitle(hWnd);

        bool bHandled = (wOpcode == 0x2005 || wOpcode == 0xB204 || wOpcode == 0xB010 ||
                         wOpcode == 0xB011 || wOpcode == 0xB012 || wOpcode == 0x2001 ||
                         wOpcode == 0xB001 || wOpcode == 0xB002);

        if (g_pluginLoader.DispatchPacket(wOpcode, pData, wSize))
            bHandled = true;

        if (!bHandled)
            SMCLogFormat(SMC_LOG_WARNING, "unhandled msg : ^20x%x", (unsigned)wOpcode);
    }

    void PollNetworkPackets(HWND hWnd)
    {
        if (!g_net.IsConnected())
            return;

        while (g_net.HasPendingData())
        {
            WORD wOpcode = 0;
            std::vector<BYTE> vecPayload;
            if (!g_net.RecvPacket(wOpcode, vecPayload))
            {
                g_net.Disconnect();
                g_bLoggedIn = false;
                KillTimer(hWnd, IDT_KEEPALIVE);
                UpdateWindowTitle(hWnd);
                SMCLogCallback(SMC_LOG_FATAL, "connection closed");
                return;
            }

            if (wOpcode == 0x5000)
                continue;

            if (!HandleMassiveChunk(wOpcode, vecPayload))
                continue;

            const BYTE* pData = vecPayload.empty() ? NULL : &vecPayload[0];
            DispatchPacketToSystem(hWnd, wOpcode, pData, (WORD)vecPayload.size());
        }
    }

    void UpdateWindowTitle(HWND hWnd)
    {
        if (!hWnd)
            return;

        const CERT_DIVISION* pDiv = g_archStore.FindDivision(g_archStore.GetDivisionID());
        const char* pszDivName = (pDiv && pDiv->ab1[0]) ? (const char*)pDiv->ab1 : "Division";
        DWORD dwUsers = 0, dwDaily = 0, dwTotal = 0;
        g_archStore.GetDivisionStats(&dwUsers, &dwDaily, &dwTotal);

        char szTitle[512] = { 0 };
        if (g_net.IsConnected() && g_bLoggedIn)
        {
            sprintf_s(szTitle, sizeof(szTitle),
                "OpenSMC - Connected (%s:%u) | %s (%s) | Users: %lu",
                g_config.szDivisionIP, (unsigned)g_config.wDivisionPort,
                g_creds.szUsername, pszDivName, (unsigned long)dwUsers);
        }
        else if (g_net.IsConnected())
        {
            sprintf_s(szTitle, sizeof(szTitle), "OpenSMC - Authenticating (%s:%u)", g_config.szDivisionIP, (unsigned)g_config.wDivisionPort);
        }
        else
        {
            sprintf_s(szTitle, sizeof(szTitle), "OpenSMC - Disconnected (%s:%u)", g_config.szDivisionIP, (unsigned)g_config.wDivisionPort);
        }
        SetWindowTextA(hWnd, szTitle);
    }

    void ResizeTabAndActivePlugin(HWND hWnd)
    {
        if (!g_hTabCtrl)
            return;

        RECT rc;
        GetClientRect(hWnd, &rc);
        int cx = rc.right - rc.left;
        int cy = rc.bottom - rc.top;
        if (cx < 40) cx = 40;
        if (cy < 80) cy = 80;

        int nSplitY = (int)(cy * g_fSplitRatio);
        if (nSplitY < 100) nSplitY = 100;
        if (nSplitY > cy - 60) nSplitY = cy - 60;

        MoveWindow(g_hTabCtrl, 0, 0, cx, nSplitY - kSplitterHeight / 2, TRUE);
        if (g_hLogList)
        {
            int nLogY = nSplitY + (kSplitterHeight - kSplitterHeight / 2);
            int nLogH = cy - nLogY;
            if (nLogH < 20) nLogH = 20;
            MoveWindow(g_hLogList, 0, nLogY, cx, nLogH, TRUE);

            int nLogColW = cx - 60 - 160 - GetSystemMetrics(SM_CXVSCROLL) - 6;
            if (nLogColW < 360) nLogColW = 360;
            ListView_SetColumnWidth(g_hLogList, 1, nLogColW);
        }

        RECT rcTab = { 0 };
        GetClientRect(g_hTabCtrl, &rcTab);
        TabCtrl_AdjustRect(g_hTabCtrl, FALSE, &rcTab);

        int nSel = TabCtrl_GetCurSel(g_hTabCtrl);
        if (nSel < 0) nSel = 0;
        const std::vector<sLoadedPlugin>& plugins = g_pluginLoader.GetPlugins();
        for (size_t i = 0; i < plugins.size(); ++i)
        {
            HWND hPluginWnd = plugins[i].pPlugin ? plugins[i].pPlugin->GetWindowHandle() : NULL;
            if (!hPluginWnd)
                continue;
            MoveWindow(hPluginWnd, rcTab.left, rcTab.top, rcTab.right - rcTab.left, rcTab.bottom - rcTab.top, TRUE);
            ShowWindow(hPluginWnd, ((int)i == nSel) ? SW_SHOW : SW_HIDE);
        }
    }

    int GetSplitterY(HWND hWnd)
    {
        RECT rc;
        GetClientRect(hWnd, &rc);
        int cy = rc.bottom - rc.top;
        int y = (int)(cy * g_fSplitRatio);
        if (y < 100) y = 100;
        if (y > cy - 60) y = cy - 60;
        return y;
    }

    LRESULT CALLBACK MainWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        switch (uMsg)
        {
        case WM_CREATE:
        {
            g_hTabCtrl = CreateWindowExA(0, WC_TABCONTROLA, "",
                WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                0, 0, 100, 100, hWnd, (HMENU)(INT_PTR)IDC_MAIN_TAB, GetModuleHandleA(NULL), NULL);

            // CLogWindow (SMC.exe 0x404390): WS_EX_CLIENTEDGE, 0x50000005, ext style 0x130, Type/Log/Time columns.
            g_hLogList = CreateWindowExA(WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
                WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
                0, 0, 100, 100, hWnd, (HMENU)(INT_PTR)IDC_LOG_LIST, GetModuleHandleA(NULL), NULL);
            if (g_hLogList)
            {
                g_hLogFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
                SendMessageA(g_hLogList, WM_SETFONT, (WPARAM)g_hLogFont, TRUE);
                ListView_SetExtendedListViewStyle(g_hLogList,
                    LVS_EX_FULLROWSELECT | LVS_EX_HEADERDRAGDROP | LVS_EX_FLATSB);

                LVCOLUMNA col = { 0 };
                col.mask = LVCF_TEXT | LVCF_WIDTH;

                col.pszText = const_cast<char*>("Type"); col.cx = 60;
                ListView_InsertColumn(g_hLogList, 0, &col);
                col.pszText = const_cast<char*>("Log");  col.cx = 360;
                ListView_InsertColumn(g_hLogList, 1, &col);
                col.pszText = const_cast<char*>("Time"); col.cx = 160;
                ListView_InsertColumn(g_hLogList, 2, &col);
            }

            FlushPendingLogs();
            ResizeTabAndActivePlugin(hWnd);
            SetTimer(hWnd, IDT_NET_POLL, 50, NULL);
            SetTimer(hWnd, IDT_KEEPALIVE, 5000, NULL);
            return 0;
        }
        case WM_SIZE:
            ResizeTabAndActivePlugin(hWnd);
            return 0;
        case WM_SETCURSOR:
            if ((HWND)wParam == hWnd && LOWORD(lParam) == HTCLIENT)
            {
                POINT pt;
                GetCursorPos(&pt);
                ScreenToClient(hWnd, &pt);
                int splitY = GetSplitterY(hWnd);
                if (pt.y >= splitY - 4 && pt.y <= splitY + 4)
                {
                    SetCursor(LoadCursorA(NULL, IDC_SIZENS));
                    return TRUE;
                }
            }
            break;
        case WM_LBUTTONDOWN:
        {
            int y = (short)HIWORD(lParam);
            int splitY = GetSplitterY(hWnd);
            if (y >= splitY - 4 && y <= splitY + 4)
            {
                g_bDraggingSplitter = true;
                SetCapture(hWnd);
                SetCursor(LoadCursorA(NULL, IDC_SIZENS));
                return 0;
            }
            break;
        }
        case WM_MOUSEMOVE:
            if (g_bDraggingSplitter)
            {
                RECT rc;
                GetClientRect(hWnd, &rc);
                int cy = rc.bottom - rc.top;
                int y = (short)HIWORD(lParam);
                if (cy > 160)
                {
                    float r = (float)y / (float)cy;
                    if (r < 0.35f) r = 0.35f;
                    if (r > 0.92f) r = 0.92f;
                    g_fSplitRatio = r;
                    ResizeTabAndActivePlugin(hWnd);
                }
                return 0;
            }
            break;
        case WM_LBUTTONUP:
            if (g_bDraggingSplitter)
            {
                g_bDraggingSplitter = false;
                ReleaseCapture();
                return 0;
            }
            break;
        case WM_COMMAND:
            switch (LOWORD(wParam))
            {
            case IDM_FILE_RECONNECT:
            {
                char szEndpoint[320] = { 0 };
                sprintf_s(szEndpoint, sizeof(szEndpoint), "DivisionManager: %s:%u",
                    g_config.szDivisionIP, (unsigned)g_config.wDivisionPort);
                sSMCLoginCreds tempCreds = g_creds;
                if (ShowSMCLoginDialog(hWnd, tempCreds, szEndpoint))
                {
                    g_creds = tempCreds;
                    ClearTabsAndPlugins();
                    g_net.Disconnect();
                    if (PerformConnectAndLogin(hWnd))
                    {
                        LoadPluginsAndTabs(hWnd);
                        SetTimer(hWnd, IDT_KEEPALIVE, 5000, NULL);
                    }
                    UpdateWindowTitle(hWnd);
                }
                return 0;
            }
            case IDM_FILE_REFRESH:
                if (g_net.IsConnected() && g_bLoggedIn)
                {
                    g_net.SendPacket(0x7012, NULL, 0, false);
                    g_net.SendPacket(0x7204, NULL, 0, false);
                }
                return 0;
            case IDM_FILE_EXIT:
                DestroyWindow(hWnd);
                return 0;
            case IDM_HELP_ABOUT:
                MessageBoxA(hWnd, "OpenSMC - Clean-room C++ ServiceManager", "About OpenSMC", MB_ICONINFORMATION);
                return 0;
            }
            break;
        case WM_NOTIFY:
        {
            NMHDR* pNm = (NMHDR*)lParam;
            if (pNm && pNm->idFrom == IDC_MAIN_TAB && pNm->code == TCN_SELCHANGE)
            {
                ResizeTabAndActivePlugin(hWnd);
                return 0;
            }
            if (pNm && pNm->idFrom == IDC_LOG_LIST && pNm->code == NM_CUSTOMDRAW)
            {
                NMLVCUSTOMDRAW* pCd = (NMLVCUSTOMDRAW*)lParam;
                if (pCd->nmcd.dwDrawStage == CDDS_PREPAINT)
                    return CDRF_NOTIFYITEMDRAW;
                if (pCd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT)
                {
                    if (pCd->nmcd.lItemlParam == 2)
                        pCd->clrText = RGB(200, 0, 0);
                    else if (pCd->nmcd.lItemlParam == 1)
                        pCd->clrText = RGB(160, 80, 0);
                    else
                        pCd->clrText = RGB(0, 0, 0);
                    return CDRF_DODEFAULT;
                }
            }
            return 0;
        }
        case WM_TIMER:
            if (wParam == IDT_NET_POLL)
                PollNetworkPackets(hWnd);
            else if (wParam == IDT_KEEPALIVE)
            {
                if (g_net.IsConnected() && g_bLoggedIn)
                {
                    g_net.SendPacket(0x2002, NULL, 0, false);
                    g_net.SendPacket(0x7204, NULL, 0, false);
                }
            }
            return 0;
        case WM_DESTROY:
            KillTimer(hWnd, IDT_NET_POLL);
            KillTimer(hWnd, IDT_KEEPALIVE);
            ClearTabsAndPlugins();
            g_net.Disconnect();
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcA(hWnd, uMsg, wParam, lParam);
    }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    INITCOMMONCONTROLSEX icex = { sizeof(icex), ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES };
    InitCommonControlsEx(&icex);

    InitAppDirectory();
    LoadConfiguration();

    char szEndpoint[320] = { 0 };
    sprintf_s(szEndpoint, sizeof(szEndpoint), "DivisionManager: %s:%u",
        g_config.szDivisionIP, (unsigned)g_config.wDivisionPort);

    while (true)
    {
        if (!ShowSMCLoginDialog(NULL, g_creds, szEndpoint))
            return 0;
        if (PerformConnectAndLogin(NULL))
            break;
    }

    WNDCLASSEXA wc = { 0 };
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = MainWndProc;
    wc.hInstance     = hInstance;
    wc.hIcon         = LoadIconA(hInstance, MAKEINTRESOURCEA(101));
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = kMainWndClass;
    if (!RegisterClassExA(&wc))
        return 1;

    HMENU hMenuBar  = CreateMenu();
    HMENU hFileMenu = CreatePopupMenu();
    AppendMenuA(hFileMenu, MF_STRING, IDM_FILE_RECONNECT, "&Reconnect...");
    AppendMenuA(hFileMenu, MF_STRING, IDM_FILE_REFRESH,   "Re&fresh Status\tF5");
    AppendMenuA(hFileMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hFileMenu, MF_STRING, IDM_FILE_EXIT,      "E&xit");
    HMENU hHelpMenu = CreatePopupMenu();
    AppendMenuA(hHelpMenu, MF_STRING, IDM_HELP_ABOUT, "&About OpenSMC");
    AppendMenuA(hMenuBar, MF_POPUP, (UINT_PTR)hFileMenu, "&File");
    AppendMenuA(hMenuBar, MF_POPUP, (UINT_PTR)hHelpMenu, "&Help");

    g_hMainWnd = CreateWindowExA(0, kMainWndClass, "OpenSMC",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1180, 780,
        NULL, hMenuBar, hInstance, NULL);
    if (!g_hMainWnd)
        return 1;

    LoadPluginsAndTabs(g_hMainWnd);
    UpdateWindowTitle(g_hMainWnd);
    ShowWindow(g_hMainWnd, nCmdShow);
    UpdateWindow(g_hMainWnd);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0)
    {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_F5)
        {
            SendMessageA(g_hMainWnd, WM_COMMAND, IDM_FILE_REFRESH, 0);
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return (int)msg.wParam;
}
