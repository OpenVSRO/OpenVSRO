#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0501
#endif
#include <winsock2.h>
#include <windows.h>
#include <commctrl.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <vector>
#include <map>
#include <string>
#include "../../include/SMCPlugin.h"
#include "../../include/SMArch.h"
#include "BSNet/Msg.h"

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "winmm.lib")

// ServerControl resource IDs from OpenSMC/res/ServerControl.res.
enum eServerControlResIDs
{
    IDI_SC_ICON_BASE_RED    = 114, // 0x72: Red square dot (offline)
    IDI_SC_ICON_BASE_GREEN  = 115, // 0x73: Green square dot (online)
    IDI_SC_STATE_0          = 103, // 0x67: Offline / None
    IDI_SC_STATE_1          = 107, // 0x6b
    IDI_SC_STATE_2          = 109, // 0x6d
    IDI_SC_STATE_3          = 104, // 0x68
    IDI_SC_STATE_4          = 110, // 0x6e: Standby
    IDI_SC_STATE_5          = 108, // 0x6c: Operating / Running
    IDI_SC_STATE_6          = 106, // 0x6a: Fault / ping-fail overlay
    IDI_SC_STATE_7          = 105, // 0x69

    IDD_ALARM_DLG           = 117,
    IDC_ALARM_LIST          = 116,
    IDC_ALARM_PROGRESS      = 1000,
    IDC_ALARM_STOP          = 1001,
    IDC_ALARM_TIME          = 1004,
    IDC_ALARM_STOP_NOMORE   = 1008,

    IDD_CHANGE_SHARD_DATA   = 121,
    IDC_SHARD_EDIT_NAME     = 1009,
    IDC_SHARD_EDIT_MAXUSER  = 1010,
    IDC_SHARD_OLD_NAME      = 1011,
    IDC_SHARD_OLD_MAXUSER   = 1012,

    IDD_FIND_SHARD_BY_ID    = 124,
    IDC_FIND_SHARD_EDIT_ID  = 1013,

    IDW_ALARM_WAVE          = 122
};

enum eCardType
{
    CARD_COMMON  = 0,
    CARD_SHARD   = 1,
    CARD_MACHINE = 2
};

enum eTimers
{
    IDT_PING_AND_PERF   = 0x101,
    IDT_BLINK_DEACT     = 0x1001,
    IDT_SHUTDOWN_STEP   = 0x1002,
    IDT_ALARM_BEEP      = 0x1003
};

// Dynamic context menu command IDs.
enum eMenuCmdIDs
{
    CMD_HIDE_FIGURE         = 10,
    CMD_LAUNCH_ALL          = 11,
    CMD_LAUNCH_NON_AUTO     = 12,
    CMD_SHUTDOWN_ALL        = 13,
    CMD_START_SERVICE       = 14,
    CMD_STOP_SERVICE        = 15,
    CMD_TOGGLE_CARD_ALARM   = 16,
    CMD_CHANGE_NAME         = 17,
    CMD_CHANGE_MAXUSER      = 18,
    CMD_SVC_OPERATING       = 19,
    CMD_SVC_EXAMINE         = 20,
    CMD_SVC_HIDDEN          = 21,
    CMD_SHOW_SUSPECTED      = 22,
    CMD_REFRESH_FRANCHISE   = 23,
    CMD_REFRESH_ARTICLE     = 24,

    CMD_CANVAS_RESET_SCROLL = 40,
    CMD_CANVAS_REARRANGE    = 41,
    CMD_CANVAS_TOGGLE_ALARM = 42,
    CMD_CANVAS_START_ALL    = 43,
    CMD_CANVAS_ALL_OPER     = 44,
    CMD_CANVAS_ALL_EXAM     = 45,
    CMD_CANVAS_LAUNCH_ALL   = 46,
    CMD_CANVAS_SHUTDOWN_ALL = 47,
    CMD_CANVAS_REG_SUSP     = 48,
    CMD_CANVAS_UNREG_SUSP   = 49,

    CMD_LAUNCH_BODY_BASE    = 0x10000,
    CMD_SHUTDOWN_BODY_BASE  = 0x20000,
    CMD_SHOW_CARD_BASE      = 0x30000
};

// Palette from ServerControl.dll @ 0x1005a3f8 (^0 .. ^9).
static const COLORREF kTagPalette[10] =
{
    RGB(0,   0,   0),   // ^0 Black
    RGB(180, 0,   180), // ^1 Dark Magenta
    RGB(255, 0,   0),   // ^2 Red
    RGB(128, 128, 128), // ^3 Gray
    RGB(0,   0,   255), // ^4 Blue
    RGB(255, 255, 255), // ^5 White
    RGB(255, 0,   255), // ^6 Magenta
    RGB(255, 255, 0),   // ^7 Yellow
    RGB(0,   128, 0),   // ^8 Dark Green
    RGB(134, 128, 5)    // ^9 Olive
};

struct sArchCard
{
    int       nType;         // eCardType
    RECT      rcBounds;      // Virtual canvas bounds (in +0..+15 order)
    RECT      rcDefault;     // Default arranged pos for RearrangeFigure
    int       nHeaderH;      // 80 (0x50)
    int       nRowHeight;    // 70 (0x46)
    int       nCollapsedH;   // 60 (0x3c)
    bool      bExpanded;
    bool      bVisible;
    bool      bAlarmEnabled;
    COLORREF  crBg;
    COLORREF  crHeader;
    COLORREF  crBorder;
    COLORREF  crFocusBorder;
    std::string strExpandedTitle;
    std::string strCollapsedTitle;

    BYTE      byDivisionID;
    WORD      wShardID;
    size_t    nMachineStartIndex; // For CARD_MACHINE (groups of 7)

    std::vector<WORD> vecBodyIDs;    // Sorted body IDs for CARD_COMMON / CARD_SHARD
    std::vector<DWORD> vecMachineIDs;// Up to 7 machine IDs for CARD_MACHINE
};

struct sShutdownStep
{
    WORD  wBodyID;
    DWORD dwExecuteAtTick;
    bool  bForceKill;
    bool  bWarnedTimeout;
};

struct sShardDlgParam
{
    int   nMode; // 0 = Change Name, 1 = Change MaxUser
    WORD  wShardID;
    char  szOldName[64];
    WORD  wOldMaxUser;
    char  szNewName[64];
    WORD  wNewMaxUser;
};

namespace
{
    const char* const kHostWndClass = "OpenSMC_ServerControlWindow";
    const char* const kArchWndClass = "OpenSMC_ArchitectureView";

    bool CompareBodyIdAsc(WORD a, WORD b) { return a < b; }

    void WriteByteBuf(std::vector<BYTE>& buf, BYTE v) { buf.push_back(v); }
    void WriteWordBuf(std::vector<BYTE>& buf, WORD v)
    {
        size_t pos = buf.size();
        buf.resize(pos + 2);
        memcpy(&buf[pos], &v, 2);
    }
    void WriteDwordBuf(std::vector<BYTE>& buf, DWORD v)
    {
        size_t pos = buf.size();
        buf.resize(pos + 4);
        memcpy(&buf[pos], &v, 4);
    }
    void WriteStrBuf(std::vector<BYTE>& buf, const char* s)
    {
        WORD len = s ? (WORD)strlen(s) : 0;
        WriteWordBuf(buf, len);
        if (len > 0)
            buf.insert(buf.end(), (const BYTE*)s, (const BYTE*)s + len);
    }

    std::string ReadPacketString(const BYTE* pData, size_t nLen, size_t& pos)
    {
        if (pos + 2 > nLen)
            return std::string();
        WORD wLen = 0;
        memcpy(&wLen, pData + pos, 2);
        pos += 2;
        if (pos + wLen > nLen)
            wLen = (WORD)(nLen - pos);
        std::string s((const char*)(pData + pos), wLen);
        pos += wLen;
        return s;
    }

    const char* GetModuleSafeName(const ISMArchProvider* pArch, const SERVER_BODY* pBody)
    {
        if (!pBody)
            return "";
        if (pBody->pModule && pBody->pModule->szName[0])
            return pBody->pModule->szName;
        if (pArch)
        {
            const CERT_MODULE* pMod = pArch->FindModuleById(pBody->byModuleID);
            if (pMod && pMod->szName[0])
                return pMod->szName;
        }
        return "Unknown";
    }

    const char* GetShardSafeName(const CERT_SHARD* pShard)
    {
        if (!pShard)
            return "";
        const char* psz = (const char*)pShard->ab3 + 1;
        return psz[0] ? psz : "";
    }

    const char* GetMachineSafeName(const CERT_MACHINE* pMach)
    {
        if (!pMach)
            return "";
        const char* psz = (const char*)pMach->ab5;
        return psz[0] ? psz : "";
    }

    bool IsBodyOffline(int nState)
    {
        return (nState == 0 || nState == 8);
    }

    bool IsBodyControllableModule(const ISMArchProvider* pArch, const SERVER_BODY* pBody)
    {
        const char* pszName = GetModuleSafeName(pArch, pBody);
        return (_stricmp(pszName, "GlobalManager") != 0 &&
                _stricmp(pszName, "Certification") != 0 &&
                _stricmp(pszName, "MachineManager") != 0);
    }

    INT_PTR CALLBACK ChangeShardDlgProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        sShardDlgParam* pParam = (sShardDlgParam*)GetWindowLongPtrA(hDlg, GWLP_USERDATA);
        switch (uMsg)
        {
        case WM_INITDIALOG:
        {
            pParam = (sShardDlgParam*)lParam;
            SetWindowLongPtrA(hDlg, GWLP_USERDATA, (LONG_PTR)pParam);
            if (pParam)
            {
                SetDlgItemTextA(hDlg, IDC_SHARD_OLD_NAME, pParam->szOldName);
                char szMax[32] = { 0 };
                sprintf_s(szMax, sizeof(szMax), "%u", (unsigned)pParam->wOldMaxUser);
                SetDlgItemTextA(hDlg, IDC_SHARD_OLD_MAXUSER, szMax);

                SetDlgItemTextA(hDlg, IDC_SHARD_EDIT_NAME, pParam->szOldName);
                SetDlgItemTextA(hDlg, IDC_SHARD_EDIT_MAXUSER, szMax);

                EnableWindow(GetDlgItem(hDlg, IDC_SHARD_EDIT_NAME), pParam->nMode == 0 ? TRUE : FALSE);
                EnableWindow(GetDlgItem(hDlg, IDC_SHARD_EDIT_MAXUSER), pParam->nMode != 0 ? TRUE : FALSE);
                SetFocus(GetDlgItem(hDlg, (pParam->nMode == 0) ? IDC_SHARD_EDIT_NAME : IDC_SHARD_EDIT_MAXUSER));
            }
            return FALSE;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == IDOK && pParam)
            {
                if (pParam->nMode == 0)
                    GetDlgItemTextA(hDlg, IDC_SHARD_EDIT_NAME, pParam->szNewName, sizeof(pParam->szNewName));
                else
                    pParam->wNewMaxUser = (WORD)GetDlgItemInt(hDlg, IDC_SHARD_EDIT_MAXUSER, NULL, FALSE);
                EndDialog(hDlg, IDOK);
                return TRUE;
            }
            if (LOWORD(wParam) == IDCANCEL)
            {
                EndDialog(hDlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        return FALSE;
    }

    INT_PTR CALLBACK FindShardDlgProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        WORD* pwOutID = (WORD*)GetWindowLongPtrA(hDlg, GWLP_USERDATA);
        switch (uMsg)
        {
        case WM_INITDIALOG:
            SetWindowLongPtrA(hDlg, GWLP_USERDATA, lParam);
            SetWindowTextA(GetDlgItem(hDlg, IDOK), "OK");
            SetWindowTextA(GetDlgItem(hDlg, IDCANCEL), "Cancel");
            SetFocus(GetDlgItem(hDlg, IDC_FIND_SHARD_EDIT_ID));
            return FALSE;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDOK && pwOutID)
            {
                *pwOutID = (WORD)GetDlgItemInt(hDlg, IDC_FIND_SHARD_EDIT_ID, NULL, FALSE);
                EndDialog(hDlg, IDOK);
                return TRUE;
            }
            if (LOWORD(wParam) == IDCANCEL)
            {
                EndDialog(hDlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        return FALSE;
    }
}

class CServerControlPlugin : public IPlugin
{
public:
    CServerControlPlugin()
        : m_pArch(NULL),
          m_pConn(NULL),
          m_hPluginModule(NULL),
          m_pfnLog(NULL),
          m_bApplyAutoStartService(FALSE),
          m_hMainWnd(NULL),
          m_hArchWnd(NULL),
          m_hAlarmDlg(NULL),
          m_hAlarmList(NULL),
          m_hFontNormal(NULL),
          m_hFontAlert(NULL),
          m_hMemDC(NULL),
          m_hMemBmp(NULL),
          m_nMemW(0),
          m_nMemH(0),
          m_hIconRed(NULL),
          m_hIconGreen(NULL),
          m_hCursorArrow(NULL),
          m_hCursorPan(NULL),
          m_bDetailStats(false),
          m_bGlobalAlarmDeactivated(false),
          m_bBlinkOn(false),
          m_dwLastBlinkTick(0),
          m_bAlarmRinging(false),
          m_bNoMoreAlarm(false),
          m_nAlarmProgress(0),
          m_nScrollX(0),
          m_nScrollY(0),
          m_nFocusCardIndex(-1),
          m_nDragMode(0),
          m_nDragCardIndex(-1)
    {
        memset(m_szAppDir, 0, sizeof(m_szAppDir));
        memset(m_hStateIcons, 0, sizeof(m_hStateIcons));
        memset(&m_ptDragLast, 0, sizeof(m_ptDragLast));
    }

    virtual ~CServerControlPlugin()
    {
        StopAlarmSound();
        SaveLayoutConfig();
        if (m_hAlarmDlg && IsWindow(m_hAlarmDlg))
        {
            DestroyWindow(m_hAlarmDlg);
            m_hAlarmDlg = NULL;
        }
        if (m_hMainWnd && IsWindow(m_hMainWnd))
        {
            DestroyWindow(m_hMainWnd);
            m_hMainWnd = NULL;
        }
        ReleaseGdiResources();
    }

    virtual bool Init(sPluginCreateInfo* pInfo)
    {
        return Initialize(pInfo);
    }

    virtual void Cleanup()
    {
        if (m_hMainWnd && IsWindow(m_hMainWnd))
        {
            DestroyWindow(m_hMainWnd);
            m_hMainWnd = NULL;
        }
        ReleaseGdiResources();
    }

    virtual HWND GetWindowHandle() const { return m_hMainWnd; }

    virtual bool OnMsg(CMsg* pGlobalMsg, CMsg* pPluginMsg)
    {
        CMsg* pMsg = pPluginMsg ? pPluginMsg : pGlobalMsg;
        if (!pMsg)
            return false;
        WORD wOpcode = pMsg->GetOpcode();
        WORD wSize = pMsg->GetUnreadSize();
        const BYTE* pData = (wSize > 0) ? (pMsg->m_pData + pMsg->m_wReadPos) : NULL;
        return OnPacket(wOpcode, pData, wSize);
    }

    virtual const char* GetName() const { return "ServerControl"; }

    bool Initialize(sPluginCreateInfo* pInfo)
    {
        if (!pInfo || pInfo->nMode == 1 || !pInfo->hParentWnd)
            return false;

        m_pArch                  = pInfo->pServerArch;
        m_pConn                  = pInfo->pNet;
        m_hPluginModule          = pInfo->hPluginModule;
        m_pfnLog                 = pInfo->pfnLog;
        m_bApplyAutoStartService = pInfo->pAppConfig ? pInfo->pAppConfig->bApplyAutoStartService : FALSE;
        if (GetModuleFileNameA(pInfo->hAppModule, m_szAppDir, sizeof(m_szAppDir)) > 0)
        {
            char* pSlash = strrchr(m_szAppDir, '\\');
            if (pSlash) *pSlash = '\0';
        }

        m_bDetailStats = (m_pArch && m_pArch->HasSecuritySetting("Detail_Statistics"));
        m_hCursorArrow = LoadCursorA(NULL, IDC_ARROW);
        m_hCursorPan   = LoadCursorA(NULL, IDC_SIZEALL);

        LoadResourceIcons();

        // Register window classes idempotently across multiple loads in one process.
        WNDCLASSEXA wcHost = { 0 };
        wcHost.cbSize        = sizeof(wcHost);
        wcHost.lpfnWndProc   = HostWndProc;
        wcHost.hInstance     = m_hPluginModule;
        wcHost.hCursor       = m_hCursorArrow;
        wcHost.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wcHost.lpszClassName = kHostWndClass;
        RegisterClassExA(&wcHost);

        WNDCLASSEXA wcArch = { 0 };
        wcArch.cbSize        = sizeof(wcArch);
        wcArch.style         = CS_DBLCLKS;
        wcArch.lpfnWndProc   = ArchWndProc;
        wcArch.hInstance     = m_hPluginModule;
        wcArch.hCursor       = m_hCursorArrow;
        wcArch.hbrBackground = NULL;
        wcArch.lpszClassName = kArchWndClass;
        RegisterClassExA(&wcArch);

        m_hMainWnd = CreateWindowExA(0, kHostWndClass, "ServerControlWindow",
            WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
            0, 0, 900, 600, pInfo->hParentWnd, NULL, m_hPluginModule, this);
        if (!m_hMainWnd)
            return false;

        if (pInfo->pszOutName)
            strcpy_s(pInfo->pszOutName, MAX_PATH, "ServerControl");

        // Startup queries matching ServerControl.dll 0x10011140 + 0x10011410.
        if (m_pConn && m_pConn->IsConnected())
        {
            m_pConn->SendPacket(0x7012, NULL, 0, false);
            QueryAllPingsAndPerf();
        }
        return true;
    }

    bool OnPacket(WORD wOpcode, const BYTE* pData, WORD wSize)
    {
        switch (wOpcode)
        {
        case 0x2005:
            Handle2005StateChange();
            InvalidateCanvas();
            return true;

        case 0xB005:
            HandleB005Ping(pData, wSize);
            InvalidateCanvas();
            return true;

        case 0xB006:
            HandleB006Launch(pData, wSize);
            InvalidateCanvas();
            return true;

        case 0xB007:
            HandleB007Shutdown(pData, wSize);
            InvalidateCanvas();
            return true;

        case 0xB008:
            HandleB008OperateService(pData, wSize);
            InvalidateCanvas();
            return true;

        case 0xB009:
            HandleB009Perf(pData, wSize);
            InvalidateCanvas();
            return true;

        case 0xB010:
            HandleB010ShardSetting(pData, wSize);
            UpdateShardCardTitles();
            InvalidateCanvas();
            return true;

        case 0xB011:
            HandleB011ShardServiceType(pData, wSize);
            InvalidateCanvas();
            return true;

        case 0xB012:
        case 0xB204:
            InvalidateCanvas();
            return true;

        case 0xB202:
            HandleSimpleResult(wOpcode, pData, wSize, "refresh article");
            return true;

        case 0xB205:
            HandleSimpleResult(wOpcode, pData, wSize, "refresh franchise IP");
            return true;

        case 0xB308:
            HandleSimpleResult(wOpcode, pData, wSize, "shutdown server process (force)");
            InvalidateCanvas();
            return true;

        case 0x8014:
            Handle8014SuspectedUsers(pData, wSize);
            return true;
        }
        return false;
    }

private:
    ISMArchProvider* m_pArch;
    ISMConnection*   m_pConn;
    HMODULE          m_hPluginModule;
    PFN_SMCLog       m_pfnLog;
    BOOL             m_bApplyAutoStartService;
    char             m_szAppDir[MAX_PATH];

    HWND             m_hMainWnd;
    HWND             m_hArchWnd;
    HWND             m_hAlarmDlg;
    HWND             m_hAlarmList;

    HFONT            m_hFontNormal;
    HFONT            m_hFontAlert;
    HDC              m_hMemDC;
    HBITMAP          m_hMemBmp;
    int              m_nMemW;
    int              m_nMemH;

    HICON            m_hIconRed;
    HICON            m_hIconGreen;
    HICON            m_hStateIcons[8];
    HCURSOR          m_hCursorArrow;
    HCURSOR          m_hCursorPan;

    bool             m_bDetailStats;
    bool             m_bGlobalAlarmDeactivated;
    bool             m_bBlinkOn;
    DWORD            m_dwLastBlinkTick;
    bool             m_bAlarmRinging;
    bool             m_bNoMoreAlarm;
    int              m_nAlarmProgress;

    int              m_nScrollX;
    int              m_nScrollY;
    int              m_nFocusCardIndex;
    int              m_nDragMode;      // 0=none, 1=card drag, 2=canvas pan
    int              m_nDragCardIndex;
    POINT            m_ptDragLast;

    std::vector<sArchCard>       m_cards;
    std::map<WORD, WORD>         m_mapPingFails;
    std::map<WORD, DWORD>        m_mapControlLocks;
    std::map<WORD, int>          m_mapPrevBodyState;
    std::vector<sShutdownStep>   m_shutdownQueue;

    void Log(DWORD dwTypeFlags, const char* pszFmt, ...)
    {
        if (!m_pfnLog || !pszFmt)
            return;
        char szBuf[1024] = { 0 };
        va_list args;
        va_start(args, pszFmt);
        vsprintf_s(szBuf, sizeof(szBuf), pszFmt, args);
        va_end(args);
        m_pfnLog(dwTypeFlags, szBuf);
    }

    void LoadResourceIcons()
    {
        m_hIconRed   = (HICON)LoadImageA(m_hPluginModule, MAKEINTRESOURCEA(IDI_SC_ICON_BASE_RED),   IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
        m_hIconGreen = (HICON)LoadImageA(m_hPluginModule, MAKEINTRESOURCEA(IDI_SC_ICON_BASE_GREEN), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);

        const int stateIds[8] =
        {
            IDI_SC_STATE_0, IDI_SC_STATE_1, IDI_SC_STATE_2, IDI_SC_STATE_3,
            IDI_SC_STATE_4, IDI_SC_STATE_5, IDI_SC_STATE_6, IDI_SC_STATE_7
        };
        for (int i = 0; i < 8; ++i)
            m_hStateIcons[i] = LoadIconA(m_hPluginModule, MAKEINTRESOURCEA(stateIds[i]));
    }

    void ReleaseGdiResources()
    {
        if (m_hMemBmp) { DeleteObject(m_hMemBmp); m_hMemBmp = NULL; }
        if (m_hMemDC)  { DeleteDC(m_hMemDC);     m_hMemDC  = NULL; }
        if (m_hFontNormal) { DeleteObject(m_hFontNormal); m_hFontNormal = NULL; }
        if (m_hFontAlert)  { DeleteObject(m_hFontAlert);  m_hFontAlert  = NULL; }
    }

    void EnsureBackBuffer(HDC hdcWindow, int cx, int cy)
    {
        if (cx < 1) cx = 1;
        if (cy < 1) cy = 1;

        if (!m_hFontNormal)
        {
            int nH = -MulDiv(8, GetDeviceCaps(hdcWindow, LOGPIXELSY), 72);
            m_hFontNormal = CreateFontA(nH, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, "Tahoma");
        }
        if (!m_hFontAlert)
        {
            int nH = -MulDiv(24, GetDeviceCaps(hdcWindow, LOGPIXELSY), 72);
            m_hFontAlert = CreateFontA(nH, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, "Arial");
        }
        if (m_hMemDC && m_nMemW >= cx && m_nMemH >= cy)
            return;

        if (m_hMemBmp) { DeleteObject(m_hMemBmp); m_hMemBmp = NULL; }
        if (!m_hMemDC)
            m_hMemDC = CreateCompatibleDC(hdcWindow);
        m_hMemBmp = CreateCompatibleBitmap(hdcWindow, cx, cy);
        SelectObject(m_hMemDC, m_hMemBmp);
        m_nMemW = cx;
        m_nMemH = cy;
    }

    void DrawColoredText(HDC hdc, int x, int y, const char* pszFmt, ...)
    {
        if (!hdc || !pszFmt)
            return;
        char szBuf[1024] = { 0 };
        va_list args;
        va_start(args, pszFmt);
        vsprintf_s(szBuf, sizeof(szBuf), pszFmt, args);
        va_end(args);

        COLORREF crCur = kTagPalette[0];
        COLORREF crOld = SetTextColor(hdc, crCur);
        int curX = x;

        const char* pSegStart = szBuf;
        for (const char* p = szBuf; ; ++p)
        {
            bool bTag = (*p == '^' && p[1] >= '0' && p[1] <= '9');
            bool bEnd = (*p == '\0');
            if ((bTag || bEnd) && p > pSegStart)
            {
                int nChars = (int)(p - pSegStart);
                SIZE sz = { 0 };
                GetTextExtentPoint32A(hdc, pSegStart, nChars, &sz);
                TextOutA(hdc, curX, y, pSegStart, nChars);
                curX += sz.cx;
            }
            if (bEnd)
                break;
            if (bTag)
            {
                crCur = kTagPalette[p[1] - '0'];
                SetTextColor(hdc, crCur);
                p += 1;
                pSegStart = p + 1;
            }
        }
        SetTextColor(hdc, crOld);
    }

    static void DrawRoundBox(HDC hdc, int l, int t, int r, int b, int rx, int ry,
                             COLORREF crFill, COLORREF crPen, int penWidth)
    {
        HBRUSH hBr = CreateSolidBrush(crFill);
        HPEN   hPen = CreatePen(PS_SOLID, penWidth, crPen);
        HGDIOBJ hOldBr  = SelectObject(hdc, hBr);
        HGDIOBJ hOldPen = SelectObject(hdc, hPen);
        RoundRect(hdc, l, t, r, b, rx, ry);
        SelectObject(hdc, hOldPen);
        SelectObject(hdc, hOldBr);
        DeleteObject(hPen);
        DeleteObject(hBr);
    }

    static void DrawLineColor(HDC hdc, int x1, int y1, int x2, int y2, COLORREF cr, int width)
    {
        HPEN hPen = CreatePen(PS_SOLID, width, cr);
        HGDIOBJ hOld = SelectObject(hdc, hPen);
        MoveToEx(hdc, x1, y1, NULL);
        LineTo(hdc, x2, y2);
        SelectObject(hdc, hOld);
        DeleteObject(hPen);
    }

    static void FormatShardTitles(const CERT_SHARD* pShard, std::string& outExp, std::string& outCol)
    {
        const char* pszName = GetShardSafeName(pShard);
        char szExp[260] = { 0 };
        char szCol[260] = { 0 };
        sprintf_s(szExp, sizeof(szExp), "^3Shard[^0%u^3][^0%s^3]", (unsigned)pShard->wID, pszName);
        sprintf_s(szCol, sizeof(szCol), "Shard[%s]", pszName);
        outExp = szExp;
        outCol = szCol;
    }

    void UpdateCardBottom(sArchCard& card)
    {
        if (card.bExpanded)
        {
            int nRows = (card.nType == CARD_MACHINE) ? (int)card.vecMachineIDs.size() : (int)card.vecBodyIDs.size();
            card.rcBounds.bottom = card.rcBounds.top + card.nHeaderH + nRows * card.nRowHeight;
        }
        else
        {
            card.rcBounds.bottom = card.rcBounds.top + card.nCollapsedH;
        }
    }

    void RebuildCardsFromArch()
    {
        m_cards.clear();
        m_mapPrevBodyState.clear();
        if (!m_pArch)
            return;

        BYTE byCurDivID = m_pArch->GetDivisionID();
        const CERT_DIVISION* pDiv = m_pArch->FindDivision(byCurDivID);
        const char* pszDivName = (pDiv && pDiv->ab1[0]) ? (const char*)pDiv->ab1 : "Division";

        // 1. Common card (excludes MachineManager and Certification per 0x10007510)
        sArchCard commonCard;
        commonCard.nType        = CARD_COMMON;
        commonCard.bExpanded    = false;
        commonCard.bVisible     = true;
        commonCard.bAlarmEnabled = true;
        commonCard.nHeaderH     = 80;
        commonCard.nRowHeight   = 70;
        commonCard.nCollapsedH  = 60;
        commonCard.crBg         = RGB(200, 200, 200);
        commonCard.crHeader     = RGB(120, 120, 120);
        commonCard.crBorder     = RGB(0, 0, 0);
        commonCard.crFocusBorder= RGB(0, 0, 255);
        commonCard.byDivisionID = byCurDivID;
        commonCard.wShardID     = 0;
        commonCard.nMachineStartIndex = 0;

        SetRect(&commonCard.rcBounds, 10, 10, 10 + 180, 10 + 60);
        commonCard.rcDefault = commonCard.rcBounds;

        {
            char szExp[260] = { 0 }, szCol[260] = { 0 };
            sprintf_s(szExp, sizeof(szExp), "^3Common[^0%s^3]", pszDivName);
            sprintf_s(szCol, sizeof(szCol), "Common[%s]", pszDivName);
            commonCard.strExpandedTitle  = szExp;
            commonCard.strCollapsedTitle = szCol;
        }

        const ServerBodyList* pBodyList = m_pArch->GetBodyList();
        if (pBodyList)
        {
            for (ServerBodyList::const_iterator it = pBodyList->begin(); it != pBodyList->end(); ++it)
            {
                const SERVER_BODY* pBody = *it;
                if (!pBody)
                    continue;
                m_mapPrevBodyState[pBody->wID] = pBody->nState;

                if (pBody->byDivisionID == byCurDivID && pBody->wShardID == 0)
                {
                    const char* pszMod = GetModuleSafeName(m_pArch, pBody);
                    if (_stricmp(pszMod, "MachineManager") != 0 && _stricmp(pszMod, "Certification") != 0)
                        commonCard.vecBodyIDs.push_back(pBody->wID);
                }
            }
        }
        std::sort(commonCard.vecBodyIDs.begin(), commonCard.vecBodyIDs.end(), CompareBodyIdAsc);
        m_cards.push_back(commonCard);

        // 2. Shard cards (start X=200, stride 190)
        int curX = 200;
        const CertShardList* pShardList = m_pArch->GetShardList();
        if (pShardList)
        {
            for (CertShardList::const_iterator sit = pShardList->begin(); sit != pShardList->end(); ++sit)
            {
                const CERT_SHARD* pShard = *sit;
                if (!pShard)
                    continue;

                sArchCard shardCard;
                shardCard.nType         = CARD_SHARD;
                shardCard.bExpanded     = false;
                shardCard.bVisible      = true;
                shardCard.bAlarmEnabled = true;
                shardCard.nHeaderH      = 80;
                shardCard.nRowHeight    = 70;
                shardCard.nCollapsedH   = 60;
                shardCard.crBg          = RGB(200, 200, 255);
                shardCard.crHeader      = RGB(120, 120, 140);
                shardCard.crBorder      = RGB(0, 0, 0);
                shardCard.crFocusBorder = RGB(0, 0, 255);
                shardCard.byDivisionID  = byCurDivID;
                shardCard.wShardID      = pShard->wID;
                shardCard.nMachineStartIndex = 0;

                SetRect(&shardCard.rcBounds, curX, 10, curX + 180, 10 + 60);
                shardCard.rcDefault = shardCard.rcBounds;
                FormatShardTitles(pShard, shardCard.strExpandedTitle, shardCard.strCollapsedTitle);

                if (pBodyList)
                {
                    for (ServerBodyList::const_iterator bit = pBodyList->begin(); bit != pBodyList->end(); ++bit)
                    {
                        const SERVER_BODY* pBody = *bit;
                        if (pBody && pBody->wShardID == pShard->wID)
                            shardCard.vecBodyIDs.push_back(pBody->wID);
                    }
                }
                std::sort(shardCard.vecBodyIDs.begin(), shardCard.vecBodyIDs.end(), CompareBodyIdAsc);
                m_cards.push_back(shardCard);
                curX += 190;
            }
        }

        // 3. ServerMachine cards (groups of 7, width 230, stride 240)
        std::vector<const CERT_MACHINE*> vecMachines;
        const CertMachineList* pMachList = m_pArch->GetMachineList();
        if (pMachList)
        {
            for (CertMachineList::const_iterator mit = pMachList->begin(); mit != pMachList->end(); ++mit)
                vecMachines.push_back(*mit);
        }
        size_t nMachCount = vecMachines.size();
        for (size_t m = 0; m < nMachCount; m += 7)
        {
            sArchCard machCard;
            machCard.nType         = CARD_MACHINE;
            machCard.bExpanded     = false;
            machCard.bVisible      = true;
            machCard.bAlarmEnabled = true;
            machCard.nHeaderH      = 80;
            machCard.nRowHeight    = 70;
            machCard.nCollapsedH   = 60;
            machCard.crBg          = RGB(255, 255, 200);
            machCard.crHeader      = RGB(120, 120, 140);
            machCard.crBorder      = RGB(0, 0, 0);
            machCard.crFocusBorder = RGB(0, 0, 255);
            machCard.byDivisionID  = byCurDivID;
            machCard.wShardID      = 0;
            machCard.nMachineStartIndex = m;

            SetRect(&machCard.rcBounds, curX, 10, curX + 230, 10 + 60);
            machCard.rcDefault = machCard.rcBounds;

            char szExp[260] = { 0 }, szCol[260] = { 0 };
            sprintf_s(szExp, sizeof(szExp), "^3ServerMachine [^0%u^3] - [^0%u^3]", (unsigned)m, (unsigned)(m + 6));
            sprintf_s(szCol, sizeof(szCol), "ServerMachine [%u] - [%u]", (unsigned)m, (unsigned)(m + 6));
            machCard.strExpandedTitle  = szExp;
            machCard.strCollapsedTitle = szCol;

            for (size_t k = m; k < m + 7 && k < nMachCount; ++k)
            {
                const CERT_MACHINE* pMach = vecMachines[k];
                if (pMach)
                    machCard.vecMachineIDs.push_back(pMach->dwID);
            }
            m_cards.push_back(machCard);
            curX += 240;
        }

        LoadLayoutConfig();
        for (size_t i = 0; i < m_cards.size(); ++i)
            UpdateCardBottom(m_cards[i]);
    }

    void UpdateShardCardTitles()
    {
        if (!m_pArch)
            return;
        for (size_t i = 0; i < m_cards.size(); ++i)
        {
            if (m_cards[i].nType == CARD_SHARD)
            {
                const CERT_SHARD* pShard = m_pArch->FindShard(m_cards[i].wShardID);
                if (pShard)
                    FormatShardTitles(pShard, m_cards[i].strExpandedTitle, m_cards[i].strCollapsedTitle);
            }
        }
    }

    void GetCfgPath(char* pszOut, size_t cchOut) const
    {
        if (m_szAppDir[0])
            sprintf_s(pszOut, cchOut, "%s\\SMC_ServerControl.cfg", m_szAppDir);
        else
            strcpy_s(pszOut, cchOut, "SMC_ServerControl.cfg");
    }

    void LoadLayoutConfig()
    {
        char szPath[MAX_PATH] = { 0 };
        GetCfgPath(szPath, sizeof(szPath));
        FILE* fp = NULL;
        if (fopen_s(&fp, szPath, "rb") != 0 || !fp)
            return;

        DWORD dwVersion = 0;
        DWORD dwCount   = 0;
        if (fread(&dwVersion, 4, 1, fp) != 1 || fread(&dwCount, 4, 1, fp) != 1 ||
            dwVersion != 2 || dwCount != (DWORD)m_cards.size())
        {
            fclose(fp);
            Log(SMC_LOG_WARNING, "ServerControl.cfg is old");
            return;
        }

        for (size_t i = 0; i < m_cards.size(); ++i)
        {
            int  bExpanded = 0;
            RECT rcSaved   = { 0 };
            int  bVisible  = 1;
            int  bAlarm    = 1;
            if (fread(&bExpanded, 4, 1, fp) != 1 ||
                fread(&rcSaved, sizeof(RECT), 1, fp) != 1 ||
                fread(&bVisible, 4, 1, fp) != 1 ||
                fread(&bAlarm, 4, 1, fp) != 1)
            {
                fclose(fp);
                return;
            }
            m_cards[i].bExpanded     = (bExpanded != 0);
            m_cards[i].rcBounds      = rcSaved;
            m_cards[i].bVisible      = (bVisible != 0);
            m_cards[i].bAlarmEnabled = (bAlarm != 0);
        }

        int scrollXY[2] = { 0, 0 };
        if (fread(scrollXY, 8, 1, fp) == 1)
        {
            m_nScrollX = scrollXY[0];
            m_nScrollY = scrollXY[1];
        }
        fclose(fp);
    }

    void SaveLayoutConfig()
    {
        if (m_cards.empty())
            return;
        char szPath[MAX_PATH] = { 0 };
        GetCfgPath(szPath, sizeof(szPath));
        FILE* fp = NULL;
        if (fopen_s(&fp, szPath, "wb") != 0 || !fp)
            return;

        DWORD dwVersion = 2;
        DWORD dwCount   = (DWORD)m_cards.size();
        fwrite(&dwVersion, 4, 1, fp);
        fwrite(&dwCount, 4, 1, fp);

        for (size_t i = 0; i < m_cards.size(); ++i)
        {
            int bExpanded = m_cards[i].bExpanded ? 1 : 0;
            int bVisible  = m_cards[i].bVisible ? 1 : 0;
            int bAlarm    = m_cards[i].bAlarmEnabled ? 1 : 0;
            fwrite(&bExpanded, 4, 1, fp);
            fwrite(&m_cards[i].rcBounds, sizeof(RECT), 1, fp);
            fwrite(&bVisible, 4, 1, fp);
            fwrite(&bAlarm, 4, 1, fp);
        }

        int scrollXY[2] = { m_nScrollX, m_nScrollY };
        fwrite(scrollXY, 8, 1, fp);
        fclose(fp);
    }

    void UpdateScrollBars()
    {
        if (!m_hArchWnd)
            return;
        RECT rcClient;
        GetClientRect(m_hArchWnd, &rcClient);
        int viewW = rcClient.right - rcClient.left;
        int viewH = rcClient.bottom - rcClient.top;

        int maxX = 200;
        int maxY = 200;
        for (size_t i = 0; i < m_cards.size(); ++i)
        {
            if (!m_cards[i].bVisible)
                continue;
            if (m_cards[i].rcBounds.right + 40 > maxX) maxX = m_cards[i].rcBounds.right + 40;
            if (m_cards[i].rcBounds.bottom + 40 > maxY) maxY = m_cards[i].rcBounds.bottom + 40;
        }

        SCROLLINFO si = { sizeof(si), SIF_RANGE | SIF_PAGE | SIF_POS };
        si.nMin  = 0;
        si.nMax  = (maxX > 0) ? maxX - 1 : 0;
        si.nPage = (UINT)(viewW > 0 ? viewW : 1);
        if (m_nScrollX < 0) m_nScrollX = 0;
        if (m_nScrollX > (int)(si.nMax - (int)si.nPage + 1) && maxX > viewW)
            m_nScrollX = maxX - viewW;
        if (maxX <= viewW) m_nScrollX = 0;
        si.nPos = m_nScrollX;
        SetScrollInfo(m_hArchWnd, SB_HORZ, &si, TRUE);

        si.nMax  = (maxY > 0) ? maxY - 1 : 0;
        si.nPage = (UINT)(viewH > 0 ? viewH : 1);
        if (m_nScrollY < 0) m_nScrollY = 0;
        if (m_nScrollY > (int)(si.nMax - (int)si.nPage + 1) && maxY > viewH)
            m_nScrollY = maxY - viewH;
        if (maxY <= viewH) m_nScrollY = 0;
        si.nPos = m_nScrollY;
        SetScrollInfo(m_hArchWnd, SB_VERT, &si, TRUE);
    }

    void InvalidateCanvas()
    {
        if (m_hArchWnd)
            InvalidateRect(m_hArchWnd, NULL, FALSE);
    }

    bool IsBodyControlLocked(WORD wBodyID) const
    {
        std::map<WORD, DWORD>::const_iterator it = m_mapControlLocks.find(wBodyID);
        if (it == m_mapControlLocks.end())
            return false;
        return (int)(it->second - GetTickCount()) > 0;
    }

    void LockBodyControl(WORD wBodyID, DWORD dwDurationMs)
    {
        m_mapControlLocks[wBodyID] = GetTickCount() + dwDurationMs;
    }

    void DrawBodyRow(HDC hdc, int cardLeft, int rowTop, int cardWidth, WORD wBodyID)
    {
        if (!m_pArch)
            return;
        const SERVER_BODY* pBody = m_pArch->FindBody(wBodyID);
        if (!pBody)
            return;

        bool bLocked = IsBodyControlLocked(wBodyID);
        COLORREF crSysBg = GetSysColor(COLOR_BTNFACE);

        if (bLocked)
            DrawRoundBox(hdc, cardLeft + 3, rowTop - 2, cardLeft + 39, rowTop + 34, 8, 8, crSysBg, crSysBg, 3);

        int nIconIdx = pBody->nState;
        if (nIconIdx < 0 || nIconIdx > 7)
            nIconIdx = 0;
        if (m_hStateIcons[nIconIdx])
            DrawIconEx(hdc, cardLeft + 5, rowTop, m_hStateIcons[nIconIdx], 32, 32, 0, NULL, DI_NORMAL);

        const char* pszMod = GetModuleSafeName(m_pArch, pBody);
        int nNameColor = (pBody->nState == 5) ? 4 : 0;
        DrawColoredText(hdc, cardLeft + 40, rowTop, "%02u:^%d%s", (unsigned)wBodyID, nNameColor, pszMod);

        if (pBody->nState == 5 || pBody->nState == 4)
        {
            WORD  wPingFail = 0;
            std::map<WORD, WORD>::const_iterator itFail = m_mapPingFails.find(wBodyID);
            if (itFail != m_mapPingFails.end())
                wPingFail = itFail->second;

            DWORD dwPingMs = m_pArch->GetBodyPing(wBodyID);
            if (dwPingMs == 0xFFFFFFFF)
                dwPingMs = 0;

            DrawColoredText(hdc, cardLeft + 40, rowTop + 12, "Faculty [%u] : %lu ms",
                (unsigned)wPingFail, (unsigned long)dwPingMs);

            if (wPingFail > 5 && m_hStateIcons[6])
                DrawIconEx(hdc, cardLeft + 5, rowTop, m_hStateIcons[6], 32, 32, 0, NULL, DI_NORMAL);

            DWORD nTotal = 0, nConnected = 0, nDead = 0;
            m_pArch->CountCordsForBody(&wBodyID, &nTotal, &nConnected, &nDead);
            SetBkMode(hdc, TRANSPARENT);
            DrawColoredText(hdc, cardLeft + 40, rowTop + 24, "Cord(^4%02lu^0) : ^4%02lu^0 - ^2%02lu^0",
                (unsigned long)nTotal, (unsigned long)nConnected, (unsigned long)nDead);
        }

        if (bLocked)
        {
            DrawLineColor(hdc, cardLeft + 15, rowTop + 11, cardLeft + 25, rowTop + 21, crSysBg, 3);
            DrawLineColor(hdc, cardLeft + 25, rowTop + 11, cardLeft + 15, rowTop + 21, crSysBg, 3);
        }

        SetBkMode(hdc, TRANSPARENT);
        DrawLineColor(hdc, cardLeft + 5, rowTop - 4, cardLeft + cardWidth - 5, rowTop - 4, RGB(128, 128, 128), 2);
    }

    void DrawCard(HDC hdc, const sArchCard& card, bool bFocused)
    {
        int x = card.rcBounds.left - m_nScrollX;
        int y = card.rcBounds.top  - m_nScrollY;
        int w = card.rcBounds.right - card.rcBounds.left;
        int h = card.rcBounds.bottom - card.rcBounds.top;

        // Drop shadow header offset (+6, +6) matching 0x10005020
        SetBkMode(hdc, TRANSPARENT);
        DrawRoundBox(hdc, x + 6, y + 6, x + w + 6, y + h + 6, 8, 8, card.crHeader, card.crHeader, 1);

        if (bFocused)
            DrawRoundBox(hdc, x, y, x + w, y + h, 0, 0, card.crBg, card.crFocusBorder, 3);
        else
            DrawRoundBox(hdc, x, y, x + w, y + h, 0, 0, card.crBg, card.crBorder, 1);

        // Expand/Collapse toggle box (16x16 at right-16, top+6)
        COLORREF crBtnFill = card.bExpanded ? RGB(255, 255, 255) : RGB(128, 128, 128);
        DrawRoundBox(hdc, x + w - 16, y + 6, x + w, y + 22, 0, 0, crBtnFill, RGB(0, 0, 0), 1);

        if (!m_pArch)
            return;

        if (card.nType == CARD_COMMON)
        {
            const std::string& title = card.bExpanded ? card.strExpandedTitle : card.strCollapsedTitle;
            DrawColoredText(hdc, x + 24, y + 8, "%s", title.c_str());

            bool bOnline = m_pArch->IsDivisionOnline(card.byDivisionID);
            HICON hHdrIcon = bOnline ? m_hIconGreen : m_hIconRed;
            if (hHdrIcon)
                DrawIconEx(hdc, x + 5, y + 5, hHdrIcon, 16, 16, 0, NULL, DI_NORMAL);

            if (m_bDetailStats)
            {
                DWORD dwUsers = 0, dwDaily = 0, dwTotal = 0;
                m_pArch->GetDivisionStats(&dwUsers, &dwDaily, &dwTotal);
                DrawColoredText(hdc, x + 5, y + 24, "Content User : ^4%04lu", (unsigned long)dwUsers);
                DrawColoredText(hdc, x + 5, y + 36, "Daily Visited User : ^4%04lu", (unsigned long)dwDaily);
                DrawColoredText(hdc, x + 5, y + 48, "Total Visited User : ^4%04lu", (unsigned long)dwTotal);
            }

            if (card.bExpanded)
            {
                int rowY = y + card.nHeaderH;
                for (size_t i = 0; i < card.vecBodyIDs.size(); ++i)
                {
                    DrawBodyRow(hdc, x, rowY, w, card.vecBodyIDs[i]);
                    rowY += card.nRowHeight;
                }
            }
        }
        else if (card.nType == CARD_SHARD)
        {
            const std::string& title = card.bExpanded ? card.strExpandedTitle : card.strCollapsedTitle;
            DrawColoredText(hdc, x + 24, y + 8, "%s", title.c_str());

            bool bOnline = m_pArch->IsShardOnline(card.wShardID);
            HICON hHdrIcon = bOnline ? m_hIconGreen : m_hIconRed;
            if (hHdrIcon)
                DrawIconEx(hdc, x + 5, y + 5, hHdrIcon, 16, 16, 0, NULL, DI_NORMAL);

            BYTE bySvc = m_pArch->GetShardServiceType(card.wShardID);
            const char* pszSvc = "^4Operating";
            if (bySvc == 1)      pszSvc = "^2Examine";
            else if (bySvc == 2) pszSvc = "^5Hidden";
            DrawColoredText(hdc, x + 5, y + 24, "Service Type : %s", pszSvc);

            if (m_bDetailStats)
            {
                const CERT_SHARD* pShard = m_pArch->FindShard(card.wShardID);
                DWORD dwCur = m_pArch->GetShardUserCount(card.wShardID);
                DWORD dwMax = pShard ? pShard->w548 : 0;
                DrawColoredText(hdc, x + 5, y + 36, "Shard User : ^4%04lu ^0/ %04lu",
                    (unsigned long)dwCur, (unsigned long)dwMax);
                DrawColoredText(hdc, x + 5, y + 48, "Active Character : ^4%04lu", 0UL);
                DrawColoredText(hdc, x + 5, y + 60, "Agent Passive Client : ^4%04lu", 0UL);
            }

            if (card.bExpanded)
            {
                int rowY = y + card.nHeaderH;
                for (size_t i = 0; i < card.vecBodyIDs.size(); ++i)
                {
                    DrawBodyRow(hdc, x, rowY, w, card.vecBodyIDs[i]);
                    rowY += card.nRowHeight;
                }
            }
        }
        else if (card.nType == CARD_MACHINE)
        {
            const std::string& title = card.bExpanded ? card.strExpandedTitle : card.strCollapsedTitle;
            DrawColoredText(hdc, x + 24, y + 8, "%s", title.c_str());
            DrawColoredText(hdc, x + 5, y + 24, "count: %u", (unsigned)card.vecMachineIDs.size());
            if (m_hIconGreen)
                DrawIconEx(hdc, x + 5, y + 5, m_hIconGreen, 16, 16, 0, NULL, DI_NORMAL);

            if (card.bExpanded)
            {
                int rowY = y + card.nHeaderH;
                for (size_t i = 0; i < card.vecMachineIDs.size(); ++i)
                {
                    const CERT_MACHINE* pMach = m_pArch->FindMachine(card.vecMachineIDs[i]);
                    if (!pMach)
                    {
                        rowY += card.nRowHeight;
                        continue;
                    }
                    const SERVER_BODY* pMM = m_pArch->FindBody(pMach->wMachineManagerID);
                    sMachinePerfStats perf = { 0 };
                    if (pMM)
                        m_pArch->GetMachinePerf(pMM->wID, perf);

                    if (!pMM)
                    {
                        if (m_hStateIcons[0])
                            DrawIconEx(hdc, x + 5, rowY, m_hStateIcons[0], 32, 32, 0, NULL, DI_NORMAL);
                        DrawColoredText(hdc, x + 40, rowY, "^2Illegal machine");
                        SetBkMode(hdc, OPAQUE);
                        SetBkColor(hdc, RGB(255, 0, 0));
                        SetTextColor(hdc, RGB(255, 255, 255));
                        DrawColoredText(hdc, x + 40, rowY + 12, " -> %s", GetMachineSafeName(pMach));
                        SetBkMode(hdc, TRANSPARENT);
                        SetTextColor(hdc, RGB(0, 0, 0));
                    }
                    else
                    {
                        int nIconIdx = pMM->nState;
                        if (nIconIdx < 0 || nIconIdx > 7) nIconIdx = 0;
                        if (m_hStateIcons[nIconIdx])
                            DrawIconEx(hdc, x + 5, rowY, m_hStateIcons[nIconIdx], 32, 32, 0, NULL, DI_NORMAL);
                        DrawColoredText(hdc, x + 40, rowY, "%02lu:^4%s",
                            (unsigned long)pMach->dwID, GetMachineSafeName(pMach));

                        if (pMM->nState == 0)
                        {
                            SetBkMode(hdc, OPAQUE);
                            SetBkColor(hdc, RGB(128, 128, 0));
                            SetTextColor(hdc, RGB(255, 255, 255));
                            DrawColoredText(hdc, x + 40, rowY + 12, "MachineMgr offline");
                            SetBkMode(hdc, TRANSPARENT);
                            SetTextColor(hdc, RGB(0, 0, 0));
                        }
                        else
                        {
                            DrawColoredText(hdc, x + 40, rowY + 12, "cpu(^2%%^0) : ^4%ld^0 - %ld - %ld - %ld",
                                perf.lCpuValue, perf.lCpuMin, perf.lCpuMax, perf.lCpuMean);
                            DrawColoredText(hdc, x + 40, rowY + 24, "mem(^2mb^0) : ^4%03ld^0 - %03ld - %03ld - %03ld",
                                perf.lMemValue >> 20, perf.lMemMin >> 20, perf.lMemMax >> 20, perf.lMemMean >> 20);
                        }
                    }

                    DrawLineColor(hdc, x + 5, rowY - 4, x + w - 5, rowY - 4, RGB(128, 128, 170), 2);
                    rowY += card.nRowHeight;
                }
            }
        }
    }

    void PaintCanvas(HWND hWnd)
    {
        PAINTSTRUCT ps;
        HDC hdcWin = BeginPaint(hWnd, &ps);
        RECT rc;
        GetClientRect(hWnd, &rc);
        int cx = rc.right - rc.left;
        int cy = rc.bottom - rc.top;

        EnsureBackBuffer(hdcWin, cx, cy);

        HBRUSH hBg = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
        FillRect(m_hMemDC, &rc, hBg);
        DeleteObject(hBg);

        HGDIOBJ hOldFont = SelectObject(m_hMemDC, m_hFontNormal);

        // Draw cards in list order; draw focused card on top or in order matching list.
        for (size_t i = 0; i < m_cards.size(); ++i)
        {
            if (!m_cards[i].bVisible)
                continue;
            DrawCard(m_hMemDC, m_cards[i], ((int)i == m_nFocusCardIndex));
        }

        if (m_bGlobalAlarmDeactivated && m_bBlinkOn)
        {
            SelectObject(m_hMemDC, m_hFontAlert);
            SetBkMode(m_hMemDC, TRANSPARENT);
            SetTextColor(m_hMemDC, RGB(255, 0, 0));
            TextOutA(m_hMemDC, 0, 0, "alarm deactivated !!", 20);
        }

        SelectObject(m_hMemDC, hOldFont);
        BitBlt(hdcWin, 0, 0, cx, cy, m_hMemDC, 0, 0, SRCCOPY);
        EndPaint(hWnd, &ps);
    }

    int HitTestCard(int clientX, int clientY, bool& outHitToggle) const
    {
        outHitToggle = false;
        int vx = clientX + m_nScrollX;
        int vy = clientY + m_nScrollY;
        for (int i = (int)m_cards.size() - 1; i >= 0; --i)
        {
            const sArchCard& card = m_cards[i];
            if (!card.bVisible)
                continue;
            POINT pt = { vx, vy };
            if (PtInRect(&card.rcBounds, pt))
            {
                RECT rcToggle = { card.rcBounds.right - 16, card.rcBounds.top + 6,
                                  card.rcBounds.right, card.rcBounds.top + 22 };
                if (PtInRect(&rcToggle, pt))
                    outHitToggle = true;
                return i;
            }
        }
        return -1;
    }

    void AppendBodySubMenuItems(HMENU hSub, const sArchCard& card, bool bLaunchMenu)
    {
        AppendMenuA(hSub, MF_STRING, bLaunchMenu ? CMD_LAUNCH_ALL : CMD_SHUTDOWN_ALL, "All");
        if (bLaunchMenu && card.nType == CARD_SHARD && m_bApplyAutoStartService)
            AppendMenuA(hSub, MF_STRING, CMD_LAUNCH_NON_AUTO, "+All - AutoStart Process");
        AppendMenuA(hSub, MF_SEPARATOR, 0, NULL);

        for (size_t i = 0; i < card.vecBodyIDs.size(); ++i)
        {
            WORD wBodyID = card.vecBodyIDs[i];
            const SERVER_BODY* pBody = m_pArch ? m_pArch->FindBody(wBodyID) : NULL;
            if (!pBody)
                continue;
            const char* pszMod = GetModuleSafeName(m_pArch, pBody);
            if (_stricmp(pszMod, "GlobalManager") == 0)
                continue;

            char szItem[128] = { 0 };
            sprintf_s(szItem, sizeof(szItem), "[%02u]%s", (unsigned)wBodyID, pszMod);
            UINT nCmd = (bLaunchMenu ? CMD_LAUNCH_BODY_BASE : CMD_SHUTDOWN_BODY_BASE) + wBodyID;
            AppendMenuA(hSub, MF_STRING, nCmd, szItem);
        }
    }

    void ShowCardContextMenu(int cardIdx, POINT ptScreen)
    {
        if (cardIdx < 0 || cardIdx >= (int)m_cards.size())
            return;
        const sArchCard& card = m_cards[cardIdx];

        HMENU hMenu = CreatePopupMenu();
        AppendMenuA(hMenu, MF_STRING, CMD_HIDE_FIGURE, "Hide Figure");

        if (card.nType == CARD_MACHINE)
        {
            // ServerMachine: Hide Figure ONLY (0x10006790)
        }
        else if (card.nType == CARD_COMMON)
        {
            AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);

            char szLabel[64] = { 0 };
            HMENU hLaunch = CreatePopupMenu();
            AppendBodySubMenuItems(hLaunch, card, true);
            sprintf_s(szLabel, sizeof(szLabel), "Launch Processes [%u]", (unsigned)card.vecBodyIDs.size());
            AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hLaunch, szLabel);

            HMENU hShut = CreatePopupMenu();
            AppendBodySubMenuItems(hShut, card, false);
            sprintf_s(szLabel, sizeof(szLabel), "Shutdown Processes [%u]", (unsigned)card.vecBodyIDs.size());
            AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hShut, szLabel);

            AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
            AppendMenuA(hMenu, MF_STRING, CMD_START_SERVICE, "Start Service");
            AppendMenuA(hMenu, MF_STRING, CMD_STOP_SERVICE,  "Stop Service");

            AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
            if (m_pArch && m_pArch->HasSecuritySetting("SMC_Franchise_IP_Control"))
                AppendMenuA(hMenu, MF_STRING, CMD_REFRESH_FRANCHISE, "Refresh Franchise IP Data (PC bang)");
            AppendMenuA(hMenu, MF_STRING, CMD_REFRESH_ARTICLE, "Refresh Article");
        }
        else if (card.nType == CARD_SHARD)
        {
            AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);

            char szLabel[64] = { 0 };
            HMENU hLaunch = CreatePopupMenu();
            AppendBodySubMenuItems(hLaunch, card, true);
            sprintf_s(szLabel, sizeof(szLabel), "Launch Processes [%u]", (unsigned)card.vecBodyIDs.size());
            AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hLaunch, szLabel);

            HMENU hShut = CreatePopupMenu();
            AppendBodySubMenuItems(hShut, card, false);
            sprintf_s(szLabel, sizeof(szLabel), "Shutdown Processes [%u]", (unsigned)card.vecBodyIDs.size());
            AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hShut, szLabel);

            AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
            AppendMenuA(hMenu, MF_STRING, CMD_START_SERVICE, "Start Service");
            AppendMenuA(hMenu, MF_STRING, CMD_STOP_SERVICE,  "Stop Service");

            AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
            AppendMenuA(hMenu, MF_STRING, CMD_TOGGLE_CARD_ALARM,
                card.bAlarmEnabled ? "Disable Alarm" : "Enable Alarm");

            AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
            AppendMenuA(hMenu, MF_STRING, CMD_CHANGE_NAME,    "Change Name");
            AppendMenuA(hMenu, MF_STRING, CMD_CHANGE_MAXUSER, "Change MaxUser");

            HMENU hSvc = CreatePopupMenu();
            AppendMenuA(hSvc, MF_STRING, CMD_SVC_OPERATING, "Operating");
            AppendMenuA(hSvc, MF_STRING, CMD_SVC_EXAMINE,   "Examine");
            AppendMenuA(hSvc, MF_STRING, CMD_SVC_HIDDEN,    "Hidden");
            AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hSvc, "Change Service Type");

            AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
            AppendMenuA(hMenu, MF_STRING, CMD_SHOW_SUSPECTED, "Show Suspected User");
        }

        UINT nCmd = (UINT)TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, ptScreen.x, ptScreen.y, 0, m_hArchWnd, NULL);
        DestroyMenu(hMenu);
        if (nCmd != 0)
            HandleCardCommand(cardIdx, nCmd);
    }

    void ShowCanvasContextMenu(POINT ptScreen)
    {
        HMENU hMenu = CreatePopupMenu();
        AppendMenuA(hMenu, MF_STRING, CMD_CANVAS_RESET_SCROLL, "ResetScroll");
        AppendMenuA(hMenu, MF_STRING, CMD_CANVAS_REARRANGE,    "RearrangeFigure");
        AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
        AppendMenuA(hMenu, MF_STRING, CMD_CANVAS_TOGGLE_ALARM,
            m_bGlobalAlarmDeactivated ? "Reactivate Alarm" : "Deactivate Alarm");
        AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
        AppendMenuA(hMenu, MF_STRING, CMD_CANVAS_START_ALL,    "Start All Service");
        AppendMenuA(hMenu, MF_STRING, CMD_CANVAS_ALL_OPER,     "Change Shard Service -> Operating");
        AppendMenuA(hMenu, MF_STRING, CMD_CANVAS_ALL_EXAM,     "Change Shard Service -> Examine");
        AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
        AppendMenuA(hMenu, MF_STRING, CMD_CANVAS_LAUNCH_ALL,   "Launch All Server");
        AppendMenuA(hMenu, MF_STRING, CMD_CANVAS_SHUTDOWN_ALL, "Shutdown All Server");
        AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
        AppendMenuA(hMenu, MF_STRING, CMD_CANVAS_REG_SUSP,     "Register Suspected User");
        AppendMenuA(hMenu, MF_STRING, CMD_CANVAS_UNREG_SUSP,   "Unregister Suspected User");

        bool bHasHidden = false;
        for (size_t i = 0; i < m_cards.size(); ++i)
        {
            if (!m_cards[i].bVisible)
            {
                if (!bHasHidden)
                {
                    AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
                    bHasHidden = true;
                }
                char szShow[300] = { 0 };
                sprintf_s(szShow, sizeof(szShow), "Show : %s", m_cards[i].strCollapsedTitle.c_str());
                AppendMenuA(hMenu, MF_STRING, CMD_SHOW_CARD_BASE + (UINT)i, szShow);
            }
        }

        UINT nCmd = (UINT)TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, ptScreen.x, ptScreen.y, 0, m_hArchWnd, NULL);
        DestroyMenu(hMenu);
        if (nCmd != 0)
            HandleCanvasCommand(nCmd);
    }

    bool CheckPermAndLog(const char* pszSetting)
    {
        if (m_pArch && m_pArch->HasSecuritySetting(pszSetting))
            return true;
        Log(SMC_LOG_WARNING, "permission denied");
        return false;
    }

    bool SendLaunchBody(WORD wBodyID)
    {
        if (!m_pArch || !m_pConn)
            return false;
        const SERVER_BODY* pBody = m_pArch->FindBody(wBodyID);
        if (!pBody)
            return false;
        const char* pszMod = GetModuleSafeName(m_pArch, pBody);

        if (!IsBodyOffline(pBody->nState))
        {
            Log(SMC_LOG_WARNING, "server is not offline : ^3%u:^4%s", (unsigned)wBodyID, pszMod);
            if (m_bApplyAutoStartService)
            {
                Log(SMC_LOG_WARNING, "server will start soon : ^3%u:^4%s", (unsigned)wBodyID, pszMod);
                return false;
            }
            return false;
        }

        const SERVER_BODY* pParent = m_pArch->FindBody(pBody->wParentID);
        if (!pParent || IsBodyOffline(pParent->nState))
        {
            Log(SMC_LOG_FATAL, "launch server failed : ^3%u:^4%s ^2certifier is not online",
                (unsigned)wBodyID, pszMod);
            return false;
        }

        const CERT_MACHINE* pMach = m_pArch->FindMachine(pBody->dwMachineID);
        const SERVER_BODY*  pMM   = pMach ? m_pArch->FindBody(pMach->wMachineManagerID) : NULL;
        if (!pMM)
        {
            Log(SMC_LOG_FATAL, "launch server failed : ^3%u:^4%s ^0- ^2server installed in illegal machine",
                (unsigned)wBodyID, pszMod);
            return false;
        }
        if (pMM->nState != 5)
        {
            Log(SMC_LOG_FATAL, "launch server failed : ^3%u:^4%s ^0- ^2machine manager is offline",
                (unsigned)wBodyID, pszMod);
            return false;
        }
        if (IsBodyControlLocked(wBodyID))
        {
            Log(SMC_LOG_FATAL, "launch server failed : ^3%u:^4%s ^0- ^2control locked",
                (unsigned)wBodyID, pszMod);
            return false;
        }

        LockBodyControl(wBodyID, 10000);
        m_pConn->SendPacket(0x7006, &wBodyID, 2, false);
        return true;
    }

    void SendShutdownBody(WORD wBodyID, bool bForceKill)
    {
        if (!m_pArch || !m_pConn)
            return;
        const SERVER_BODY* pBody = m_pArch->FindBody(wBodyID);
        if (!pBody)
            return;
        const char* pszMod = GetModuleSafeName(m_pArch, pBody);

        if (IsBodyOffline(pBody->nState))
        {
            Log(SMC_LOG_WARNING, "server is already offline : ^3%u:^4%s", (unsigned)wBodyID, pszMod);
            return;
        }
        if (!IsBodyControllableModule(m_pArch, pBody))
        {
            Log(SMC_LOG_WARNING, "illegal server module : ^3%u:^4%s", (unsigned)wBodyID, pszMod);
            return;
        }

        const SERVER_BODY* pParent = m_pArch->FindBody(pBody->wParentID);
        if (!pParent || IsBodyOffline(pParent->nState))
        {
            Log(SMC_LOG_FATAL, "launch server failed : ^3%u:^4%s ^2certifier is not online",
                (unsigned)wBodyID, pszMod);
            return;
        }

        const CERT_MACHINE* pMach = m_pArch->FindMachine(pBody->dwMachineID);
        const SERVER_BODY*  pMM   = pMach ? m_pArch->FindBody(pMach->wMachineManagerID) : NULL;
        if (!pMM)
        {
            Log(SMC_LOG_FATAL, "launch server failed : ^3%u:^4%s ^0- ^2server installed in illegal machine",
                (unsigned)wBodyID, pszMod);
            return;
        }
        if (pMM->nState != 5)
        {
            Log(SMC_LOG_FATAL, "launch server failed : ^3%u:^4%s ^0- ^2machine manager is offline",
                (unsigned)wBodyID, pszMod);
            return;
        }
        if (IsBodyControlLocked(wBodyID))
        {
            Log(SMC_LOG_FATAL, "launch server failed : ^3%u:^4%s ^0- ^2control locked",
                (unsigned)wBodyID, pszMod);
            return;
        }

        LockBodyControl(wBodyID, bForceKill ? 60000 : 10000);
        m_pConn->SendPacket(bForceKill ? 0x7308 : 0x7007, &wBodyID, 2, false);
    }

    void QueueShutdownStep(WORD wBodyID, DWORD dwDelayMs, bool bForceKill)
    {
        sShutdownStep step;
        step.wBodyID        = wBodyID;
        step.dwExecuteAtTick= GetTickCount() + dwDelayMs;
        step.bForceKill     = bForceKill;
        step.bWarnedTimeout = false;
        m_shutdownQueue.push_back(step);
    }

    void ProcessShutdownQueue()
    {
        if (m_shutdownQueue.empty() || !m_pArch)
            return;

        DWORD now = GetTickCount();
        for (size_t i = 0; i < m_shutdownQueue.size(); )
        {
            sShutdownStep& step = m_shutdownQueue[i];
            if ((int)(step.dwExecuteAtTick - now) <= 0)
            {
                const SERVER_BODY* pBody = m_pArch->FindBody(step.wBodyID);
                if (pBody && !IsBodyOffline(pBody->nState))
                    SendShutdownBody(step.wBodyID, step.bForceKill);
                m_shutdownQueue.erase(m_shutdownQueue.begin() + i);
            }
            else
            {
                ++i;
            }
        }
    }

    void OperateServiceOnCard(const sArchCard& card, bool bStart, bool bSilent)
    {
        if (!m_pArch || !m_pConn)
            return;
        if (!CheckPermAndLog("Service_Start_Stop"))
            return;

        if (!bSilent)
        {
            const char* pszQ = bStart ? "Start Service\n\nare you sure?" : "Stop Service\n\nare you sure?";
            if (MessageBoxA(m_hArchWnd, pszQ, "warnning", MB_YESNO | MB_ICONQUESTION) != IDYES)
                return;
        }

        for (size_t i = 0; i < card.vecBodyIDs.size(); ++i)
        {
            WORD wBodyID = card.vecBodyIDs[i];
            const SERVER_BODY* pBody = m_pArch->FindBody(wBodyID);
            if (!pBody)
                continue;
            const char* pszMod = GetModuleSafeName(m_pArch, pBody);

            bool bTarget = false;
            if (card.nType == CARD_COMMON)
                bTarget = (pBody->nState == 4 && _stricmp(pszMod, "GatewayServer") == 0);
            else if (card.nType == CARD_SHARD)
                bTarget = (pBody->nState == 4);

            if (!bTarget && !bStart)
            {
                if (card.nType == CARD_COMMON)
                    bTarget = (pBody->nState == 5 && _stricmp(pszMod, "GatewayServer") == 0);
                else if (card.nType == CARD_SHARD)
                    bTarget = !IsBodyOffline(pBody->nState);
            }

            if (!bTarget)
                continue;

            if (IsBodyControlLocked(wBodyID))
            {
                Log(SMC_LOG_FATAL, "%s : ^3%u:^4%s ^0- ^2control locked",
                    bStart ? "start service failed" : "stop service failed",
                    (unsigned)wBodyID, pszMod);
                continue;
            }

            LockBodyControl(wBodyID, 1000);
            BYTE pkt[3] = { (BYTE)(bStart ? 1 : 2), 0, 0 };
            memcpy(pkt + 1, &wBodyID, 2);
            m_pConn->SendPacket(0x7008, pkt, 3, false);
        }
    }

    void LaunchCardProcesses(sArchCard& card, bool bNonAutoStartOnly)
    {
        if (!m_pArch)
            return;
        if (!CheckPermAndLog("ServerProcess_Launch_Shutdown"))
            return;
        if (MessageBoxA(m_hArchWnd, "Launch Server Process\n\nare you sure?", "warnning", MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;

        if (bNonAutoStartOnly)
        {
            // Launches SR_GameServer bodies in Shard that remain offline.
            for (size_t i = 0; i < card.vecBodyIDs.size(); ++i)
            {
                const SERVER_BODY* pBody = m_pArch->FindBody(card.vecBodyIDs[i]);
                if (pBody && IsBodyOffline(pBody->nState) &&
                    _stricmp(GetModuleSafeName(m_pArch, pBody), "SR_GameServer") == 0)
                {
                    SendLaunchBody(pBody->wID);
                }
            }
            return;
        }

        for (size_t i = 0; i < card.vecBodyIDs.size(); ++i)
        {
            const SERVER_BODY* pBody = m_pArch->FindBody(card.vecBodyIDs[i]);
            if (!pBody)
                continue;
            if (_stricmp(GetModuleSafeName(m_pArch, pBody), "GlobalManager") != 0)
                SendLaunchBody(pBody->wID);
        }
    }

    void ShutdownCardProcesses(sArchCard& card)
    {
        if (!m_pArch)
            return;
        if (!CheckPermAndLog("ServerProcess_Launch_Shutdown"))
            return;
        if (MessageBoxA(m_hArchWnd, "Shutdown Server Process\n\nare you sure?", "warnning", MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;

        // First gracefully shutdown AgentServer; delay 4s then remaining servers; 60s force-kill SR_GameServer.
        bool bHasAgent = false;
        for (size_t i = 0; i < card.vecBodyIDs.size(); ++i)
        {
            const SERVER_BODY* pBody = m_pArch->FindBody(card.vecBodyIDs[i]);
            if (pBody && !IsBodyOffline(pBody->nState) &&
                _stricmp(GetModuleSafeName(m_pArch, pBody), "AgentServer") == 0)
            {
                SendShutdownBody(pBody->wID, false);
                bHasAgent = true;
            }
        }

        if (bHasAgent)
            Log(SMC_LOG_NOTIFY, "wait ^44^0 seconds for shard servers save user data safely.. ");

        DWORD dwDelay = bHasAgent ? 4000 : 0;
        for (size_t i = 0; i < card.vecBodyIDs.size(); ++i)
        {
            const SERVER_BODY* pBody = m_pArch->FindBody(card.vecBodyIDs[i]);
            if (!pBody || IsBodyOffline(pBody->nState))
                continue;
            const char* pszMod = GetModuleSafeName(m_pArch, pBody);
            if (_stricmp(pszMod, "AgentServer") == 0)
                continue;
            if (!IsBodyControllableModule(m_pArch, pBody))
                continue;

            if (dwDelay == 0)
                SendShutdownBody(pBody->wID, false);
            else
                QueueShutdownStep(pBody->wID, dwDelay, false);

            if (_stricmp(pszMod, "SR_GameServer") == 0)
                QueueShutdownStep(pBody->wID, dwDelay + 60000, true);
        }
    }

    void SendSuspectedUserCmd(WORD wShardID, DWORD dwOp)
    {
        if (!m_pArch || !m_pConn)
            return;

        std::vector<BYTE> buf;
        WriteDwordBuf(buf, dwOp);

        if (dwOp == 2)
        {
            if (wShardID == 0)
            {
                MessageBoxA(m_hArchWnd, "Unselected Shard!!", "warnning", MB_OK);
                return;
            }
            const CERT_SHARD* pShard = m_pArch->FindShard(wShardID);
            if (!pShard)
            {
                Log(SMC_LOG_FATAL, "[ %u ]Shard is NULL", (unsigned)wShardID);
                return;
            }
            const SERVER_BODY* pMgr = m_pArch->FindBody(pShard->wManagerID);
            if (!pMgr)
            {
                Log(SMC_LOG_FATAL, "[ %u ]ServerBody is NULL", (unsigned)wShardID);
                return;
            }
            if (pMgr->nState != 4 && pMgr->nState != 5)
            {
                Log(SMC_LOG_FATAL, "[ %u ]%s is not Standby and Operating",
                    (unsigned)pShard->wID, GetShardSafeName(pShard));
                return;
            }

            // Protocol sends 0x4014 relayed? Matches ServerControl.dll 0x10008f40 (op=2 sent as 0x4014).
            m_pConn->SendPacket(0x4014, &buf[0], (WORD)buf.size(), false);
            return;
        }

        // op 0 (Register) / 1 (Unregister): reads SuspectedUserJID.txt ("%d\r\n")
        char szFile[MAX_PATH] = { 0 };
        if (m_szAppDir[0])
            sprintf_s(szFile, sizeof(szFile), "%s\\SuspectedUserJID.txt", m_szAppDir);
        else
            strcpy_s(szFile, sizeof(szFile), "SuspectedUserJID.txt");

        std::vector<DWORD> jids;
        FILE* fp = NULL;
        if (fopen_s(&fp, szFile, "r") == 0 && fp)
        {
            int nJid = 0;
            while (fscanf_s(fp, "%d", &nJid) == 1)
                jids.push_back((DWORD)nJid);
            fclose(fp);
        }
        else
        {
            Log(SMC_LOG_FATAL, "Cannot find %s file!", "SuspectedUserJID.txt");
        }

        WriteDwordBuf(buf, (DWORD)jids.size());
        for (size_t i = 0; i < jids.size(); ++i)
            WriteDwordBuf(buf, jids[i]);

        m_pConn->SendPacket(0x4014, &buf[0], (WORD)buf.size(), false);
    }

    void HandleCardCommand(int cardIdx, UINT nCmd)
    {
        if (cardIdx < 0 || cardIdx >= (int)m_cards.size())
            return;
        sArchCard& card = m_cards[cardIdx];

        if (nCmd >= CMD_SHUTDOWN_BODY_BASE)
        {
            if (CheckPermAndLog("ServerProcess_Launch_Shutdown") &&
                MessageBoxA(m_hArchWnd, "Shutdown Server Process\n\nare you sure?", "warnning", MB_YESNO | MB_ICONQUESTION) == IDYES)
            {
                WORD wBodyID = (WORD)(nCmd - CMD_SHUTDOWN_BODY_BASE);
                SendShutdownBody(wBodyID, false);
            }
            return;
        }
        if (nCmd >= CMD_LAUNCH_BODY_BASE)
        {
            if (CheckPermAndLog("ServerProcess_Launch_Shutdown") &&
                MessageBoxA(m_hArchWnd, "Launch Server Process\n\nare you sure?", "warnning", MB_YESNO | MB_ICONQUESTION) == IDYES)
            {
                WORD wBodyID = (WORD)(nCmd - CMD_LAUNCH_BODY_BASE);
                SendLaunchBody(wBodyID);
            }
            return;
        }

        switch (nCmd)
        {
        case CMD_HIDE_FIGURE:
            card.bVisible = false;
            UpdateScrollBars();
            InvalidateCanvas();
            break;

        case CMD_LAUNCH_ALL:
            LaunchCardProcesses(card, false);
            break;

        case CMD_LAUNCH_NON_AUTO:
            LaunchCardProcesses(card, true);
            break;

        case CMD_SHUTDOWN_ALL:
            ShutdownCardProcesses(card);
            break;

        case CMD_START_SERVICE:
            OperateServiceOnCard(card, true, false);
            break;

        case CMD_STOP_SERVICE:
            OperateServiceOnCard(card, false, false);
            break;

        case CMD_TOGGLE_CARD_ALARM:
            card.bAlarmEnabled = !card.bAlarmEnabled;
            InvalidateCanvas();
            break;

        case CMD_CHANGE_NAME:
        case CMD_CHANGE_MAXUSER:
        {
            const CERT_SHARD* pShard = m_pArch ? m_pArch->FindShard(card.wShardID) : NULL;
            if (!pShard)
                break;
            sShardDlgParam dlgParam = { 0 };
            dlgParam.nMode       = (nCmd == CMD_CHANGE_NAME) ? 0 : 1;
            dlgParam.wShardID    = pShard->wID;
            dlgParam.wOldMaxUser = pShard->w548;
            dlgParam.wNewMaxUser = pShard->w548;
            strcpy_s(dlgParam.szOldName, sizeof(dlgParam.szOldName), GetShardSafeName(pShard));
            strcpy_s(dlgParam.szNewName, sizeof(dlgParam.szNewName), dlgParam.szOldName);

            if (DialogBoxParamA(m_hPluginModule, MAKEINTRESOURCEA(IDD_CHANGE_SHARD_DATA),
                    m_hArchWnd, ChangeShardDlgProc, (LPARAM)&dlgParam) == IDOK)
            {
                if (dlgParam.nMode == 0 && strlen(dlgParam.szNewName) > 16)
                {
                    MessageBoxA(m_hArchWnd, "max shard name is 16 byte", "error", MB_ICONERROR);
                    break;
                }
                std::vector<BYTE> pkt;
                WriteWordBuf(pkt, dlgParam.wShardID);
                WriteByteBuf(pkt, (BYTE)dlgParam.nMode);
                if (dlgParam.nMode == 0)
                    WriteStrBuf(pkt, dlgParam.szNewName);
                else
                    WriteWordBuf(pkt, dlgParam.wNewMaxUser);
                if (m_pConn)
                    m_pConn->SendPacket(0x7010, &pkt[0], (WORD)pkt.size(), false);
            }
            break;
        }

        case CMD_SVC_OPERATING:
        case CMD_SVC_EXAMINE:
        case CMD_SVC_HIDDEN:
        {
            if (MessageBoxA(m_hArchWnd, "are you sure?", "warnning", MB_YESNO | MB_ICONQUESTION) == IDYES)
            {
                BYTE bySvc = (BYTE)(nCmd - CMD_SVC_OPERATING);
                BYTE pkt[3] = { 0 };
                memcpy(pkt, &card.wShardID, 2);
                pkt[2] = bySvc;
                if (m_pConn)
                    m_pConn->SendPacket(0x7011, pkt, 3, false);
            }
            break;
        }

        case CMD_SHOW_SUSPECTED:
            SendSuspectedUserCmd(card.wShardID, 2);
            break;

        case CMD_REFRESH_FRANCHISE:
            if (m_pConn)
                m_pConn->SendPacket(0x7205, NULL, 0, false);
            break;

        case CMD_REFRESH_ARTICLE:
            if (m_pConn)
                m_pConn->SendPacket(0x7202, NULL, 0, false);
            break;
        }
    }

    void HandleCanvasCommand(UINT nCmd)
    {
        if (nCmd >= CMD_SHOW_CARD_BASE)
        {
            size_t idx = (size_t)(nCmd - CMD_SHOW_CARD_BASE);
            if (idx < m_cards.size())
            {
                m_cards[idx].bVisible = true;
                UpdateScrollBars();
                InvalidateCanvas();
            }
            return;
        }

        switch (nCmd)
        {
        case CMD_CANVAS_RESET_SCROLL:
            m_nScrollX = 0;
            m_nScrollY = 0;
            UpdateScrollBars();
            InvalidateCanvas();
            break;

        case CMD_CANVAS_REARRANGE:
            for (size_t i = 0; i < m_cards.size(); ++i)
            {
                m_cards[i].rcBounds = m_cards[i].rcDefault;
                UpdateCardBottom(m_cards[i]);
            }
            m_nScrollX = 0;
            m_nScrollY = 0;
            UpdateScrollBars();
            InvalidateCanvas();
            break;

        case CMD_CANVAS_TOGGLE_ALARM:
            m_bGlobalAlarmDeactivated = !m_bGlobalAlarmDeactivated;
            if (m_bGlobalAlarmDeactivated)
            {
                StopAlarmSound();
                if (m_hAlarmDlg && IsWindow(m_hAlarmDlg))
                    ShowWindow(m_hAlarmDlg, SW_HIDE);
            }
            InvalidateCanvas();
            break;

        case CMD_CANVAS_START_ALL:
            if (!CheckPermAndLog("Service_Start_Stop"))
                break;
            if (MessageBoxA(m_hArchWnd, "Start All Service\n\nare you sure?", "warnning", MB_YESNO | MB_ICONQUESTION) == IDYES)
            {
                for (size_t i = 0; i < m_cards.size(); ++i)
                    OperateServiceOnCard(m_cards[i], true, true);
            }
            break;

        case CMD_CANVAS_ALL_OPER:
        case CMD_CANVAS_ALL_EXAM:
        {
            BYTE byTargetType = (nCmd == CMD_CANVAS_ALL_OPER) ? 0 : 1;
            if (!m_pArch || !m_pConn)
                break;
            const CertShardList* pShardList = m_pArch->GetShardList();
            if (pShardList)
            {
                for (CertShardList::const_iterator it = pShardList->begin(); it != pShardList->end(); ++it)
                {
                    const CERT_SHARD* pShard = *it;
                    if (!pShard)
                        continue;
                    if (m_pArch->GetShardServiceType(pShard->wID) != 2) // Skip Hidden
                    {
                        BYTE pkt[3] = { 0 };
                        memcpy(pkt, &pShard->wID, 2);
                        pkt[2] = byTargetType;
                        m_pConn->SendPacket(0x7011, pkt, 3, false);
                    }
                }
            }
            break;
        }

        case CMD_CANVAS_LAUNCH_ALL:
            if (!CheckPermAndLog("ServerProcess_Launch_Shutdown"))
                break;
            if (MessageBoxA(m_hArchWnd, "launch all server process\n\nare you sure?", "warnning", MB_YESNO | MB_ICONQUESTION) == IDYES)
            {
                for (size_t i = 0; i < m_cards.size(); ++i)
                {
                    if (m_cards[i].nType == CARD_COMMON || m_cards[i].nType == CARD_SHARD)
                    {
                        for (size_t b = 0; b < m_cards[i].vecBodyIDs.size(); ++b)
                        {
                            const SERVER_BODY* pBody = m_pArch ? m_pArch->FindBody(m_cards[i].vecBodyIDs[b]) : NULL;
                            if (pBody && _stricmp(GetModuleSafeName(m_pArch, pBody), "GlobalManager") != 0)
                                SendLaunchBody(pBody->wID);
                        }
                    }
                }
            }
            break;

        case CMD_CANVAS_SHUTDOWN_ALL:
            if (!CheckPermAndLog("ServerProcess_Launch_Shutdown"))
                break;
            if (MessageBoxA(m_hArchWnd, "shutdown all server process\n\nare you sure?", "warnning", MB_YESNO | MB_ICONQUESTION) == IDYES)
            {
                for (size_t i = 0; i < m_cards.size(); ++i)
                {
                    if (m_cards[i].nType == CARD_COMMON)
                    {
                        for (size_t b = 0; b < m_cards[i].vecBodyIDs.size(); ++b)
                        {
                            const SERVER_BODY* pBody = m_pArch ? m_pArch->FindBody(m_cards[i].vecBodyIDs[b]) : NULL;
                            if (!pBody) continue;
                            const char* pszMod = GetModuleSafeName(m_pArch, pBody);
                            if (_stricmp(pszMod, "GlobalManager") != 0 && _stricmp(pszMod, "FarmManager") != 0)
                                SendShutdownBody(pBody->wID, false);
                        }
                    }
                    else if (m_cards[i].nType == CARD_SHARD)
                    {
                        for (size_t b = 0; b < m_cards[i].vecBodyIDs.size(); ++b)
                        {
                            const SERVER_BODY* pBody = m_pArch ? m_pArch->FindBody(m_cards[i].vecBodyIDs[b]) : NULL;
                            if (pBody && _stricmp(GetModuleSafeName(m_pArch, pBody), "AgentServer") == 0)
                                SendShutdownBody(pBody->wID, false);
                        }
                    }
                }
                for (size_t i = 0; i < m_cards.size(); ++i)
                {
                    if (m_cards[i].nType == CARD_SHARD)
                    {
                        for (size_t b = 0; b < m_cards[i].vecBodyIDs.size(); ++b)
                        {
                            const SERVER_BODY* pBody = m_pArch ? m_pArch->FindBody(m_cards[i].vecBodyIDs[b]) : NULL;
                            if (pBody && _stricmp(GetModuleSafeName(m_pArch, pBody), "AgentServer") != 0)
                                QueueShutdownStep(pBody->wID, 4000, false);
                        }
                    }
                }
            }
            break;

        case CMD_CANVAS_REG_SUSP:
            SendSuspectedUserCmd(0, 0);
            break;

        case CMD_CANVAS_UNREG_SUSP:
            SendSuspectedUserCmd(0, 1);
            break;
        }
    }

    void QueryAllPingsAndPerf()
    {
        if (!m_pArch || !m_pConn || !m_pConn->IsConnected())
            return;

        const ServerBodyList* pBodyList = m_pArch->GetBodyList();
        if (pBodyList)
        {
            for (ServerBodyList::const_iterator it = pBodyList->begin(); it != pBodyList->end(); ++it)
            {
                const SERVER_BODY* pBody = *it;
                if (!pBody)
                    continue;
                if (!IsBodyControllableModule(m_pArch, pBody))
                    continue;

                if (pBody->nState == 4 || pBody->nState == 5)
                {
                    m_mapPingFails[pBody->wID] = m_mapPingFails[pBody->wID] + 1;
                    m_pConn->SendPacket(0x7005, &pBody->wID, 2, false);
                }
                else
                {
                    m_mapPingFails[pBody->wID] = 0;
                }
            }
        }

        const CertMachineList* pMachList = m_pArch->GetMachineList();
        if (pMachList)
        {
            for (CertMachineList::const_iterator it = pMachList->begin(); it != pMachList->end(); ++it)
            {
                const CERT_MACHINE* pMach = *it;
                if (!pMach)
                    continue;
                const SERVER_BODY* pMM = m_pArch->FindBody(pMach->wMachineManagerID);
                if (pMM && (pMM->nState == 4 || pMM->nState == 5))
                    m_pConn->SendPacket(0x7009, &pMM->wID, 2, false);
            }
        }
    }

    void EnsureAlarmDialog()
    {
        if (m_hAlarmDlg && IsWindow(m_hAlarmDlg))
            return;
        m_hAlarmDlg = CreateDialogParamA(m_hPluginModule, MAKEINTRESOURCEA(IDD_ALARM_DLG),
            m_hArchWnd, AlarmDlgProc, (LPARAM)this);
        if (m_hAlarmDlg)
        {
            m_hAlarmList = GetDlgItem(m_hAlarmDlg, IDC_ALARM_LIST);
            if (m_hAlarmList)
            {
                ListView_SetExtendedListViewStyle(m_hAlarmList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
                LVCOLUMNA col = { 0 };
                col.mask = LVCF_TEXT | LVCF_WIDTH;
                col.pszText = const_cast<char*>("Time");   col.cx = 135; ListView_InsertColumn(m_hAlarmList, 0, &col);
                col.pszText = const_cast<char*>("ID");     col.cx = 55;  ListView_InsertColumn(m_hAlarmList, 1, &col);
                col.pszText = const_cast<char*>("Module"); col.cx = 130; ListView_InsertColumn(m_hAlarmList, 2, &col);
                col.pszText = const_cast<char*>("Reason"); col.cx = 220; ListView_InsertColumn(m_hAlarmList, 3, &col);
            }
        }
    }

    void PlayAlarmSound()
    {
        if (!m_bAlarmRinging && !m_bNoMoreAlarm)
        {
            m_bAlarmRinging = true;
            PlaySoundA(MAKEINTRESOURCEA(IDW_ALARM_WAVE), m_hPluginModule, SND_RESOURCE | SND_ASYNC | SND_LOOP);
            SetTimer(m_hArchWnd, IDT_ALARM_BEEP, 500, NULL);
        }
    }

    void StopAlarmSound()
    {
        if (m_bAlarmRinging)
        {
            m_bAlarmRinging = false;
            PlaySoundA(NULL, NULL, 0);
            if (m_hArchWnd && IsWindow(m_hArchWnd))
                KillTimer(m_hArchWnd, IDT_ALARM_BEEP);
        }
    }

    void TriggerAlarm(const SERVER_BODY* pBody, const char* pszReason)
    {
        if (!pBody || m_bGlobalAlarmDeactivated || m_bNoMoreAlarm)
            return;

        EnsureAlarmDialog();
        if (m_hAlarmDlg && m_hAlarmList)
        {
            SYSTEMTIME st;
            GetLocalTime(&st);
            char szTime[64] = { 0 }, szId[16] = { 0 };
            sprintf_s(szTime, sizeof(szTime), "%04u-%02u-%02u %02u:%02u:%02u",
                (unsigned)st.wYear, (unsigned)st.wMonth, (unsigned)st.wDay,
                (unsigned)st.wHour, (unsigned)st.wMinute, (unsigned)st.wSecond);
            sprintf_s(szId, sizeof(szId), "%u", (unsigned)pBody->wID);

            LVITEMA item = { 0 };
            item.mask    = LVIF_TEXT;
            item.iItem   = ListView_GetItemCount(m_hAlarmList);
            item.pszText = szTime;
            int idx = ListView_InsertItem(m_hAlarmList, &item);
            if (idx >= 0)
            {
                ListView_SetItemText(m_hAlarmList, idx, 1, szId);
                ListView_SetItemText(m_hAlarmList, idx, 2, const_cast<char*>(GetModuleSafeName(m_pArch, pBody)));
                ListView_SetItemText(m_hAlarmList, idx, 3, const_cast<char*>(pszReason));
                ListView_EnsureVisible(m_hAlarmList, idx, FALSE);
            }
            SetDlgItemTextA(m_hAlarmDlg, IDC_ALARM_TIME, szTime);
            ShowWindow(m_hAlarmDlg, SW_SHOW);
        }
        PlayAlarmSound();
    }

    void Handle2005StateChange()
    {
        if (!m_pArch)
            return;
        const ServerBodyList* pBodyList = m_pArch->GetBodyList();
        if (!pBodyList)
            return;
        for (ServerBodyList::const_iterator bit = pBodyList->begin(); bit != pBodyList->end(); ++bit)
        {
            const SERVER_BODY* pBody = *bit;
            if (!pBody)
                continue;
            int nPrev = 0;
            std::map<WORD, int>::iterator it = m_mapPrevBodyState.find(pBody->wID);
            if (it != m_mapPrevBodyState.end())
                nPrev = it->second;
            m_mapPrevBodyState[pBody->wID] = pBody->nState;

            if ((nPrev == 4 || nPrev == 5) && IsBodyOffline(pBody->nState))
            {
                if (IsBodyControlLocked(pBody->wID))
                    continue;

                bool bCardAlarm = true;
                for (size_t c = 0; c < m_cards.size(); ++c)
                {
                    if ((pBody->wShardID != 0 && m_cards[c].wShardID == pBody->wShardID) ||
                        (pBody->wShardID == 0 && m_cards[c].nType == CARD_COMMON))
                    {
                        bCardAlarm = m_cards[c].bAlarmEnabled;
                        break;
                    }
                }
                if (bCardAlarm)
                {
                    Log(SMC_LOG_FATAL, "server unexpected offline : ^3%u:^4%s",
                        (unsigned)pBody->wID, GetModuleSafeName(m_pArch, pBody));
                    TriggerAlarm(pBody, "Server closed unexpectedly");
                }
            }
        }
    }

    void HandleB005Ping(const BYTE* pData, WORD wSize)
    {
        if (!pData || wSize < 3)
            return;
        WORD wBodyID = 0;
        memcpy(&wBodyID, pData + 1, 2);
        if (pData[0] == 1)
            m_mapPingFails[wBodyID] = 0;
    }

    void HandleB006Launch(const BYTE* pData, WORD wSize)
    {
        if (!pData || wSize < 3)
            return;
        BYTE byResult = pData[0];
        if (byResult == 1)
        {
            WORD wBodyID = 0;
            memcpy(&wBodyID, pData + 1, 2);
            const SERVER_BODY* pBody = m_pArch ? m_pArch->FindBody(wBodyID) : NULL;
            if (!pBody)
                Log(SMC_LOG_NOTIFY, "launch server success : ^3%u", (unsigned)wBodyID);
            else
                Log(SMC_LOG_NOTIFY, "launch server success : ^3%u:^4%s",
                    (unsigned)wBodyID, GetModuleSafeName(m_pArch, pBody));
        }
        else if (wSize >= 4)
        {
            BYTE byErr = pData[1];
            WORD wBodyID = 0;
            memcpy(&wBodyID, pData + 2, 2);
            const SERVER_BODY* pBody = m_pArch ? m_pArch->FindBody(wBodyID) : NULL;
            char szErr[32] = { 0 };
            sprintf_s(szErr, sizeof(szErr), "err=%u", (unsigned)byErr);
            if (!pBody)
                Log(SMC_LOG_FATAL, "launch server failed : ^3%u - ^2%s", (unsigned)wBodyID, szErr);
            else
                Log(SMC_LOG_FATAL, "launch server failed : ^3%u:^4%s - ^2%s",
                    (unsigned)wBodyID, GetModuleSafeName(m_pArch, pBody), szErr);
        }
    }

    void HandleB007Shutdown(const BYTE* pData, WORD wSize)
    {
        if (!pData || wSize < 3)
            return;
        if (pData[0] == 1)
        {
            WORD wBodyID = 0;
            memcpy(&wBodyID, pData + 1, 2);
            const SERVER_BODY* pBody = m_pArch ? m_pArch->FindBody(wBodyID) : NULL;
            Log(SMC_LOG_NOTIFY, "shutdown server success : ^3%u:^4%s",
                (unsigned)wBodyID, GetModuleSafeName(m_pArch, pBody));
        }
        else if (wSize >= 4)
        {
            WORD wBodyID = 0;
            memcpy(&wBodyID, pData + 2, 2);
            const SERVER_BODY* pBody = m_pArch ? m_pArch->FindBody(wBodyID) : NULL;
            Log(SMC_LOG_FATAL, "shutdown server failed : ^3%u:^4%s (err=%u)",
                (unsigned)wBodyID, GetModuleSafeName(m_pArch, pBody), (unsigned)pData[1]);
        }
    }

    void HandleB008OperateService(const BYTE* pData, WORD wSize)
    {
        if (!pData || wSize < 3)
            return;
        if (pData[0] == 1 && wSize >= 4)
        {
            WORD wBodyID = 0;
            memcpy(&wBodyID, pData + 2, 2);
            const SERVER_BODY* pBody = m_pArch ? m_pArch->FindBody(wBodyID) : NULL;
            Log(SMC_LOG_NOTIFY, "%s service success : ^3%u:^4%s",
                (pData[1] == 1) ? "start" : "stop",
                (unsigned)wBodyID, GetModuleSafeName(m_pArch, pBody));
        }
        else
        {
            Log(SMC_LOG_FATAL, "operate service failed (err=%u)", (unsigned)((wSize >= 2) ? pData[1] : pData[0]));
        }
    }

    void HandleB009Perf(const BYTE* pData, WORD wSize)
    {
        if (!pData || wSize < 4 || !m_pArch)
            return;
        if (pData[0] == 2)
        {
            BYTE byErr = pData[1];
            WORD wBodyID = 0;
            memcpy(&wBodyID, pData + 2, 2);
            const SERVER_BODY* pBody = m_pArch->FindBody(wBodyID);
            const char* pszMach = (pBody && pBody->pMachine) ? GetMachineSafeName(pBody->pMachine) : "unknown";
            if (byErr == 1)
                Log(SMC_LOG_FATAL, "cannot query machine status : ^4%s - ^2invalid machine manager", pszMach);
            else if (byErr == 2)
                Log(SMC_LOG_FATAL, "cannot query machine status : ^4%s - ^2relaymsg", pszMach);
            else if (byErr == 3)
                Log(SMC_LOG_FATAL, "cannot query machine status : ^4%s - ^2machine manager internal error", pszMach);
        }
    }

    void HandleB010ShardSetting(const BYTE* pData, WORD wSize)
    {
        if (!pData || wSize < 4)
            return;
        if (pData[0] == 1)
        {
            WORD wShardID = 0;
            memcpy(&wShardID, pData + 1, 2);
            Log(SMC_LOG_NOTIFY, "shard data updated : Shard[%u]", (unsigned)wShardID);
        }
        else
        {
            Log(SMC_LOG_FATAL, "change shard data failed");
        }
    }

    void HandleB011ShardServiceType(const BYTE* pData, WORD wSize)
    {
        if (!pData || wSize < 4)
            return;
        if (pData[0] == 1)
        {
            WORD wShardID = 0;
            memcpy(&wShardID, pData + 1, 2);
            Log(SMC_LOG_NOTIFY, "change shard service type success : Shard[%u]", (unsigned)wShardID);
        }
        else
        {
            Log(SMC_LOG_FATAL, "change shard service type failed");
        }
    }

    void HandleSimpleResult(WORD wOpcode, const BYTE* pData, WORD wSize, const char* pszAction)
    {
        if (!pData || wSize < 1)
            return;
        if (pData[0] == 1)
            Log(SMC_LOG_NOTIFY, "%s success", pszAction);
        else
            Log(SMC_LOG_FATAL, "%s failed (0x%x)", pszAction, (unsigned)wOpcode);
    }

    void Handle8014SuspectedUsers(const BYTE* pData, WORD wSize)
    {
        if (!pData || wSize < 14 || !m_pArch)
            return;
        int   nOp      = 0;
        WORD  wShardID = 0;
        int   nErr     = 0;
        DWORD dwCount  = 0;
        memcpy(&nOp,      pData + 0,  4);
        memcpy(&wShardID, pData + 4,  2);
        memcpy(&nErr,     pData + 6,  4);
        memcpy(&dwCount,  pData + 10, 4);

        const CERT_SHARD* pShard = m_pArch->FindShard(wShardID);
        if (!pShard)
        {
            Log(SMC_LOG_FATAL, "Not found [ %u ]Shard!!", (unsigned)wShardID);
            return;
        }
        if (nErr == 2)
        {
            Log(SMC_LOG_FATAL, "Failed to Investigate suspect user!! [ %u ]%s Command[ %d ]",
                (unsigned)wShardID, GetShardSafeName(pShard), nOp);
            return;
        }

        const char* pszCmd = (nOp == 0) ? "Register" : ((nOp == 1) ? "Unregister" : "Show Registered");
        std::string strJids;
        size_t pos = 14;
        for (DWORD i = 0; i < dwCount && pos + 4 <= wSize; ++i)
        {
            DWORD dwJid = 0;
            memcpy(&dwJid, pData + pos, 4);
            pos += 4;
            char szTmp[32] = { 0 };
            sprintf_s(szTmp, sizeof(szTmp), "%lu, ", (unsigned long)dwJid);
            strJids += szTmp;
        }
        Log(SMC_LOG_FATAL, "[ %u ]%s ==> %s suspect user count[ %lu ] : %s",
            (unsigned)wShardID, GetShardSafeName(pShard), pszCmd, (unsigned long)dwCount, strJids.c_str());
    }

    static INT_PTR CALLBACK AlarmDlgProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        CServerControlPlugin* pThis = (CServerControlPlugin*)GetWindowLongPtrA(hDlg, GWLP_USERDATA);
        switch (uMsg)
        {
        case WM_INITDIALOG:
            SetWindowLongPtrA(hDlg, GWLP_USERDATA, lParam);
            return TRUE;
        case WM_COMMAND:
            if (!pThis)
                break;
            if (LOWORD(wParam) == IDC_ALARM_STOP)
            {
                pThis->StopAlarmSound();
                ShowWindow(hDlg, SW_HIDE);
                return TRUE;
            }
            if (LOWORD(wParam) == IDC_ALARM_STOP_NOMORE)
            {
                pThis->m_bNoMoreAlarm = true;
                pThis->StopAlarmSound();
                ShowWindow(hDlg, SW_HIDE);
                return TRUE;
            }
            break;
        case WM_CLOSE:
            if (pThis)
                pThis->StopAlarmSound();
            ShowWindow(hDlg, SW_HIDE);
            return TRUE;
        }
        return FALSE;
    }

    static LRESULT CALLBACK HostWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        CServerControlPlugin* pThis = (CServerControlPlugin*)GetWindowLongPtrA(hWnd, GWLP_USERDATA);
        switch (uMsg)
        {
        case WM_CREATE:
        {
            CREATESTRUCTA* pCs = (CREATESTRUCTA*)lParam;
            pThis = (CServerControlPlugin*)pCs->lpCreateParams;
            SetWindowLongPtrA(hWnd, GWLP_USERDATA, (LONG_PTR)pThis);

            RECT rc;
            GetClientRect(hWnd, &rc);
            pThis->m_hArchWnd = CreateWindowExA(0, kArchWndClass, "ArchitectureView",
                WS_CHILD | WS_VISIBLE | WS_HSCROLL | WS_VSCROLL | WS_TABSTOP,
                0, 0, rc.right - rc.left, rc.bottom - rc.top,
                hWnd, NULL, pThis->m_hPluginModule, pThis);
            return 0;
        }
        case WM_SIZE:
            if (pThis && pThis->m_hArchWnd)
                MoveWindow(pThis->m_hArchWnd, 0, 0, LOWORD(lParam), HIWORD(lParam), TRUE);
            return 0;
        }
        return DefWindowProcA(hWnd, uMsg, wParam, lParam);
    }

    static LRESULT CALLBACK ArchWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        CServerControlPlugin* pThis = (CServerControlPlugin*)GetWindowLongPtrA(hWnd, GWLP_USERDATA);
        switch (uMsg)
        {
        case WM_CREATE:
        {
            CREATESTRUCTA* pCs = (CREATESTRUCTA*)lParam;
            pThis = (CServerControlPlugin*)pCs->lpCreateParams;
            SetWindowLongPtrA(hWnd, GWLP_USERDATA, (LONG_PTR)pThis);
            pThis->m_hArchWnd = hWnd;

            pThis->RebuildCardsFromArch();
            pThis->UpdateScrollBars();
            SetTimer(hWnd, IDT_PING_AND_PERF, 5000, NULL);
            SetTimer(hWnd, IDT_BLINK_DEACT,   500,  NULL);
            SetTimer(hWnd, IDT_SHUTDOWN_STEP, 250,  NULL);
            return 0;
        }
        case WM_DESTROY:
            KillTimer(hWnd, IDT_PING_AND_PERF);
            KillTimer(hWnd, IDT_BLINK_DEACT);
            KillTimer(hWnd, IDT_SHUTDOWN_STEP);
            KillTimer(hWnd, IDT_ALARM_BEEP);
            return 0;

        case WM_SIZE:
            if (pThis)
                pThis->UpdateScrollBars();
            return 0;

        case WM_PAINT:
            if (pThis)
            {
                pThis->PaintCanvas(hWnd);
                return 0;
            }
            break;

        case WM_ERASEBKGND:
            return 1;

        case WM_TIMER:
            if (!pThis)
                break;
            if (wParam == IDT_PING_AND_PERF)
            {
                pThis->QueryAllPingsAndPerf();
                pThis->InvalidateCanvas();
            }
            else if (wParam == IDT_BLINK_DEACT)
            {
                if (pThis->m_bGlobalAlarmDeactivated)
                {
                    pThis->m_bBlinkOn = !pThis->m_bBlinkOn;
                    pThis->InvalidateCanvas();
                }
            }
            else if (wParam == IDT_SHUTDOWN_STEP)
            {
                pThis->ProcessShutdownQueue();
            }
            else if (wParam == IDT_ALARM_BEEP)
            {
                if (pThis->m_hAlarmDlg && IsWindowVisible(pThis->m_hAlarmDlg))
                {
                    pThis->m_nAlarmProgress = (pThis->m_nAlarmProgress + 10) % 100;
                    SendDlgItemMessageA(pThis->m_hAlarmDlg, IDC_ALARM_PROGRESS, PBM_SETPOS, pThis->m_nAlarmProgress, 0);
                }
            }
            return 0;

        case WM_LBUTTONDOWN:
        {
            if (!pThis)
                break;
            SetFocus(hWnd);
            int x = (short)LOWORD(lParam);
            int y = (short)HIWORD(lParam);
            bool bHitToggle = false;
            int nCard = pThis->HitTestCard(x, y, bHitToggle);
            if (nCard >= 0)
            {
                pThis->m_nFocusCardIndex = nCard;
                if (bHitToggle)
                {
                    pThis->m_cards[nCard].bExpanded = !pThis->m_cards[nCard].bExpanded;
                    pThis->UpdateCardBottom(pThis->m_cards[nCard]);
                    pThis->UpdateScrollBars();
                    pThis->InvalidateCanvas();
                    return 0;
                }
                pThis->m_nDragMode      = 1;
                pThis->m_nDragCardIndex = nCard;
                pThis->m_ptDragLast.x   = x;
                pThis->m_ptDragLast.y   = y;
                SetCapture(hWnd);
                pThis->InvalidateCanvas();
            }
            else
            {
                pThis->m_nFocusCardIndex = -1;
                pThis->m_nDragMode       = 2;
                pThis->m_ptDragLast.x    = x;
                pThis->m_ptDragLast.y    = y;
                SetCapture(hWnd);
                SetCursor(pThis->m_hCursorPan);
                pThis->InvalidateCanvas();
            }
            return 0;
        }
        case WM_MOUSEMOVE:
            if (!pThis || pThis->m_nDragMode == 0)
                break;
            {
                int x = (short)LOWORD(lParam);
                int y = (short)HIWORD(lParam);
                int dx = x - pThis->m_ptDragLast.x;
                int dy = y - pThis->m_ptDragLast.y;
                pThis->m_ptDragLast.x = x;
                pThis->m_ptDragLast.y = y;

                if (pThis->m_nDragMode == 1 &&
                    pThis->m_nDragCardIndex >= 0 &&
                    pThis->m_nDragCardIndex < (int)pThis->m_cards.size())
                {
                    sArchCard& card = pThis->m_cards[pThis->m_nDragCardIndex];
                    if (card.rcBounds.left + dx < 0) dx = -card.rcBounds.left;
                    if (card.rcBounds.top  + dy < 0) dy = -card.rcBounds.top;
                    OffsetRect(&card.rcBounds, dx, dy);
                    pThis->UpdateScrollBars();
                    pThis->InvalidateCanvas();
                }
                else if (pThis->m_nDragMode == 2)
                {
                    SetCursor(pThis->m_hCursorPan);
                    pThis->m_nScrollX -= dx;
                    pThis->m_nScrollY -= dy;
                    pThis->UpdateScrollBars();
                    pThis->InvalidateCanvas();
                }
            }
            return 0;

        case WM_LBUTTONUP:
            if (pThis && pThis->m_nDragMode != 0)
            {
                pThis->m_nDragMode      = 0;
                pThis->m_nDragCardIndex = -1;
                ReleaseCapture();
                SetCursor(pThis->m_hCursorArrow);
                return 0;
            }
            break;

        case WM_RBUTTONDOWN:
        {
            if (!pThis)
                break;
            SetFocus(hWnd);
            int x = (short)LOWORD(lParam);
            int y = (short)HIWORD(lParam);
            bool bDummy = false;
            int nCard = pThis->HitTestCard(x, y, bDummy);
            POINT ptScreen = { x, y };
            ClientToScreen(hWnd, &ptScreen);
            if (nCard >= 0)
            {
                pThis->m_nFocusCardIndex = nCard;
                pThis->InvalidateCanvas();
                pThis->ShowCardContextMenu(nCard, ptScreen);
            }
            else
            {
                pThis->m_nFocusCardIndex = -1;
                pThis->InvalidateCanvas();
                pThis->ShowCanvasContextMenu(ptScreen);
            }
            return 0;
        }
        case WM_KEYDOWN:
            if (pThis && wParam == 'F' && (GetKeyState(VK_CONTROL) & 0x8000))
            {
                WORD wShardID = 0;
                if (DialogBoxParamA(pThis->m_hPluginModule, MAKEINTRESOURCEA(IDD_FIND_SHARD_BY_ID),
                        hWnd, FindShardDlgProc, (LPARAM)&wShardID) == IDOK)
                {
                    for (size_t i = 0; i < pThis->m_cards.size(); ++i)
                    {
                        if (pThis->m_cards[i].nType == CARD_SHARD && pThis->m_cards[i].wShardID == wShardID)
                        {
                            pThis->m_cards[i].bVisible = true;
                            pThis->m_nFocusCardIndex   = (int)i;
                            pThis->m_nScrollX = pThis->m_cards[i].rcBounds.left - 20;
                            pThis->m_nScrollY = pThis->m_cards[i].rcBounds.top  - 20;
                            pThis->UpdateScrollBars();
                            pThis->InvalidateCanvas();
                            break;
                        }
                    }
                }
                return 0;
            }
            break;

        case WM_HSCROLL:
        {
            if (!pThis)
                break;
            SCROLLINFO si = { sizeof(si), SIF_ALL };
            GetScrollInfo(hWnd, SB_HORZ, &si);
            int pos = pThis->m_nScrollX;
            switch (LOWORD(wParam))
            {
            case SB_LINELEFT:   pos -= 20; break;
            case SB_LINERIGHT:  pos += 20; break;
            case SB_PAGELEFT:   pos -= (int)si.nPage; break;
            case SB_PAGERIGHT:  pos += (int)si.nPage; break;
            case SB_THUMBTRACK: pos = si.nTrackPos; break;
            }
            pThis->m_nScrollX = pos;
            pThis->UpdateScrollBars();
            pThis->InvalidateCanvas();
            return 0;
        }
        case WM_VSCROLL:
        {
            if (!pThis)
                break;
            SCROLLINFO si = { sizeof(si), SIF_ALL };
            GetScrollInfo(hWnd, SB_VERT, &si);
            int pos = pThis->m_nScrollY;
            switch (LOWORD(wParam))
            {
            case SB_LINEUP:     pos -= 20; break;
            case SB_LINEDOWN:   pos += 20; break;
            case SB_PAGEUP:     pos -= (int)si.nPage; break;
            case SB_PAGEDOWN:   pos += (int)si.nPage; break;
            case SB_THUMBTRACK: pos = si.nTrackPos; break;
            }
            pThis->m_nScrollY = pos;
            pThis->UpdateScrollBars();
            pThis->InvalidateCanvas();
            return 0;
        }
        case WM_MOUSEWHEEL:
            if (pThis)
            {
                int delta = GET_WHEEL_DELTA_WPARAM(wParam);
                pThis->m_nScrollY -= (delta / WHEEL_DELTA) * 40;
                pThis->UpdateScrollBars();
                pThis->InvalidateCanvas();
                return 0;
            }
            break;
        }
        return DefWindowProcA(hWnd, uMsg, wParam, lParam);
    }
};

__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)
{
    if (!pInfo)
        return false;
    CServerControlPlugin* pPlug = new CServerControlPlugin();
    if (!pPlug->Initialize(pInfo))
    {
        delete pPlug;
        return false;
    }
    pInfo->pOutPlugin = pPlug;
    return true;
}

BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID)
{
    return TRUE;
}
