#include "ArchitectureView.h"

#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <vector>

#include "BSNet/Msg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "ChangeShardDataWindow.h"
#include "ServerControl.h"
#include "ServerControlWindow.h"
#include "resource.h"

using namespace ServerFramework;

enum
{
    // The repaint timer of the view (also the alarm checks).
    ARCH_TIMER_ID               = 0x1001,
    ARCH_TIMER_ELAPSE           = 500,
    // Rows of the body and machine lists of an expanded figure.
    ARCH_ROW_HEIGHT             = 70,
    ARCH_MACHINES_PER_FIGURE    = 7,
    // Pings without answer before the body counts as not answering.
    ARCH_MAX_PENDING_PINGS      = 5,
    // Control lock times (ms).
    ARCH_LOCK_LAUNCH            = 10000,
    ARCH_LOCK_SHUTDOWN          = 10000,
    ARCH_LOCK_SHUTDOWN_SAVE     = 60000,
    ARCH_LOCK_SERVICE           = 1000,
    // Waits of the shutdowns (ms): after the agent servers, for the game servers' saving.
    ARCH_WAIT_AGENT_SHUTDOWN    = 4000,
    ARCH_WAIT_GAME_SERVER_SAVE  = 60000,
    // Version of SMC_ServerControl.cfg.
    ARCH_LAYOUT_VERSION         = 2,
};

// Commands of the view's own menu (the "Show : <figure>" items use the figure pointer).
enum
{
    ARCH_CMD_RESET_SCROLL           = 1,
    ARCH_CMD_REARRANGE              = 2,
    ARCH_CMD_REACTIVATE_ALARM       = 3,
    ARCH_CMD_DEACTIVATE_ALARM       = 4,
    ARCH_CMD_LAUNCH_ALL             = 5,
    ARCH_CMD_SHUTDOWN_ALL           = 6,
    ARCH_CMD_SHARDS_OPERATING       = 7,
    ARCH_CMD_SHARDS_EXAMINE         = 8,
    ARCH_CMD_START_ALL_SERVICE      = 9,
    ARCH_CMD_REGISTER_SUSPECTED     = 13,
    ARCH_CMD_UNREGISTER_SUSPECTED   = 14,
};

// Commands of the figure menus.
enum
{
    FIGURE_CMD_LAUNCH_ALL           = 1,
    FIGURE_CMD_SHUTDOWN_ALL         = 2,
    FIGURE_CMD_START_SERVICE        = 3,
    FIGURE_CMD_STOP_SERVICE         = 4,
    // division
    DIVISION_CMD_REFRESH_ARTICLE    = 5,
    DIVISION_CMD_HIDE               = 6,
    DIVISION_CMD_REFRESH_FRANCHISE  = 7,
    // shard
    SHARD_CMD_HIDE                  = 5,
    SHARD_CMD_DISABLE_ALARM         = 6,
    SHARD_CMD_ENABLE_ALARM          = 7,
    SHARD_CMD_CHANGE_NAME           = 8,
    SHARD_CMD_CHANGE_MAX_USER       = 9,
    SHARD_CMD_SERVICE_OPERATING     = 0x10,
    SHARD_CMD_SERVICE_EXAMINE       = 0x11,
    SHARD_CMD_SERVICE_HIDDEN        = 0x12,
    SHARD_CMD_SHOW_SUSPECTED        = 0x14,
    SHARD_CMD_LAUNCH_ALL_AUTOSTART  = 0x101,
    // machine
    MACHINE_CMD_HIDE                = 1,
    // + body ID: launch / shut down one body
    FIGURE_CMD_LAUNCH_BODY          = 0x10000,
    FIGURE_CMD_SHUTDOWN_BODY        = 0x20000,
};

static const char s_szGameServer[] = "SR_GameServer";
static const char s_szExceptedShardFile[] = "ExceptedMonitoringShard.txt";
static const char s_szSuspectedUserFile[] = "SuspectedUserJID.txt";

// 0x10010A90: the names are equal, case and sort-order insensitive (as CompareStringA with
// NORM_IGNORECASE | SORT_STRINGSORT sees them).
static bool IsSameNameNoCase(const char* pszName1, const char* pszName2)
{
    return CompareStringA(LOCALE_USER_DEFAULT, NORM_IGNORECASE | SORT_STRINGSORT, pszName1,
                          lstrlenA(pszName1), pszName2, lstrlenA(pszName2)) == CSTR_EQUAL;
}

// 0x100109D0: the module is SR_GameServer (case-sensitive).
static bool IsGameServerModule(const char* pszModule)
{
    return CompareStringA(LOCALE_USER_DEFAULT, 0, pszModule, lstrlenA(pszModule),
                          s_szGameServer, lstrlenA(s_szGameServer)) == CSTR_EQUAL;
}

// The message loop of the waits of the shutdowns: dispatches everything but right clicks
// until dwElapse ms after dwStart (inlined three times in the original).
static void PumpMessagesUntil(DWORD dwStart, DWORD dwElapse)
{
    MSG msg;
    while (GetTickCount() - dwStart < dwElapse)
    {
        while (PeekMessageA(&msg, NULL, 0, 0, PM_NOREMOVE))
        {
            GetMessageA(&msg, NULL, 0, 0);
            if (msg.message != WM_RBUTTONDOWN)
            {
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }
        }
    }
}

// 0x10018930 (2009 framework): the face of the user's language.
static const char* GetLocaleFontFace(LANGID wLangID)
{
    switch (wLangID)
    {
    case 0x404: return "PMingliu";
    case 0x411: return "MS Gothic";
    case 0x419: return "Tahoma";
    case 0x41E: return "Microsoft Sans Serif";
    case 0x804: return "SimSun";
    default:    return "Gulim";
    }
}

// CScopedFaceFont (0x1001EA00 / 0x1001EA60, 2009 framework) is in Plugins\Common\PluginUtil.h.

// 0x1001F1C0 (2009 framework): nPercent of the colour, the rest white.
static COLORREF BlendWithWhite(COLORREF clr, BYTE nPercent)
{
    return Color_BlendPercent(RGB(255, 255, 255), clr, nPercent);
}

// 0x10022680: the whole file (with a terminator after it) in a new buffer, which nothing frees.
static BOOL ReadExceptedShardFile(char** ppBuffer, DWORD* pdwSize)
{
    HANDLE hFile = CreateFileA(s_szExceptedShardFile, GENERIC_READ, FILE_SHARE_READ, NULL,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return FALSE;
    DWORD dwSize = GetFileSize(hFile, NULL);
    char* pBuffer = (char*)operator new(dwSize + 1);
    pBuffer[dwSize] = 0;
    *ppBuffer = pBuffer;
    *pdwSize = dwSize;
    ReadFile(hFile, pBuffer, dwSize, &dwSize, NULL);
    CloseHandle(hFile);
    return pBuffer != NULL;
}

// 0x10009650: one shard name per CR LF line; empty lines are skipped.
static BOOL ParseExceptedShards(const char* pBuffer, DWORD dwSize,
                                std::set<std::string>* pSet)
{
    if (!dwSize)
        return FALSE;
    char szLine[128];
    memset(szLine, 0, sizeof(szLine));
    DWORD dwPos = 0;
    DWORD dwLen = 0;
    do
    {
        const char* pLine = pBuffer + dwPos;
        if (*pLine != '\r')
        {
            do
            {
                if (pLine[dwLen + 1] == '\n' || dwSize <= dwLen + dwPos)
                    break;
                dwLen = (DWORD)(CharNextA(pLine + dwLen) - pBuffer - dwPos);
            } while (pLine[dwLen] != '\r');
        }
        // At most 127 bytes of the line (the binary copies a longer line past the buffer).
        memcpy(szLine, pLine, dwLen < sizeof(szLine) ? dwLen : sizeof(szLine) - 1);
        dwPos += dwLen + 2;
        dwLen = 0;
        std::string strName(szLine);
        if (strName.size())
            pSet->insert(strName);
        memset(szLine, 0, sizeof(szLine));
    } while (dwSize >= dwPos);
    return TRUE;
}

// 0x10003DE0
CArchitectureView::CArchitectureView()
{
    m_apfnDrawFigure[SC_FIGURE_DIVISION] = &CArchitectureView::DrawDivisionFigure;
    m_apfnDrawFigure[SC_FIGURE_SHARD] = &CArchitectureView::DrawShardFigure;
    m_apfnDrawFigure[SC_FIGURE_MACHINE] = &CArchitectureView::DrawMachineFigure;
    m_apfnBuildMenu[SC_FIGURE_DIVISION] = &CArchitectureView::BuildDivisionMenu;
    m_apfnBuildMenu[SC_FIGURE_SHARD] = &CArchitectureView::BuildShardMenu;
    m_apfnBuildMenu[SC_FIGURE_MACHINE] = &CArchitectureView::BuildMachineMenu;
    m_apfnOnCommand[SC_FIGURE_DIVISION] = &CArchitectureView::OnDivisionCommand;
    m_apfnOnCommand[SC_FIGURE_SHARD] = &CArchitectureView::OnShardCommand;
    m_apfnOnCommand[SC_FIGURE_MACHINE] = &CArchitectureView::OnMachineCommand;
    m_pSelected = NULL;
    m_bDragging = FALSE;
    m_ptScroll.x = 0;
    m_ptScroll.y = 0;
    m_bScrolling = FALSE;
    m_bDetailStatistics = FALSE;
    m_bBlink = FALSE;
    m_dwBlinkTick = 0;
    m_mapPendingLaunch.clear();
}

// 0x10004070
CArchitectureView::~CArchitectureView()
{
}

// 0x10004140
bool CArchitectureView::Create(HINSTANCE hInstance, HWND hParent)
{
    m_bDetailStatistics = g_pSMArch->HasPermission("Detail_Statistics");
    if (!RegisterWindowClass(hInstance, "ArchitectureView"))
        return false;
    m_hCursor = LoadCursorA(NULL, IDC_ARROW);
    RECT rc = { 0, 0, 10, 10 };
    if (!CreateWin32Window(0, "ArchitectureView", "ArchitectureView", WS_CHILD | WS_VISIBLE,
                           hParent, hInstance, rc, NULL) ||
        !m_AlarmWindow.Create(hInstance, m_hWnd))
        return false;
    InsertMsgHandler(WM_ERASEBKGND, &CArchitectureView::OnEraseBkgnd);
    InsertMsgHandler(WM_PAINT, &CArchitectureView::OnPaint);
    InsertMsgHandler(WM_LBUTTONDOWN, &CArchitectureView::OnLButtonDown);
    InsertMsgHandler(WM_LBUTTONUP, &CArchitectureView::OnLButtonUp);
    InsertMsgHandler(WM_MOUSEMOVE, &CArchitectureView::OnMouseMove);
    InsertMsgHandler(WM_RBUTTONDOWN, &CArchitectureView::OnRButtonDown);
    InsertMsgHandler(WM_TIMER, &CArchitectureView::OnTimer);
    SetTimer(m_hWnd, ARCH_TIMER_ID, ARCH_TIMER_ELAPSE, NULL);

    HDC hDC = GetDC(m_hWnd);
    m_hMemDC = CreateCompatibleDC(hDC);
    m_hMemBitmap = CreateCompatibleBitmap(hDC, GetSystemMetrics(SM_CXFULLSCREEN),
                                          GetSystemMetrics(SM_CYFULLSCREEN));
    SelectObject(m_hMemDC, m_hMemBitmap);

    char szText[MAX_PATH];

    // The division.
    ARCH_FIGURE* pFigure = new ARCH_FIGURE;
    pFigure->nKind = SC_FIGURE_DIVISION;
    pFigure->bExpanded = FALSE;
    pFigure->rc.left = 10;
    pFigure->rc.top = 10;
    pFigure->rc.right = pFigure->rc.left + 180;
    pFigure->rc.bottom = pFigure->rc.top + 60;
    pFigure->ptHome.x = 10;
    pFigure->ptHome.y = 10;
    pFigure->aSize[0].cx = 180;
    pFigure->aSize[0].cy = 80;
    pFigure->clrFill = GetNearestColor(hDC, RGB(200, 200, 200));
    pFigure->clrShadow = GetNearestColor(hDC, RGB(120, 120, 120));
    pFigure->clrBorder = GetNearestColor(hDC, RGB(0, 0, 0));
    pFigure->clrSelected = GetNearestColor(hDC, RGB(0, 0, 255));
    CertDivisionList* pDivisionList = g_pSMArch->GetDivisionList();
    sprintf_s(szText, sizeof(szText), "^3Common[^0%s^3]",
              (pDivisionList->front())->szName);
    pFigure->strTitle.assign(szText, strlen(szText));
    sprintf_s(szText, sizeof(szText), "Common[%s]", (pDivisionList->front())->szName);
    pFigure->strName.assign(szText, strlen(szText));
    pFigure->bVisible = TRUE;
    pFigure->pDivision = pDivisionList->front();
    m_listFigure.push_back(pFigure);

    // One figure per shard.
    int x = 200;
    CertShardList* pShardList = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShardList->begin(); it != pShardList->end(); ++it)
    {
        CERT_SHARD* pShard = *it;
        pFigure = new ARCH_FIGURE;
        pFigure->nKind = SC_FIGURE_SHARD;
        pFigure->bExpanded = FALSE;
        pFigure->rc.left = x;
        pFigure->rc.top = 10;
        pFigure->rc.right = x + 180;
        pFigure->rc.bottom = 90;
        pFigure->ptHome.x = x;
        pFigure->ptHome.y = 10;
        pFigure->pShard = pShard;
        pFigure->aSize[0].cx = 180;
        pFigure->aSize[0].cy = 80;
        pFigure->clrFill = GetNearestColor(hDC, RGB(200, 200, 255));
        pFigure->clrShadow = GetNearestColor(hDC, RGB(120, 120, 140));
        pFigure->clrBorder = GetNearestColor(hDC, RGB(0, 0, 0));
        pFigure->clrSelected = GetNearestColor(hDC, RGB(0, 0, 255));
        sprintf_s(szText, sizeof(szText), "^3Shard[^0%d^3][^0%s^3]", pShard->wID,
                  pShard->szName);
        pFigure->strTitle.assign(szText, strlen(szText));
        sprintf_s(szText, sizeof(szText), "Shard[%s]", pShard->szName);
        pFigure->strName.assign(szText, strlen(szText));
        pFigure->bVisible = TRUE;
        m_listFigure.push_back(pFigure);
        x += 190;
    }

    // The machines, ARCH_MACHINES_PER_FIGURE per figure.
    pFigure = NULL;
    int nMachine = 0;
    CertMachineList* pMachineList = g_pSMArch->GetMachineList();
    for (CertMachineList::iterator it = pMachineList->begin(); it != pMachineList->end(); ++it)
    {
        if (!pFigure || !(nMachine % ARCH_MACHINES_PER_FIGURE))
        {
            pFigure = new ARCH_FIGURE;
            pFigure->nKind = SC_FIGURE_MACHINE;
            pFigure->bExpanded = FALSE;
            pFigure->rc.left = x;
            pFigure->rc.top = 10;
            pFigure->rc.right = x + 230;
            pFigure->rc.bottom = 90;
            pFigure->ptHome.x = x;
            pFigure->ptHome.y = 10;
            pFigure->pShard = NULL;
            pFigure->aSize[0].cx = 230;
            pFigure->aSize[0].cy = 80;
            pFigure->clrFill = GetNearestColor(hDC, RGB(255, 255, 200));
            pFigure->clrShadow = GetNearestColor(hDC, RGB(120, 120, 140));
            pFigure->clrBorder = GetNearestColor(hDC, RGB(0, 0, 0));
            pFigure->clrSelected = GetNearestColor(hDC, RGB(0, 0, 255));
            pFigure->bVisible = TRUE;
            sprintf_s(szText, sizeof(szText), "^3ServerMachine [^0%d^3] - [^0%d^3]", nMachine,
                      nMachine + 6);
            pFigure->strTitle.assign(szText, strlen(szText));
            sprintf_s(szText, sizeof(szText), "ServerMachine [%d] - [%d]", nMachine,
                      nMachine + 6);
            pFigure->strName.assign(szText, strlen(szText));
            m_listFigure.push_back(pFigure);
            x += 240;
        }
        pFigure->listMachine.push_back(*it);
        ++nMachine;
    }

    // The bodies of every figure.
    ServerBodyList* pBodyList = g_pSMArch->GetServerBodyList();
    for (ArchFigureList::iterator it = m_listFigure.begin(); it != m_listFigure.end(); ++it)
    {
        ARCH_FIGURE* pEach = *it;
        for (ServerBodyList::iterator itBody = pBodyList->begin(); itBody != pBodyList->end();
             ++itBody)
            AddBodyToFigure(pEach, *itBody);
        UpdateFigureSize(pEach);
        m_listDrawOrder.push_back(pEach);
        if (pEach->nKind != SC_FIGURE_MACHINE)
            SortFigureBodies(pEach);
    }
    LoadLayout();

    m_ahAllRunningIcon[0] = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_NOT_ALL_RUNNING));
    m_ahAllRunningIcon[1] = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_ALL_RUNNING));
    m_ahStateIcon[0] = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_BODY_STATE0));
    m_ahStateIcon[1] = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_BODY_STATE1));
    m_ahStateIcon[2] = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_BODY_STATE2));
    m_ahStateIcon[3] = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_BODY_STATE3));
    m_ahStateIcon[4] = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_BODY_STATE4));
    m_ahStateIcon[5] = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_BODY_STATE5));
    m_ahStateIcon[6] = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_BODY_STATE6));
    m_ahStateIcon[7] = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_BODY_STATE7));
    ReleaseDC(m_hWnd, hDC);
    LoadExceptedShards();
    return true;
}

// 0x10004AF0
void CArchitectureView::RefreshShardTitles()
{
    char szText[MAX_PATH];
    for (ArchFigureList::iterator it = m_listFigure.begin(); it != m_listFigure.end(); ++it)
    {
        ARCH_FIGURE* pFigure = *it;
        if (pFigure->nKind != SC_FIGURE_SHARD)
            continue;
        CERT_SHARD* pShard = pFigure->pShard;
        sprintf_s(szText, sizeof(szText), "^3Shard[^0%d^3][^0%s^3]", pShard->wID,
                  pShard->szName);
        pFigure->strTitle.assign(szText, strlen(szText));
        sprintf_s(szText, sizeof(szText), "Shard[%s]", pShard->szName);
        pFigure->strName.assign(szText, strlen(szText));
    }
}

// 0x10004C10
void CArchitectureView::Release()
{
    SaveLayout();
    for (ArchFigureList::iterator it = m_listFigure.begin(); it != m_listFigure.end(); ++it)
    {
        if (*it)
            delete *it;
    }
    m_listFigure.clear();
    m_mapControlLock.clear();
    for (int i = 0; i < 2; ++i)
        DeleteObject(m_ahAllRunningIcon[i]);
    for (int i = 0; i < SC_BODY_STATE_ICON_COUNT; ++i)
        DeleteObject(m_ahStateIcon[i]);
}

// 0x10004D70
LRESULT CArchitectureView::OnPaint(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    PAINTSTRUCT ps;
    BeginPaint(m_hWnd, &ps);
    RECT rc;
    GetClientRect(&rc);
    m_rcClient = rc;
    Gdi_DrawRectFillOutline(m_hMemDC, &rc, GetSysColor(COLOR_BTNFACE),
                            GetSysColor(COLOR_BTNFACE));
    const char* pszFace = GetLocaleFontFace(GetUserDefaultLangID());
    CScopedFaceFont font(m_hMemDC, 8, pszFace);

    for (ArchFigureList::iterator it = m_listDrawOrder.begin(); it != m_listDrawOrder.end();
         ++it)
    {
        ARCH_FIGURE* pFigure = *it;
        if (!pFigure->bVisible)
            continue;
        DrawFigureFrame(pFigure);
        (this->*m_apfnDrawFigure[pFigure->nKind])(pFigure);
        if (g_pSMSetting->bApplyAutoStartService == 1 && pFigure->nAutoStart == 1)
            AutoStartService(pFigure);
    }

    if (GetTickCount() - m_dwBlinkTick > 500)
    {
        m_bBlink = (m_bBlink + 1) % 2;
        m_dwBlinkTick = GetTickCount();
    }
    if (m_AlarmWindow.m_bNoMoreAlarm && m_bBlink)
    {
        CScopedFaceFont fontBig(m_hMemDC, 24, pszFace);
        // 0x1001EE10: the band behind the text.
        RECT rcBand = { 0, 0, rc.right - rc.left, 40 };
        Gdi_DrawRectFillOutline(m_hMemDC, &rcBand, RGB(200, 200, 200), RGB(200, 200, 200));
        SetTextColor(m_hMemDC, RGB(255, 0, 0));
        Gdi_TextOutf(m_hMemDC, 0, 0, 0, "alarm deactivated !!");
        SetTextColor(m_hMemDC, RGB(0, 0, 0));
    }
    BitBlt(ps.hdc, 0, 0, rc.right - rc.left, rc.bottom - rc.top, m_hMemDC, 0, 0, SRCCOPY);
    EndPaint(m_hWnd, &ps);
    return 0;
}

// 0x10005010
LRESULT CArchitectureView::OnEraseBkgnd(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    return 1;
}

// 0x10005020: shadow, frame (thick in the selection colour when selected) and the expand
// button (yellow when expanded).
void CArchitectureView::DrawFigureFrame(ARCH_FIGURE* pFigure)
{
    RECT rc;
    rc.left = pFigure->rc.left - m_ptScroll.x;
    rc.top = pFigure->rc.top - m_ptScroll.y;
    rc.right = pFigure->rc.right - m_ptScroll.x;
    rc.bottom = pFigure->rc.bottom - m_ptScroll.y;
    SetBkMode(m_hMemDC, TRANSPARENT);
    Gdi_DrawRoundRect(m_hMemDC, rc.left + 6, rc.top + 6, rc.right + 6, rc.bottom + 6, 8, 8,
                      pFigure->clrShadow, pFigure->clrShadow, PS_SOLID, 1);
    if (pFigure == m_pSelected)
        Gdi_DrawRoundRect_wrap(m_hMemDC, &rc, 8, 8, pFigure->clrFill, pFigure->clrSelected,
                               PS_SOLID, 3);
    else
        Gdi_DrawRoundRect_wrap(m_hMemDC, &rc, 8, 8, pFigure->clrFill, pFigure->clrBorder,
                               PS_SOLID, 1);
    Gdi_DrawRoundRect(m_hMemDC, rc.right - 16, rc.top + 6, rc.right, rc.top + 22, 0, 0,
                      pFigure->bExpanded ? RGB(255, 255, 0) : RGB(128, 128, 128), RGB(0, 0, 0),
                      PS_SOLID, 1);
}

// 0x10005110: one body row: state icon, ID and module, and for a running body its response
// time and cords; a locked body gets a frame and a cross that fade out.
void CArchitectureView::DrawBody(SERVER_BODY* pBody, int x, int y, int nWidth)
{
    BYTE byProgress = GetControlLockProgress(pBody->wID);
    COLORREF clrLock = BlendWithWhite(GetSysColor(COLOR_BTNFACE), byProgress);
    if (IsControlLocked(pBody->wID))
        Gdi_DrawRoundRect(m_hMemDC, x + 3, y - 2, x + 39, y + 34, 8, 8, clrLock, clrLock,
                          PS_SOLID, 3);
    int xIcon = x + 5;
    DrawIconEx(m_hMemDC, xIcon, y, m_ahStateIcon[pBody->nState], 32, 32, 0, NULL, DI_NORMAL);
    Gdi_TextOutColoredf(m_hMemDC, x + 40, y, 0, "%02d:^%d%s", pBody->wID,
                        pBody->nState != SC_BODY_STATE_OPERATING ? 0 : 4,
                        pBody->pModule->szName);
    if (pBody->nState == SC_BODY_STATE_OPERATING || pBody->nState == SC_BODY_STATE_STANDBY)
    {
        SM_SERVER_FACULTY* pFaculty = g_pSMArch->GetServerFaculty(pBody->wID);
        Gdi_TextOutColoredf(m_hMemDC, x + 40, y + 12, 0, "Faculty [%d] : %d ms",
                            pFaculty->wPending, pFaculty->dwResponseTime);
        if (pFaculty->wPending > ARCH_MAX_PENDING_PINGS)
            DrawIconEx(m_hMemDC, xIcon, y, m_ahStateIcon[6], 32, 32, 0, NULL, DI_NORMAL);
        DWORD nCords;
        DWORD nUp;
        DWORD nDown;
        g_pSMArch->CountServerCords(&pBody->wID, &nCords, &nUp, &nDown);
        SetBkMode(m_hMemDC, TRANSPARENT);
        SetTextColor(m_hMemDC, RGB(0, 0, 0));
        Gdi_TextOutColoredf(m_hMemDC, x + 40, y + 24, 0, "Cord(^4%02d^0) : ^4%02d^0 - ^2%02d^0",
                            nCords, nUp, nDown);
    }
    if (IsControlLocked(pBody->wID))
    {
        Gdi_DrawLine(m_hMemDC, 3, x + 15, y + 11, x + 25, y + 21, clrLock, PS_SOLID);
        Gdi_DrawLine(m_hMemDC, 3, x + 25, y + 11, x + 15, y + 21, clrLock, PS_SOLID);
    }
    SetBkMode(m_hMemDC, TRANSPARENT);
    SetTextColor(m_hMemDC, RGB(0, 0, 0));
    Gdi_DrawLine(m_hMemDC, 1, xIcon, y - 4, x + nWidth - 5, y - 4, RGB(128, 128, 128), PS_DOT);
}

// 0x10005370
void CArchitectureView::DrawDivisionFigure(ARCH_FIGURE* pFigure)
{
    SM_DIVISION_STATUS* pStatus = g_pSMArch->GetDivisionStatus(pFigure->pDivision->byID);
    int x = pFigure->rc.left - m_ptScroll.x;
    int y = pFigure->rc.top - m_ptScroll.y;
    // The texts go through "%s" (the binary passes them as the format).
    Gdi_TextOutColoredf(m_hMemDC, x + 24, y + 8, 0, "%s", pFigure->strTitle.c_str());
    DrawIconEx(m_hMemDC, x + 5, y + 5, m_ahAllRunningIcon[pStatus->bAllRunning], 16, 16, 0,
               NULL, DI_NORMAL);
    if (m_bDetailStatistics)
    {
        Gdi_TextOutColoredf(m_hMemDC, x + 5, y + 24, 0, "Content User : ^4%04d",
                            pStatus->dwUserCount);
        Gdi_TextOutColoredf(m_hMemDC, x + 5, y + 36, 0, "Daily Visited User : ^4%04d",
                            pStatus->dwDailyVisitors);
        Gdi_TextOutColoredf(m_hMemDC, x + 5, y + 48, 0, "Total Visited User : ^4%04d",
                            pStatus->dwTotalVisitors);
    }
    if (!pFigure->bExpanded)
        return;
    int yRow = y + pFigure->aSize[0].cy;
    for (ServerBodyList::iterator it = pFigure->listBody.begin(); it != pFigure->listBody.end();
         ++it)
    {
        DrawBody(*it, x, yRow, pFigure->rc.right - pFigure->rc.left);
        yRow += ARCH_ROW_HEIGHT;
    }
}

// 0x10005500
void CArchitectureView::DrawShardFigure(ARCH_FIGURE* pFigure)
{
    CERT_SHARD* pShard = pFigure->pShard;
    SM_SHARD_STATUS* pStatus = g_pSMArch->GetShardStatus(pShard->wID);
    int y = pFigure->rc.top - m_ptScroll.y;
    int x = pFigure->rc.left - m_ptScroll.x;
    // The texts go through "%s" (the binary passes them as the format).
    Gdi_TextOutColoredf(m_hMemDC, x + 24, y + 8, 0, "%s", pFigure->strTitle.c_str());
    DrawIconEx(m_hMemDC, x + 5, y + 5, m_ahAllRunningIcon[pStatus->bAllRunning], 16, 16, 0,
               NULL, DI_NORMAL);
    const char* pszType;
    switch (g_pSMArch->GetShardServiceType(pShard->wID))
    {
    case SM_SHARD_SERVICE_OPERATING:
        pszType = "^4Operating";
        break;
    case SM_SHARD_SERVICE_EXAMINE:
        pszType = "^2Examine";
        break;
    case SM_SHARD_SERVICE_HIDDEN:
        pszType = "^5Hidden";
        break;
    default:
        // Another type is "Unknown" (the original prints the shard record as the text).
        pszType = "Unknown";
        break;
    }
    Gdi_TextOutColoredf(m_hMemDC, x + 5, y + 24, 0, "Service Type : %s", pszType);
    if (m_bDetailStatistics)
    {
        Gdi_TextOutColoredf(m_hMemDC, x + 5, y + 36, 0, "Shard User : ^4%04d ^0/ %04d",
                            pStatus->dwUserCount, pShard->w548);
        Gdi_TextOutColoredf(m_hMemDC, x + 5, y + 48, 0, "Active Character : ^4%04d",
                            pStatus->dw4);
        Gdi_TextOutColoredf(m_hMemDC, x + 5, y + 60, 0, "Agent Passive Client : ^4%04d",
                            pStatus->dw8);
    }
    if (!pFigure->bExpanded)
        return;
    int yRow = y + pFigure->aSize[0].cy;
    for (ServerBodyList::iterator it = pFigure->listBody.begin(); it != pFigure->listBody.end();
         ++it)
    {
        DrawBody(*it, x, yRow, pFigure->rc.right - pFigure->rc.left);
        yRow += ARCH_ROW_HEIGHT;
    }
    SetTextColor(m_hMemDC, RGB(0, 0, 0));
}

// 0x10005700
void CArchitectureView::DrawMachineFigure(ARCH_FIGURE* pFigure)
{
    int x = pFigure->rc.left - m_ptScroll.x;
    int y = pFigure->rc.top - m_ptScroll.y;
    // The texts go through "%s" (the binary passes them as the format).
    Gdi_TextOutColoredf(m_hMemDC, x + 24, y + 8, 0, "%s", pFigure->strTitle.c_str());
    Gdi_TextOutColoredf(m_hMemDC, x + 5, y + 24, 0, "count: %d", pFigure->listMachine.size());
    DrawIconEx(m_hMemDC, x + 5, y + 5, m_ahAllRunningIcon[1], 16, 16, 0, NULL, DI_NORMAL);
    if (!pFigure->bExpanded)
        return;
    int yRow = y + pFigure->aSize[0].cy;
    int yLine = yRow - 4;
    int yText = yRow + 12;
    for (CertMachineList::iterator it = pFigure->listMachine.begin();
         it != pFigure->listMachine.end(); ++it)
    {
        CERT_MACHINE* pMachine = *it;
        SERVER_BODY* pManager = g_pSMArch->FindServerBody(pMachine->wMachineManagerID);
        SM_MACHINE_STATUS* pStatus = g_pSMArch->GetMachineStatus(pMachine->dwID);
        if (pManager)
        {
            DrawIconEx(m_hMemDC, x + 5, yRow, m_ahStateIcon[pManager->nState], 32, 32, 0, NULL,
                       DI_NORMAL);
            Gdi_TextOutColoredf(m_hMemDC, x + 40, yRow, 0, "%02d:^4%s", pMachine->dwID,
                                pMachine->szName);
            if (pManager->nState)
            {
                Gdi_TextOutColoredf(m_hMemDC, x + 40, yText, 0,
                                    "cpu(^2%%^0) : ^4%d^0 - %d - %d - %d", pStatus->adw[0],
                                    pStatus->adw[1], pStatus->adw[2], pStatus->adw[3]);
                Gdi_TextOutColoredf(m_hMemDC, x + 40, yRow + 24, 0,
                                    "mem(^2mb^0) : ^4%03d^0 - %03d - %03d - %03d",
                                    pStatus->adw[4] / 0x100000, pStatus->adw[5] / 0x100000,
                                    pStatus->adw[6] / 0x100000, pStatus->adw[7] / 0x100000);
            }
            else
            {
                SetBkMode(m_hMemDC, OPAQUE);
                SetBkColor(m_hMemDC, RGB(128, 128, 0));
                SetTextColor(m_hMemDC, RGB(255, 255, 255));
                Gdi_TextOutColoredf(m_hMemDC, x + 40, yText, 0, "MachineMgr offline");
            }
        }
        else
        {
            DrawIconEx(m_hMemDC, x + 5, yRow, m_ahStateIcon[0], 32, 32, 0, NULL, DI_NORMAL);
            Gdi_TextOutColoredf(m_hMemDC, x + 40, yRow, 0, "^2Illegal machine");
            SetBkMode(m_hMemDC, OPAQUE);
            SetBkColor(m_hMemDC, RGB(255, 0, 0));
            SetTextColor(m_hMemDC, RGB(255, 255, 255));
            Gdi_TextOutColoredf(m_hMemDC, x + 40, yText, 0, " -> %s", pMachine->szName);
        }
        SetBkMode(m_hMemDC, TRANSPARENT);
        SetTextColor(m_hMemDC, RGB(0, 0, 0));
        Gdi_DrawLine(m_hMemDC, 1, x + 5, yLine, pFigure->rc.right - m_ptScroll.x - 5, yLine,
                     RGB(128, 128, 170), PS_DOT);
        yText += ARCH_ROW_HEIGHT;
        yRow += ARCH_ROW_HEIGHT;
        yLine += ARCH_ROW_HEIGHT;
    }
}

// 0x10005AC0: the topmost visible figure (in creation order, from the last) at the point.
ARCH_FIGURE* CArchitectureView::HitTest(POINT pt)
{
    pt.x += m_ptScroll.x;
    pt.y += m_ptScroll.y;
    for (ArchFigureList::reverse_iterator it = m_listFigure.rbegin(); it != m_listFigure.rend();
         ++it)
    {
        ARCH_FIGURE* pFigure = *it;
        if (pFigure->bVisible && PtInRect(&pFigure->rc, pt))
            return pFigure;
    }
    return NULL;
}

// 0x10005B60
LRESULT CArchitectureView::OnLButtonDown(WPARAM /*wParam*/, LPARAM lParam)
{
    int x = LOWORD(lParam);
    int y = HIWORD(lParam);
    POINT pt = { x, y };
    ARCH_FIGURE* pFigure = HitTest(pt);
    m_pSelected = pFigure;
    m_ptLast.x = x;
    m_ptLast.y = y;
    if (pFigure)
    {
        BringToFront(pFigure);
        if (!HitTestExpandButton(m_pSelected, x, y))
        {
            SetCapture(m_hWnd);
            m_ptLast.x = x;
            m_ptLast.y = y;
            m_bDragging = TRUE;
        }
        Redraw(RDW_INVALIDATE);
        return 0;
    }
    m_bScrolling = TRUE;
    SetCapture(m_hWnd);
    m_hCursor = LoadCursorA(NULL, IDC_HAND);
    SetCursor(m_hCursor);
    return 0;
}

// 0x10005C20
LRESULT CArchitectureView::OnMouseMove(WPARAM wParam, LPARAM lParam)
{
    if (!(wParam & MK_LBUTTON))
        return 0;
    int x = (short)LOWORD(lParam);
    int y = (short)HIWORD(lParam);
    int dx = x - m_ptLast.x;
    int dy = y - m_ptLast.y;
    if (m_pSelected && m_bDragging)
    {
        m_pSelected->rc.left += dx;
        m_pSelected->rc.top += dy;
        m_pSelected->rc.right += dx;
        m_pSelected->rc.bottom += dy;
    }
    else if (m_bScrolling)
    {
        m_ptScroll.x -= dx;
        m_ptScroll.y -= dy;
    }
    else
    {
        return 0;
    }
    Redraw(RDW_INVALIDATE);
    m_ptLast.y = y;
    m_ptLast.x = x;
    return 0;
}

// 0x10005CD0
LRESULT CArchitectureView::OnLButtonUp(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    m_hCursor = LoadCursorA(NULL, IDC_ARROW);
    m_pSelected = NULL;
    m_bDragging = FALSE;
    m_bScrolling = FALSE;
    ReleaseCapture();
    Redraw(RDW_INVALIDATE);
    SetCursor(m_hCursor);
    return 0;
}

// 0x10005D30
void CArchitectureView::ToggleExpand(ARCH_FIGURE* pFigure)
{
    if (!pFigure->bExpanded)
        pFigure->bExpanded = TRUE;
    else if (pFigure->bExpanded == TRUE)
        pFigure->bExpanded = FALSE;
    pFigure->rc.right = pFigure->rc.left + pFigure->aSize[pFigure->bExpanded].cx;
    pFigure->rc.bottom = pFigure->rc.top + pFigure->aSize[pFigure->bExpanded].cy;
    Redraw(RDW_INVALIDATE);
}

// 0x10005D70: the expanded size, one row per body (machine).
void CArchitectureView::UpdateFigureSize(ARCH_FIGURE* pFigure)
{
    // The original asks for the body list and does not use it.
    g_pSMArch->GetServerBodyList();
    int nRows = 0;
    if (pFigure->nKind == SC_FIGURE_DIVISION || pFigure->nKind == SC_FIGURE_SHARD)
        nRows = (int)pFigure->listBody.size();
    else if (pFigure->nKind == SC_FIGURE_MACHINE)
        nRows = (int)pFigure->listMachine.size();
    pFigure->aSize[1].cx = pFigure->aSize[0].cx;
    pFigure->aSize[1].cy = ARCH_ROW_HEIGHT * nRows + pFigure->aSize[0].cy;
}

// 0x10005DC0: a click on the expand button of the figure toggles the selected figure.
bool CArchitectureView::HitTestExpandButton(ARCH_FIGURE* pFigure, int x, int y)
{
    int nLeft = pFigure->rc.left - m_ptScroll.x;
    int nTop = pFigure->rc.top - m_ptScroll.y;
    int nWidth = pFigure->rc.right - pFigure->rc.left;
    if (x < nWidth + nLeft - 16 || x >= nLeft + nWidth || y < nTop + 6 || y >= nTop + 22)
        return false;
    ToggleExpand(m_pSelected);
    return true;
}

// 0x10005E20
void CArchitectureView::OnFacultyAck(WORD wBodyID, DWORD dwResponseTime)
{
    SM_SERVER_FACULTY* pFaculty = g_pSMArch->GetServerFaculty(wBodyID);
    if (!pFaculty)
    {
        SMLog(SM_LOG_FATAL, "unknown server faculty info: ^4%d", wBodyID);
        return;
    }
    pFaculty->dwResponseTime = dwResponseTime;
    if (pFaculty->wPending > 0)
        --pFaculty->wPending;
    Redraw(RDW_INVALIDATE);
}

// 0x10005E70
LRESULT CArchitectureView::OnRButtonDown(WPARAM /*wParam*/, LPARAM lParam)
{
    POINT ptCursor;
    GetCursorPos(&ptCursor);
    RECT rc;
    GetClientRect(&rc);
    POINT pt = { LOWORD(lParam), HIWORD(lParam) };
    ARCH_FIGURE* pFigure = HitTest(pt);
    if (pFigure)
    {
        m_pSelected = pFigure;
        Redraw(RDW_INVALIDATE);
        CWin32Control_PopupMenu menu;
        (this->*m_apfnBuildMenu[pFigure->nKind])(&menu, pFigure);
        int nCommand = menu.TrackAtCursor(m_hWnd);
        if (nCommand)
            (this->*m_apfnOnCommand[pFigure->nKind])(nCommand, pFigure);
        m_pSelected = NULL;
        Redraw(RDW_INVALIDATE);
        return 0;
    }

    HMENU hMenu = CreatePopupMenu();
    AppendMenuA(hMenu, MF_STRING, ARCH_CMD_RESET_SCROLL, "ResetScroll");
    AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hMenu, MF_STRING, ARCH_CMD_REARRANGE, "RearrangeFigure");
    AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
    if (m_AlarmWindow.m_bNoMoreAlarm)
        AppendMenuA(hMenu, MF_STRING, ARCH_CMD_REACTIVATE_ALARM, "Reactivate Alarm");
    else
        AppendMenuA(hMenu, MF_STRING, ARCH_CMD_DEACTIVATE_ALARM, "Deactivate Alarm");
    if (g_pSMArch->HasPermission("Service_Start_Stop") == true)
    {
        AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
        AppendMenuA(hMenu, MF_STRING, ARCH_CMD_START_ALL_SERVICE, "Start All Service");
    }
    if (g_pSMArch->HasPermission("Change Shard ServiceType"))
    {
        AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
        AppendMenuA(hMenu, MF_STRING, ARCH_CMD_SHARDS_OPERATING,
                    "Change Shard Service -> Operating");
        AppendMenuA(hMenu, MF_STRING, ARCH_CMD_SHARDS_EXAMINE, "Change Shard Service -> Examine");
    }
    if (g_pSMArch->HasPermission("ServerProcess_All"))
    {
        AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
        AppendMenuA(hMenu, MF_STRING, ARCH_CMD_LAUNCH_ALL, "Launch All Server");
        AppendMenuA(hMenu, MF_STRING, ARCH_CMD_SHUTDOWN_ALL, "Shutdown All Server");
    }
    AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hMenu, MF_STRING, ARCH_CMD_REGISTER_SUSPECTED, "Register Suspected User");
    AppendMenuA(hMenu, MF_STRING, ARCH_CMD_UNREGISTER_SUSPECTED, "Unregister Suspected User");
    // The hidden figures, the figure pointer as the command.
    bool bSeparator = false;
    char szItem[MAX_PATH];
    for (ArchFigureList::iterator it = m_listFigure.begin(); it != m_listFigure.end(); ++it)
    {
        ARCH_FIGURE* pHidden = *it;
        if (!pHidden || pHidden->bVisible)
            continue;
        if (!bSeparator)
        {
            AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
            bSeparator = true;
        }
        sprintf_s(szItem, sizeof(szItem), "Show : %s", pHidden->strName.c_str());
        AppendMenuA(hMenu, MF_STRING, (UINT_PTR)pHidden, szItem);
    }
    int nCommand = TrackPopupMenu(hMenu, TPM_RETURNCMD, ptCursor.x, ptCursor.y, 0, m_hWnd,
                                  NULL);
    DestroyMenu(hMenu);
    switch (nCommand)
    {
    case ARCH_CMD_RESET_SCROLL:
        m_ptScroll.x = 0;
        m_ptScroll.y = 0;
        break;
    case ARCH_CMD_REARRANGE:
        RearrangeFigures();
        break;
    case ARCH_CMD_REACTIVATE_ALARM:
        m_AlarmWindow.m_bNoMoreAlarm = FALSE;
        break;
    case ARCH_CMD_DEACTIVATE_ALARM:
        m_AlarmWindow.m_bNoMoreAlarm = TRUE;
        break;
    case ARCH_CMD_LAUNCH_ALL:
        LaunchAllServers();
        break;
    case ARCH_CMD_SHUTDOWN_ALL:
        ShutdownAllServers();
        break;
    case ARCH_CMD_SHARDS_OPERATING:
        if (MessageBoxA(m_hWnd, "are you sure?", "warnning", MB_YESNO | MB_ICONQUESTION) ==
            IDYES)
            SetAllShardServiceType(SM_SHARD_SERVICE_OPERATING);
        break;
    case ARCH_CMD_SHARDS_EXAMINE:
        if (MessageBoxA(m_hWnd, "are you sure?", "warnning", MB_YESNO | MB_ICONQUESTION) ==
            IDYES)
            SetAllShardServiceType(SM_SHARD_SERVICE_EXAMINE);
        break;
    case ARCH_CMD_START_ALL_SERVICE:
        StartAllService();
        break;
    case 10:
    case 11:
    case 12:
        break;
    case ARCH_CMD_REGISTER_SUSPECTED:
        SuspectedUser(0, SC_SUSPECTED_USER_REGISTER);
        break;
    case ARCH_CMD_UNREGISTER_SUSPECTED:
        SuspectedUser(0, SC_SUSPECTED_USER_UNREGISTER);
        break;
    default:
        if (!nCommand)
            return 0;
        ((ARCH_FIGURE*)(UINT_PTR)nCommand)->bVisible = TRUE;
        break;
    }
    Redraw(RDW_INVALIDATE);
    return 0;
}

// 0x10006340
void CArchitectureView::BuildDivisionMenu(CWin32Control_PopupMenu* pMenu, ARCH_FIGURE* pFigure)
{
    pMenu->AppendItemF(MF_STRING, DIVISION_CMD_HIDE, "Hide Figure");
    pMenu->AppendSeparator();
    CWin32Control_PopupMenu* pLaunch =
        pMenu->AppendSubMenuF("Launch Processes [%d]", pFigure->listBody.size());
    CWin32Control_PopupMenu* pShutdown =
        pMenu->AppendSubMenuF("Shutdown Processes [%d]", pFigure->listBody.size());
    pLaunch->AppendItemF(MF_STRING, FIGURE_CMD_LAUNCH_ALL, "All");
    pLaunch->AppendSeparator();
    pShutdown->AppendItemF(MF_STRING, FIGURE_CMD_SHUTDOWN_ALL, "All");
    pShutdown->AppendSeparator();
    for (ServerBodyList::iterator it = pFigure->listBody.begin(); it != pFigure->listBody.end();
         ++it)
    {
        SERVER_BODY* pBody = *it;
        // Not the division's GlobalManager (the console's peer).
        if (pBody->wID == pBody->pDivision->wGlobalManagerID)
            continue;
        pLaunch->AppendItemF(MF_STRING, FIGURE_CMD_LAUNCH_BODY + pBody->wID, "[%d]%s",
                             pBody->wID, pBody->pModule->szName);
        pShutdown->AppendItemF(MF_STRING, FIGURE_CMD_SHUTDOWN_BODY + pBody->wID, "[%d]%s",
                               pBody->wID, pBody->pModule->szName);
    }
    pMenu->AppendSeparator();
    pMenu->AppendItemF(MF_STRING, FIGURE_CMD_START_SERVICE, "Start Service");
    pMenu->AppendItemF(MF_STRING, FIGURE_CMD_STOP_SERVICE, "Stop Service");
    pMenu->AppendSeparator();
    if (g_pSMArch->HasPermission("Refresh Franchise IP"))
        pMenu->AppendItemF(MF_STRING, DIVISION_CMD_REFRESH_FRANCHISE,
                           "Refresh Franchise IP Data (PC bang)");
    pMenu->AppendItemF(MF_STRING, DIVISION_CMD_REFRESH_ARTICLE, "Refresh Article");
}

// 0x100064F0
void CArchitectureView::BuildShardMenu(CWin32Control_PopupMenu* pMenu, ARCH_FIGURE* pFigure)
{
    pMenu->AppendItemF(MF_STRING, SHARD_CMD_HIDE, "Hide Figure");
    pMenu->AppendSeparator();
    CWin32Control_PopupMenu* pLaunch =
        pMenu->AppendSubMenuF("Launch Processes [%d]", pFigure->listBody.size());
    pLaunch->AppendItemF(MF_STRING, FIGURE_CMD_LAUNCH_ALL, "All");
    if (g_pSMSetting->bApplyAutoStartService == 1)
        pLaunch->AppendItemF(MF_STRING, SHARD_CMD_LAUNCH_ALL_AUTOSTART,
                             "All - AutoStart Process");
    pLaunch->AppendSeparator();
    CWin32Control_PopupMenu* pShutdown =
        pMenu->AppendSubMenuF("Shutdown Processes [%d]", pFigure->listBody.size());
    pShutdown->AppendItemF(MF_STRING, FIGURE_CMD_SHUTDOWN_ALL, "All");
    pShutdown->AppendSeparator();
    for (ServerBodyList::iterator it = pFigure->listBody.begin(); it != pFigure->listBody.end();
         ++it)
    {
        SERVER_BODY* pBody = *it;
        pShutdown->AppendItemF(MF_STRING, FIGURE_CMD_SHUTDOWN_BODY + pBody->wID, "[%d]%s",
                               pBody->wID, pBody->pModule->szName);
        pLaunch->AppendItemF(MF_STRING, FIGURE_CMD_LAUNCH_BODY + pBody->wID, "[%d]%s",
                             pBody->wID, pBody->pModule->szName);
    }
    pMenu->AppendSeparator();
    pMenu->AppendItemF(MF_STRING, FIGURE_CMD_START_SERVICE, "Start Service");
    pMenu->AppendItemF(MF_STRING, FIGURE_CMD_STOP_SERVICE, "Stop Service");
    pMenu->AppendSeparator();
    if (pFigure->bAlarmEnabled)
        pMenu->AppendItemF(MF_STRING, SHARD_CMD_DISABLE_ALARM, "Disable Alarm");
    else
        pMenu->AppendItemF(MF_STRING, SHARD_CMD_ENABLE_ALARM, "Enable Alarm");
    if (g_pSMArch->HasPermission("Change Shard Data"))
    {
        pMenu->AppendSeparator();
        pMenu->AppendItemF(MF_STRING, SHARD_CMD_CHANGE_NAME, "Change Name");
        pMenu->AppendItemF(MF_STRING, SHARD_CMD_CHANGE_MAX_USER, "Change MaxUser");
    }
    if (g_pSMArch->HasPermission("Change Shard ServiceType"))
    {
        pMenu->AppendSeparator();
        BYTE byType = g_pSMArch->GetShardServiceType(pFigure->pShard->wID);
        pMenu->AppendItemF(byType != SM_SHARD_SERVICE_OPERATING ? MF_STRING : MF_CHECKED,
                           SHARD_CMD_SERVICE_OPERATING, "Change Service Type -> Operating");
        pMenu->AppendItemF(byType != SM_SHARD_SERVICE_EXAMINE ? MF_STRING : MF_CHECKED,
                           SHARD_CMD_SERVICE_EXAMINE, "Change Service Type -> Examine");
        pMenu->AppendItemF(byType != SM_SHARD_SERVICE_HIDDEN ? MF_STRING : MF_CHECKED,
                           SHARD_CMD_SERVICE_HIDDEN, "Change Service Type -> Hidden");
    }
    pMenu->AppendSeparator();
    pMenu->AppendItemF(MF_STRING, SHARD_CMD_SHOW_SUSPECTED, "Show Suspected User");
}

// 0x10006790
void CArchitectureView::BuildMachineMenu(CWin32Control_PopupMenu* pMenu,
                                         ARCH_FIGURE* /*pFigure*/)
{
    pMenu->AppendItemF(MF_STRING, MACHINE_CMD_HIDE, "Hide Figure");
}

// 0x100067B0
void CArchitectureView::OnDivisionCommand(int nCommand, ARCH_FIGURE* pFigure)
{
    switch (nCommand)
    {
    case FIGURE_CMD_LAUNCH_ALL:
        if (!g_pSMArch->HasPermission("ServerProcess_Launch_Shutdown"))
        {
            SMLog(SM_LOG_WARNING, "permission denied");
            return;
        }
        if (MessageBoxA(m_hWnd, "Launch Server Process\n\nare you sure?", "warnning",
                        MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;
        for (ServerBodyList::iterator it = pFigure->listBody.begin();
             it != pFigure->listBody.end(); ++it)
            LaunchServer(*it);
        return;
    case FIGURE_CMD_SHUTDOWN_ALL:
        if (!g_pSMArch->HasPermission("ServerProcess_Launch_Shutdown"))
        {
            SMLog(SM_LOG_WARNING, "permission denied");
            return;
        }
        if (MessageBoxA(m_hWnd, "Shutdown Server Process\n\nare you sure?", "warnning",
                        MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;
        for (ServerBodyList::iterator it = pFigure->listBody.begin();
             it != pFigure->listBody.end(); ++it)
            ShutdownServer(*it, FALSE);
        return;
    case FIGURE_CMD_START_SERVICE:
        OperateService(pFigure, TRUE, FALSE);
        return;
    case FIGURE_CMD_STOP_SERVICE:
        OperateService(pFigure, FALSE, FALSE);
        return;
    case DIVISION_CMD_REFRESH_ARTICLE:
        g_pSMNet->SendMsg(g_pSMNet->AllocMsg(SC_OP_REFRESH_ARTICLE_REQ));
        return;
    case DIVISION_CMD_HIDE:
        pFigure->bVisible = FALSE;
        Redraw(RDW_INVALIDATE);
        return;
    case DIVISION_CMD_REFRESH_FRANCHISE:
        g_pSMNet->SendMsg(g_pSMNet->AllocMsg(SC_OP_REFRESH_FRANCHISE_IP_REQ));
        return;
    }
    if (nCommand < FIGURE_CMD_LAUNCH_BODY)
        return;
    if (!g_pSMArch->HasPermission("ServerProcess_Launch_Shutdown"))
    {
        SMLog(SM_LOG_WARNING, "permission denied");
        return;
    }
    SERVER_BODY* pBody = g_pSMArch->FindServerBody((WORD)nCommand);
    if (!pBody)
    {
        SMLog(SM_LOG_WARNING, "invalid server id");
        return;
    }
    if (nCommand >= FIGURE_CMD_SHUTDOWN_BODY)
    {
        if (MessageBoxA(m_hWnd, "Shutdown Server Process\n\nare you sure?", "warnning",
                        MB_YESNO | MB_ICONQUESTION) == IDYES)
            ShutdownServer(pBody, FALSE);
    }
    else
    {
        if (MessageBoxA(m_hWnd, "Launch Server Process\n\nare you sure?", "warnning",
                        MB_YESNO | MB_ICONQUESTION) == IDYES)
            LaunchServer(pBody);
    }
}

// 0x10006A60
void CArchitectureView::OnShardCommand(int nCommand, ARCH_FIGURE* pFigure)
{
    CERT_SHARD* pShard = pFigure->pShard;
    switch (nCommand)
    {
    case SHARD_CMD_LAUNCH_ALL_AUTOSTART:
        LaunchShard(pFigure);
        if (g_pSMSetting->bApplyAutoStartService == 1)
            pFigure->nAutoStart = 1;
        return;
    case FIGURE_CMD_LAUNCH_ALL:
        LaunchShard(pFigure);
        return;
    case FIGURE_CMD_SHUTDOWN_ALL:
    {
        if (!g_pSMArch->HasPermission("ServerProcess_Launch_Shutdown"))
        {
            SMLog(SM_LOG_WARNING, "permission denied");
            return;
        }
        if (MessageBoxA(m_hWnd, "Shutdown Server Process\n\nare you sure?", "warnning",
                        MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;
        // The agent servers first, then the others but the game servers.
        int nCount = 0;
        for (int nPass = 0; nPass < 2; ++nPass)
        {
            for (ServerBodyList::iterator it = pFigure->listBody.begin();
                 it != pFigure->listBody.end(); ++it)
            {
                SERVER_BODY* pBody = *it;
                if (pBody->nState == SC_BODY_STATE_OFFLINE ||
                    pBody->nState == SC_BODY_STATE_CLOSED)
                    continue;
                if (nPass == 0)
                {
                    if (pBody->pModule != g_pSMArch->FindModuleByName("AgentServer"))
                        continue;
                }
                else if (nPass == 1)
                {
                    if (pBody->pModule == g_pSMArch->FindModuleByName("AgentServer"))
                        continue;
                }
                if (!IsSameNameNoCase(pBody->pModule->szName, s_szGameServer))
                    ShutdownServer(pBody, FALSE);
                ++nCount;
            }
            if (nCount > 0 && nPass == 0)
            {
                SMLog(SM_LOG_NOTIFY,
                      "wait ^44^0 seconds for shard servers save user data safely.. ");
                PumpMessagesUntil(GetTickCount(), ARCH_WAIT_AGENT_SHUTDOWN);
            }
        }
        // The game servers save their users, then they are shut down.
        DWORD dwStart = GetTickCount();
        BOOL bGameServer = FALSE;
        for (ServerBodyList::iterator it = pFigure->listBody.begin();
             it != pFigure->listBody.end(); ++it)
        {
            SERVER_BODY* pBody = *it;
            if (IsSameNameNoCase(pBody->pModule->szName, s_szGameServer))
            {
                ShutdownServer(pBody, TRUE);
                bGameServer = TRUE;
            }
        }
        if (!bGameServer)
            return;
        PumpMessagesUntil(dwStart, ARCH_WAIT_GAME_SERVER_SAVE);
        for (ServerBodyList::iterator it = pFigure->listBody.begin();
             it != pFigure->listBody.end(); ++it)
        {
            SERVER_BODY* pBody = *it;
            if (IsSameNameNoCase(pBody->pModule->szName, s_szGameServer))
            {
                UnlockControl(pBody->wID);
                ShutdownServer(pBody, FALSE);
            }
        }
        return;
    }
    case FIGURE_CMD_START_SERVICE:
        OperateService(pFigure, TRUE, FALSE);
        return;
    case FIGURE_CMD_STOP_SERVICE:
        OperateService(pFigure, FALSE, FALSE);
        return;
    case SHARD_CMD_HIDE:
        pFigure->bVisible = FALSE;
        Redraw(RDW_INVALIDATE);
        return;
    case SHARD_CMD_DISABLE_ALARM:
        pFigure->bAlarmEnabled = FALSE;
        return;
    case SHARD_CMD_ENABLE_ALARM:
        pFigure->bAlarmEnabled = TRUE;
        return;
    case SHARD_CMD_CHANGE_NAME:
    {
        CChangeShardDataWindow dlg(SC_CHANGE_SHARD_NAME, pShard, m_hInstance, m_hWnd);
        if (dlg.DoModal() != IDOK)
            return;
        if (dlg.m_strName.size() > SC_SHARD_NAME_MAX)
        {
            MessageBoxA(m_hWnd, "max shard name is 16 byte", "error", MB_ICONHAND);
            return;
        }
        CMsg* pMsg = g_pSMNet->AllocMsg(SC_OP_CHANGE_SHARD_DATA_REQ);
        BYTE byChange = SC_CHANGE_SHARD_NAME;
        *pMsg << pShard->wID;
        *pMsg << byChange;
        *pMsg << dlg.m_strName;
        g_pSMNet->SendMsg(pMsg);
        return;
    }
    case SHARD_CMD_CHANGE_MAX_USER:
    {
        CChangeShardDataWindow dlg(SC_CHANGE_SHARD_MAX_USER, pShard, m_hInstance, m_hWnd);
        if (dlg.DoModal() != IDOK)
            return;
        CMsg* pMsg = g_pSMNet->AllocMsg(SC_OP_CHANGE_SHARD_DATA_REQ);
        BYTE byChange = SC_CHANGE_SHARD_MAX_USER;
        *pMsg << pShard->wID;
        *pMsg << byChange;
        *pMsg << dlg.m_wMaxUser;
        g_pSMNet->SendMsg(pMsg);
        return;
    }
    case SHARD_CMD_SERVICE_OPERATING:
    case SHARD_CMD_SERVICE_EXAMINE:
    case SHARD_CMD_SERVICE_HIDDEN:
    {
        if (MessageBoxA(m_hWnd, "are you sure?", "warnning", MB_YESNO | MB_ICONQUESTION) !=
            IDYES)
            return;
        CMsg* pMsg = g_pSMNet->AllocMsg(SC_OP_SET_SHARD_SERVICE_REQ);
        BYTE byType = (BYTE)(nCommand - SHARD_CMD_SERVICE_OPERATING);
        *pMsg << pShard->wID;
        *pMsg << byType;
        g_pSMNet->SendMsg(pMsg);
        return;
    }
    case SHARD_CMD_SHOW_SUSPECTED:
        SuspectedUser(pShard->wManagerID, SC_SUSPECTED_USER_SHOW);
        return;
    }
    if (nCommand < FIGURE_CMD_LAUNCH_BODY)
        return;
    if (nCommand >= FIGURE_CMD_SHUTDOWN_BODY)
    {
        if (!g_pSMArch->HasPermission("ServerProcess_Launch_Shutdown"))
        {
            SMLog(SM_LOG_WARNING, "permission denied");
            return;
        }
        SERVER_BODY* pBody = g_pSMArch->FindServerBody((WORD)nCommand);
        if (!pBody)
        {
            SMLog(SM_LOG_WARNING, "invalid server id");
            return;
        }
        if (MessageBoxA(m_hWnd, "Shutdown Server Process\n\nare you sure?", "warnning",
                        MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;
        // A game server saves its users first.
        DWORD dwStart = GetTickCount();
        if (IsSameNameNoCase(pBody->pModule->szName, s_szGameServer))
        {
            ShutdownServer(pBody, TRUE);
            PumpMessagesUntil(dwStart, ARCH_WAIT_GAME_SERVER_SAVE);
            UnlockControl(pBody->wID);
        }
        ShutdownServer(pBody, FALSE);
        return;
    }
    if (!g_pSMArch->HasPermission("ServerProcess_Launch_Shutdown"))
    {
        SMLog(SM_LOG_WARNING, "permission denied");
        return;
    }
    SERVER_BODY* pBody = g_pSMArch->FindServerBody((WORD)nCommand);
    if (!pBody)
    {
        SMLog(SM_LOG_WARNING, "invalid server id");
        return;
    }
    if (MessageBoxA(m_hWnd, "Launch Server Process\n\nare you sure?", "warnning",
                    MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    pFigure->nAutoStart = 1;
    LaunchServer(pBody);
}

// 0x100074F0
void CArchitectureView::OnMachineCommand(int nCommand, ARCH_FIGURE* pFigure)
{
    if (nCommand == MACHINE_CMD_HIDE)
    {
        pFigure->bVisible = FALSE;
        Redraw(RDW_INVALIDATE);
    }
}

// 0x100073B0: launches every body of the shard; the game servers only once the shard
// manager is up (or with it: they are launched when it reaches standby).
void CArchitectureView::LaunchShard(ARCH_FIGURE* pFigure)
{
    if (!pFigure)
        return;
    CERT_SHARD* pShard = pFigure->pShard;
    if (!pShard)
        return;
    if (!g_pSMArch->HasPermission("ServerProcess_Launch_Shutdown"))
    {
        SMLog(SM_LOG_WARNING, "permission denied");
        return;
    }
    if (MessageBoxA(m_hWnd, "Launch Server Process\n\nare you sure?", "warnning",
                    MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    for (ServerBodyList::iterator it = pFigure->listBody.begin(); it != pFigure->listBody.end();
         ++it)
    {
        SERVER_BODY* pBody = *it;
        if (!pBody)
        {
            SMLog(SM_LOG_WARNING, "Invalid server id");
            return;
        }
        SERVER_BODY* pManager = g_pSMArch->FindServerBody(pShard->wManagerID);
        if (!pManager)
            return;
        if ((pManager->nState >= SC_BODY_STATE_STANDBY ||
             !IsGameServerModule(pBody->pModule->szName)) &&
            LaunchServer(pBody) == 1 && pBody->wID == pManager->wID)
            m_mapPendingLaunch.insert(std::make_pair(pBody->wID, pFigure));
    }
}

// 0x10007510: the body belongs to the figure (the division's bodies outside the shards, the
// shard's bodies); never the MachineManagers and the certification servers.
void CArchitectureView::AddBodyToFigure(ARCH_FIGURE* pFigure, SERVER_BODY* pBody)
{
    if (pFigure->nKind == SC_FIGURE_MACHINE ||
        pBody->pModule == g_pSMArch->FindModuleByName("MachineManager") ||
        pBody->pModule == g_pSMArch->FindModuleByName("Certification"))
        return;
    if (pFigure->nKind == SC_FIGURE_DIVISION)
    {
        if (pFigure->pDivision != pBody->pDivision || pBody->pShard)
            return;
    }
    else if (pFigure->nKind == SC_FIGURE_SHARD)
    {
        if (pFigure->pShard != pBody->pShard)
            return;
    }
    else
    {
        return;
    }
    pFigure->listBody.push_back(pBody);
}

// 0x10007580
LRESULT CArchitectureView::OnTimer(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    for (std::map<WORD, ARCH_CONTROL_LOCK>::iterator it = m_mapControlLock.begin();
         it != m_mapControlLock.end();)
    {
        if (GetTickCount() - it->second.dwStartTick > it->second.dwTimeout)
            m_mapControlLock.erase(it++);
        else
            ++it;
    }
    Redraw(RDW_INVALIDATE);

    for (ArchFigureList::iterator it = m_listFigure.begin(); it != m_listFigure.end(); ++it)
    {
        ARCH_FIGURE* pFigure = *it;
        if (!pFigure->bAlarmEnabled)
            continue;
        for (ServerBodyList::iterator itBody = pFigure->listBody.begin();
             itBody != pFigure->listBody.end(); ++itBody)
        {
            SERVER_BODY* pBody = *itBody;
            if (pBody->pModule == g_pSMArch->FindModuleByName("Certification") ||
                pBody->pModule == g_pSMArch->FindModuleByName("GlobalManager") ||
                pBody->pModule == g_pSMArch->FindModuleByName("MachineManager"))
                continue;
            SM_SERVER_FACULTY* pFaculty = g_pSMArch->GetServerFaculty(pBody->wID);
            // Not for hidden or excepted shards.
            if (pBody->pShard &&
                g_pSMArch->GetShardServiceType(pBody->pShard->wID) == SM_SHARD_SERVICE_HIDDEN)
                continue;
            if (pBody->pShard && IsExceptedShard(pBody->pShard->szName) == TRUE)
                continue;
            if (pBody->nState == SC_BODY_STATE_STANDBY ||
                pBody->nState == SC_BODY_STATE_OPERATING)
            {
                if (pFaculty->wPending > ARCH_MAX_PENDING_PINGS)
                    m_AlarmWindow.Alarm(pBody->wID, TRUE, "does not response");
            }
            else if (pBody->nState == SC_BODY_STATE_OFFLINE)
            {
                m_AlarmWindow.Alarm(pBody->wID, TRUE, "process is blind");
            }
        }
    }
    return 0;
}

// 0x100077E0
bool CArchitectureView::IsControlLocked(WORD wBodyID)
{
    return m_mapControlLock.find(wBodyID) != m_mapControlLock.end();
}

// 0x10007820: percentage of the lock time that has passed, 0 when not locked.
BYTE CArchitectureView::GetControlLockProgress(WORD wBodyID)
{
    std::map<WORD, ARCH_CONTROL_LOCK>::iterator it = m_mapControlLock.find(wBodyID);
    if (it == m_mapControlLock.end())
        return 0;
    return (BYTE)(100 * (GetTickCount() - it->second.dwStartTick) / it->second.dwTimeout);
}

// 0x10007890
void CArchitectureView::UnlockControl(WORD wBodyID)
{
    std::map<WORD, ARCH_CONTROL_LOCK>::iterator it = m_mapControlLock.find(wBodyID);
    if (it != m_mapControlLock.end())
        m_mapControlLock.erase(it);
}

// 0x100078E0
void CArchitectureView::LockControl(WORD wBodyID, DWORD dwTimeout)
{
    std::map<WORD, ARCH_CONTROL_LOCK>::iterator it = m_mapControlLock.find(wBodyID);
    if (it == m_mapControlLock.end())
    {
        ARCH_CONTROL_LOCK lock;
        lock.dwStartTick = GetTickCount();
        lock.dwTimeout = dwTimeout;
        m_mapControlLock.insert(std::make_pair(wBodyID, lock));
        return;
    }
    DWORD dwNow = GetTickCount();
    it->second.dwTimeout = dwTimeout;
    it->second.dwStartTick = dwNow;
}

// 0x10007970: every figure back at its home position, shown; no scroll.
void CArchitectureView::RearrangeFigures()
{
    for (ArchFigureList::iterator it = m_listFigure.begin(); it != m_listFigure.end(); ++it)
    {
        ARCH_FIGURE* pFigure = *it;
        if (!pFigure)
            continue;
        int nWidth = pFigure->rc.right - pFigure->rc.left;
        int nHeight = pFigure->rc.bottom - pFigure->rc.top;
        pFigure->rc.left = pFigure->ptHome.x;
        pFigure->rc.top = pFigure->ptHome.y;
        pFigure->rc.bottom = nHeight + pFigure->ptHome.y;
        pFigure->rc.right = nWidth + pFigure->ptHome.x;
        pFigure->bVisible = TRUE;
    }
    m_ptScroll.x = 0;
    m_ptScroll.y = 0;
    Redraw(RDW_INVALIDATE);
}

// 0x10007A30: <console folder>\SMC_ServerControl.cfg: version 2, the figure count, per figure
// {expanded, rectangle, visible, alarm enabled} and the scroll position.
void CArchitectureView::SaveLayout()
{
    char szPath[MAX_PATH];
    sprintf_s(szPath, sizeof(szPath), "%s\\SMC_ServerControl.cfg", g_pSMSetting->szCurrentDir);
    FILE* fp;
    if (fopen_s(&fp, szPath, "wb"))
        return;
    int nVersion = ARCH_LAYOUT_VERSION;
    fwrite(&nVersion, 4, 1, fp);
    int nCount = (int)m_listFigure.size();
    fwrite(&nCount, 4, 1, fp);
    for (ArchFigureList::iterator it = m_listFigure.begin(); it != m_listFigure.end(); ++it)
    {
        ARCH_FIGURE* pFigure = *it;
        fwrite(&pFigure->bExpanded, 4, 1, fp);
        fwrite(&pFigure->rc, sizeof(RECT), 1, fp);
        fwrite(&pFigure->bVisible, 4, 1, fp);
        fwrite(&pFigure->bAlarmEnabled, 4, 1, fp);
    }
    fwrite(&m_ptScroll, sizeof(POINT), 1, fp);
    fclose(fp);
}

// 0x10007B90: the saved layout when it has the version and the figure count of now.
void CArchitectureView::LoadLayout()
{
    char szPath[MAX_PATH];
    sprintf_s(szPath, sizeof(szPath), "%s\\SMC_ServerControl.cfg", g_pSMSetting->szCurrentDir);
    FILE* fp;
    if (fopen_s(&fp, szPath, "rb"))
        return;
    int nVersion;
    int nCount;
    fread(&nVersion, 4, 1, fp);
    if (nVersion != ARCH_LAYOUT_VERSION ||
        (fread(&nCount, 4, 1, fp), nCount != (int)m_listFigure.size()))
    {
        SMLog(SM_LOG_WARNING, "ServerControl.cfg is old");
        fclose(fp);
        return;
    }
    for (ArchFigureList::iterator it = m_listFigure.begin(); it != m_listFigure.end(); ++it)
    {
        ARCH_FIGURE* pFigure = *it;
        fread(&pFigure->bExpanded, 4, 1, fp);
        fread(&pFigure->rc, sizeof(RECT), 1, fp);
        fread(&pFigure->bVisible, 4, 1, fp);
        fread(&pFigure->bAlarmEnabled, 4, 1, fp);
    }
    fread(&m_ptScroll, sizeof(POINT), 1, fp);
    fclose(fp);
}

// 0x10007D40: drawn last.
void CArchitectureView::BringToFront(ARCH_FIGURE* pFigure)
{
    for (ArchFigureList::iterator it = m_listDrawOrder.begin(); it != m_listDrawOrder.end(); ++it)
    {
        if (*it == pFigure)
        {
            m_listDrawOrder.erase(it);
            break;
        }
    }
    m_listDrawOrder.push_back(pFigure);
}

// 0x10007DD0: 0x7006 for an offline body whose certification server is up and whose
// MachineManager runs. 1 when sent.
int CArchitectureView::LaunchServer(SERVER_BODY* pBody)
{
    if (!pBody)
        return 0;
    if (pBody->nState != SC_BODY_STATE_OFFLINE && pBody->nState != SC_BODY_STATE_CLOSED)
    {
        SMLog(SM_LOG_WARNING, "server is not offline : ^3%d:^4%s", pBody->wID,
              pBody->pModule->szName);
        if (g_pSMSetting->bApplyAutoStartService == 1)
            SMLog(SM_LOG_WARNING, "server will start soon : ^3%d:^4%s", pBody->wID,
                  pBody->pModule->szName);
        return 0;
    }
    SERVER_BODY* pCertifier = g_pSMArch->FindServerBody(pBody->wParentID);
    if (!pCertifier || pCertifier->nState == SC_BODY_STATE_OFFLINE ||
        pCertifier->nState == SC_BODY_STATE_CLOSED)
    {
        SMLog(SM_LOG_FATAL, "launch server failed : ^3%d:^4%s ^2certifier is not online",
              pBody->wID, pBody->pModule->szName);
        return 0;
    }
    SERVER_BODY* pManager = g_pSMArch->FindServerBody(pBody->pMachine->wMachineManagerID);
    if (!pManager)
    {
        SMLog(SM_LOG_FATAL,
              "launch server failed : ^3%d:^4%s ^0- ^2server installed in illegal machine",
              pBody->wID, pBody->pModule->szName);
        return 0;
    }
    if (pManager->nState != SC_BODY_STATE_OPERATING)
    {
        SMLog(SM_LOG_FATAL, "launch server failed : ^3%d:^4%s ^0- ^2machine manager is offline",
              pBody->wID, pBody->pModule->szName);
        return 0;
    }
    if (IsControlLocked(pBody->wID))
    {
        SMLog(SM_LOG_FATAL, "launch server failed : ^3%d:^4%s ^0- ^2control locked", pBody->wID,
              pBody->pModule->szName);
        return 0;
    }
    LockControl(pBody->wID, ARCH_LOCK_LAUNCH);
    CMsg* pMsg = g_pSMNet->AllocMsg(SC_OP_LAUNCH_REQ);
    *pMsg << pBody->wID;
    g_pSMNet->SendMsg(pMsg);
    return 1;
}

// 0x10007F70: 0x7007, or 0x7308 (bSaveUserData: a game server saves its users first, locked
// for a minute). The failures are logged with the texts of the launch.
void CArchitectureView::ShutdownServer(SERVER_BODY* pBody, BOOL bSaveUserData)
{
    if (pBody->nState == SC_BODY_STATE_OFFLINE || pBody->nState == SC_BODY_STATE_CLOSED)
    {
        SMLog(SM_LOG_WARNING, "server is already offline : ^3%d:^4%s", pBody->wID,
              pBody->pModule->szName);
        return;
    }
    if (pBody->pModule == g_pSMArch->FindModuleByName("Certification") ||
        pBody->pModule == g_pSMArch->FindModuleByName("GlobalManager") ||
        pBody->pModule == g_pSMArch->FindModuleByName("MachineManager"))
    {
        SMLog(SM_LOG_WARNING, "illegal server module : ^3%d:^4%s", pBody->wID,
              pBody->pModule->szName);
        return;
    }
    SERVER_BODY* pCertifier = g_pSMArch->FindServerBody(pBody->wParentID);
    if (!pCertifier || pCertifier->nState == SC_BODY_STATE_OFFLINE ||
        pCertifier->nState == SC_BODY_STATE_CLOSED)
    {
        SMLog(SM_LOG_FATAL, "launch server failed : ^3%d:^4%s ^2certifier is not online",
              pBody->wID, pBody->pModule->szName);
        return;
    }
    SERVER_BODY* pManager = g_pSMArch->FindServerBody(pBody->pMachine->wMachineManagerID);
    if (!pManager)
    {
        SMLog(SM_LOG_FATAL,
              "launch server failed : ^3%d:^4%s ^0- ^2server installed in illegal machine",
              pBody->wID, pBody->pModule->szName);
        return;
    }
    if (pManager->nState != SC_BODY_STATE_OPERATING)
    {
        SMLog(SM_LOG_FATAL, "launch server failed : ^3%d:^4%s ^0- ^2machine manager is offline",
              pBody->wID, pBody->pModule->szName);
        return;
    }
    if (IsControlLocked(pBody->wID))
    {
        SMLog(SM_LOG_FATAL, "launch server failed : ^3%d:^4%s ^0- ^2control locked", pBody->wID,
              pBody->pModule->szName);
        return;
    }
    CMsg* pMsg;
    if (bSaveUserData)
    {
        LockControl(pBody->wID, ARCH_LOCK_SHUTDOWN_SAVE);
        pMsg = g_pSMNet->AllocMsg(SC_OP_SHUTDOWN_SAVE_REQ);
    }
    else
    {
        LockControl(pBody->wID, ARCH_LOCK_SHUTDOWN);
        pMsg = g_pSMNet->AllocMsg(SC_OP_SHUTDOWN_REQ);
    }
    *pMsg << pBody->wID;
    g_pSMNet->SendMsg(pMsg);
}

// 0x10008160
static bool CompareBodyModule(SERVER_BODY* pBody1, SERVER_BODY* pBody2)
{
    return pBody1->byModuleID < pBody2->byModuleID;
}

// 0x10008180: the bodies by module ID (std::sort of a copy, not stable).
void CArchitectureView::SortFigureBodies(ARCH_FIGURE* pFigure)
{
    if (!pFigure->listBody.size())
        return;
    std::vector<SERVER_BODY*> vecBody;
    for (ServerBodyList::iterator it = pFigure->listBody.begin(); it != pFigure->listBody.end();
         ++it)
        vecBody.push_back(*it);
    pFigure->listBody.clear();
    std::sort(vecBody.begin(), vecBody.end(), CompareBodyModule);
    for (std::vector<SERVER_BODY*>::iterator it = vecBody.begin(); it != vecBody.end(); ++it)
        pFigure->listBody.push_back(*it);
}

// 0x10008380: the division's servers (not GlobalManager and FarmManager), then the agent
// servers, four seconds later the rest of the shards.
void CArchitectureView::ShutdownAllServers()
{
    if (MessageBoxA(m_hWnd, "shutdown all server process\n\nare you sure?", "warnning",
                    MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    for (ArchFigureList::iterator it = m_listFigure.begin(); it != m_listFigure.end(); ++it)
    {
        ARCH_FIGURE* pFigure = *it;
        if (pFigure->nKind != SC_FIGURE_DIVISION)
            continue;
        for (ServerBodyList::iterator itBody = pFigure->listBody.begin();
             itBody != pFigure->listBody.end(); ++itBody)
        {
            SERVER_BODY* pBody = *itBody;
            if (pBody->pModule != g_pSMArch->FindModuleByName("GlobalManager") &&
                pBody->pModule != g_pSMArch->FindModuleByName("FarmManager"))
                ShutdownServer(pBody, FALSE);
        }
    }
    for (ArchFigureList::iterator it = m_listFigure.begin(); it != m_listFigure.end(); ++it)
    {
        ARCH_FIGURE* pFigure = *it;
        if (pFigure->nKind != SC_FIGURE_SHARD)
            continue;
        for (ServerBodyList::iterator itBody = pFigure->listBody.begin();
             itBody != pFigure->listBody.end(); ++itBody)
        {
            SERVER_BODY* pBody = *itBody;
            if (pBody->pModule == g_pSMArch->FindModuleByName("AgentServer"))
                ShutdownServer(pBody, FALSE);
        }
    }
    PumpMessagesUntil(GetTickCount(), ARCH_WAIT_AGENT_SHUTDOWN);
    for (ArchFigureList::iterator it = m_listFigure.begin(); it != m_listFigure.end(); ++it)
    {
        ARCH_FIGURE* pFigure = *it;
        if (pFigure->nKind != SC_FIGURE_SHARD)
            continue;
        for (ServerBodyList::iterator itBody = pFigure->listBody.begin();
             itBody != pFigure->listBody.end(); ++itBody)
        {
            SERVER_BODY* pBody = *itBody;
            if (pBody->pModule != g_pSMArch->FindModuleByName("AgentServer"))
                ShutdownServer(pBody, FALSE);
        }
    }
}

// 0x10008660: every body of the division and shard figures but GlobalManager and FarmManager;
// a shard's game servers wait for its manager as in LaunchShard.
void CArchitectureView::LaunchAllServers()
{
    if (MessageBoxA(m_hWnd, "launch all server process\n\nare you sure?", "warnning",
                    MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    for (ArchFigureList::iterator it = m_listFigure.begin(); it != m_listFigure.end(); ++it)
    {
        ARCH_FIGURE* pFigure = *it;
        if ((unsigned int)pFigure->nKind > SC_FIGURE_SHARD)
            continue;
        for (ServerBodyList::iterator itBody = pFigure->listBody.begin();
             itBody != pFigure->listBody.end(); ++itBody)
        {
            SERVER_BODY* pBody = *itBody;
            if (pBody->pModule == g_pSMArch->FindModuleByName("GlobalManager") ||
                pBody->pModule == g_pSMArch->FindModuleByName("FarmManager"))
                continue;
            if (!pBody->pShard)
            {
                LaunchServer(pBody);
                continue;
            }
            SERVER_BODY* pManager = g_pSMArch->FindServerBody(pBody->pShard->wManagerID);
            if (!pManager)
                return;
            if ((pManager->nState >= SC_BODY_STATE_STANDBY ||
                 !IsGameServerModule(pBody->pModule->szName)) &&
                LaunchServer(pBody) == 1 && pBody->wID == pManager->wID)
                m_mapPendingLaunch.insert(std::make_pair(pBody->wID, pFigure));
        }
    }
}

// 0x10008840: 0x7011 for every shard that is not hidden.
void CArchitectureView::SetAllShardServiceType(BYTE byType)
{
    CertShardList* pShardList = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShardList->begin(); it != pShardList->end(); ++it)
    {
        CERT_SHARD* pShard = *it;
        if (g_pSMArch->GetShardServiceType(pShard->wID) == SM_SHARD_SERVICE_HIDDEN)
            continue;
        CMsg* pMsg = g_pSMNet->AllocMsg(SC_OP_SET_SHARD_SERVICE_REQ);
        *pMsg << pShard->wID;
        *pMsg << byType;
        g_pSMNet->SendMsg(pMsg);
    }
}

// 0x10008940: 0x7008 {1 start / 2 stop, body} for the standby bodies of the figure (of the
// division only the GatewayServers).
void CArchitectureView::OperateService(ARCH_FIGURE* pFigure, BOOL bStart, BOOL bNoConfirm)
{
    if (!pFigure)
        return;
    if (!g_pSMArch->HasPermission("Service_Start_Stop"))
    {
        SMLog(SM_LOG_WARNING, "permission denied");
        return;
    }
    if (!bNoConfirm)
    {
        std::string strText(bStart == TRUE ? "Start Service\n\nare you sure?"
                                            : "Stop Service\n\nare you sure?");
        if (MessageBoxA(m_hWnd, strText.c_str(), "warnning", MB_YESNO | MB_ICONQUESTION) !=
            IDYES)
            return;
    }
    for (ServerBodyList::iterator it = pFigure->listBody.begin(); it != pFigure->listBody.end();
         ++it)
    {
        SERVER_BODY* pBody = *it;
        if (!pBody)
            continue;
        if (pFigure->nKind == SC_FIGURE_DIVISION)
        {
            if (pBody->nState != SC_BODY_STATE_STANDBY ||
                pBody->pModule != g_pSMArch->FindModuleByName("GatewayServer"))
                continue;
        }
        else if (pFigure->nKind == SC_FIGURE_SHARD)
        {
            if (pBody->nState != SC_BODY_STATE_STANDBY)
                continue;
        }
        if (IsControlLocked(pBody->wID))
        {
            std::string strWhat(bStart == TRUE ? "start service failed" : "stop service failed");
            SMLog(SM_LOG_FATAL, "%s : ^3%d:^4%s ^0- ^2control locked", strWhat.c_str(),
                  pBody->wID, pBody->pModule->szName);
            continue;
        }
        LockControl(pBody->wID, ARCH_LOCK_SERVICE);
        CMsg* pMsg = g_pSMNet->AllocMsg(SC_OP_SERVICE_REQ);
        BYTE byOperation = bStart == TRUE ? 1 : 2;
        *pMsg << byOperation;
        *pMsg << pBody->wID;
        g_pSMNet->SendMsg(pMsg);
    }
}

// 0x10008BF0
void CArchitectureView::StartAllService()
{
    if (!g_pSMArch->HasPermission("Service_Start_Stop"))
    {
        SMLog(SM_LOG_WARNING, "permission denied");
        return;
    }
    std::string strText("Start All Service\n\nare you sure?");
    if (MessageBoxA(m_hWnd, strText.c_str(), "warnning", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    for (ArchFigureList::iterator it = m_listFigure.begin(); it != m_listFigure.end(); ++it)
    {
        if (*it)
            OperateService(*it, TRUE, TRUE);
    }
}

// 0x10008D70: once every body of the figure is up, starts its service (ApplyAutoStartService).
void CArchitectureView::AutoStartService(ARCH_FIGURE* pFigure)
{
    for (ServerBodyList::iterator it = pFigure->listBody.begin(); it != pFigure->listBody.end();
         ++it)
    {
        int nState = (*it)->nState;
        if (nState != SC_BODY_STATE_STANDBY && nState != SC_BODY_STATE_OPERATING)
            return;
    }
    OperateService(pFigure, TRUE, TRUE);
    pFigure->nAutoStart = 2;
}

// 0x10008DC0
BOOL CArchitectureView::LaunchPendingGameServers()
{
    for (std::map<WORD, ARCH_FIGURE*>::iterator it = m_mapPendingLaunch.begin();
         it != m_mapPendingLaunch.end();)
    {
        SERVER_BODY* pManager = g_pSMArch->FindServerBody(it->first);
        if (!pManager)
            return FALSE;
        if (pManager->nState != SC_BODY_STATE_STANDBY)
        {
            ++it;
            continue;
        }
        ARCH_FIGURE* pFigure = it->second;
        if (!pFigure)
            return FALSE;
        for (ServerBodyList::iterator itBody = pFigure->listBody.begin();
             itBody != pFigure->listBody.end(); ++itBody)
        {
            SERVER_BODY* pBody = *itBody;
            if (!pBody)
                return FALSE;
            if (IsGameServerModule(pBody->pModule->szName) &&
                pBody->nState == SC_BODY_STATE_OFFLINE)
                LaunchServer(pBody);
        }
        m_mapPendingLaunch.erase(it++);
    }
    return TRUE;
}

// 0x10008F40: 0x4014 {DWORD command, ...} to the shard managers: "show" to the shard's
// manager, register / unregister with the JIDs of SuspectedUserJID.txt to every shard.
void CArchitectureView::SuspectedUser(WORD wShardManagerID, DWORD dwCommand)
{
    if (dwCommand == SC_SUSPECTED_USER_SHOW)
    {
        CMsg* pMsg = g_pSMNet->AllocMsg(SC_OP_SUSPECTED_USER_REQ);
        if (!pMsg)
            return;
        *pMsg << dwCommand;
        if (!wShardManagerID)
        {
            g_pSMNet->ReleaseMsg(pMsg);
            MessageBoxA(m_hWnd, "Unselected Shard!!", "warnning", MB_OK);
            return;
        }
        SERVER_BODY* pManager = g_pSMArch->FindServerBody(wShardManagerID);
        if (!pManager)
        {
            g_pSMNet->ReleaseMsg(pMsg);
            SMLog(SM_LOG_FATAL, "[ %d ]ServerBody is NULL", wShardManagerID);
            return;
        }
        if (pManager->nState == SC_BODY_STATE_STANDBY ||
            pManager->nState == SC_BODY_STATE_OPERATING)
        {
            g_pSMNet->SendMsgToShardManager(pManager->wShardID, pMsg);
        }
        else
        {
            g_pSMNet->ReleaseMsg(pMsg);
            SMLog(SM_LOG_FATAL, "[ %d ]%s is not Standby and Operating", pManager->wShardID,
                  pManager->pShard->szName);
        }
        return;
    }

    std::vector<DWORD> vecJID;
    DWORD dwJID = 0;
    FILE* fp = NULL;
    if (fopen_s(&fp, s_szSuspectedUserFile, "r"))
    {
        SMLog(SM_LOG_FATAL, "Cannot find %s file!", s_szSuspectedUserFile);
        return;
    }
    // 0x7203 adds a manager ID and opcode before the command/count pair.
    const size_t maxCount = (MSG_INLINE_BUF_SIZE - MSG_HEADER_SIZE -
                             2 * sizeof(WORD) - 2 * sizeof(DWORD)) / sizeof(DWORD);
    int nRead;
    while ((nRead = fscanf_s(fp, "%lu", &dwJID)) == 1 && vecJID.size() < maxCount)
        vecJID.push_back(dwJID);
    bool readFailed = ferror(fp) != 0;
    fclose(fp);
    if (readFailed || nRead != EOF || vecJID.empty())
    {
        SMLog(SM_LOG_FATAL, "Invalid or oversized %s file!", s_szSuspectedUserFile);
        return;
    }
    DWORD dwCount = (DWORD)vecJID.size();
    CertShardList* pShardList = g_pSMArch->GetShardList();
    if (!pShardList)
    {
        SMLog(SM_LOG_FATAL, "Shard list is NULL. Msg ID : %d", SC_OP_SUSPECTED_USER_REQ);
        return;
    }
    for (CertShardList::iterator it = pShardList->begin(); it != pShardList->end(); ++it)
    {
        CERT_SHARD* pShard = *it;
        if (!pShard)
        {
            SMLog(SM_LOG_FATAL, "Shard is NULL. Msg ID : %d", SC_OP_SUSPECTED_USER_REQ);
            return;
        }
        SERVER_BODY* pManager = g_pSMArch->FindServerBody(pShard->wManagerID);
        if (!pManager)
        {
            SMLog(SM_LOG_FATAL, "[ %d ]ServerBody is NULL. Msg ID : %d", pShard->wManagerID,
                  SC_OP_SUSPECTED_USER_REQ);
            return;
        }
        if (pManager->nState == SC_BODY_STATE_STANDBY ||
            pManager->nState == SC_BODY_STATE_OPERATING)
        {
            // SendMsgToShardManager consumes the message on every path.
            CMsg* pMsg = g_pSMNet->AllocMsg(SC_OP_SUSPECTED_USER_REQ);
            if (!pMsg)
                return;
            *pMsg << dwCommand;
            *pMsg << dwCount;
            for (DWORD i = 0; i < dwCount; ++i)
                *pMsg << vecJID[i];
            g_pSMNet->SendMsgToShardManager(pManager->wShardID, pMsg);
        }
    }
}

// 0x10009300: the shards of ExceptedMonitoringShard.txt (never alarmed), shown in a message
// box. False without the file.
BOOL CArchitectureView::LoadExceptedShards()
{
    char szList[4096];
    memset(szList, 0, sizeof(szList));
    char* pBuffer = NULL;
    DWORD dwSize = 0;
    if (!ReadExceptedShardFile(&pBuffer, &dwSize))
        return FALSE;
    // The file buffer is freed after the parse (the binary keeps it).
    BOOL bParsed = ParseExceptedShards(pBuffer, dwSize, &m_setExceptedShard);
    operator delete(pBuffer);
    if (!bParsed)
        return FALSE;
    for (std::set<std::string>::iterator it = m_setExceptedShard.begin();
         it != m_setExceptedShard.end(); ++it)
    {
        std::string strName(*it);
        strcat_s(szList, sizeof(szList), strName.c_str());
        strcat_s(szList, sizeof(szList), ", ");
    }
    MessageBoxF(m_hWnd, "Excepted Monitoring Shard List", MB_OK,
                "This Shards will not be registered to Alarm Window\r\n%s", szList);
    return TRUE;
}

// 0x100094F0 / 0x100095C0: the name contains one of the excepted shard names.
BOOL CArchitectureView::IsExceptedShard(const char* pszShardName)
{
    if (!pszShardName)
        return FALSE;
    std::string strName(pszShardName, strlen(pszShardName));
    for (std::set<std::string>::iterator it = m_setExceptedShard.begin();
         it != m_setExceptedShard.end(); ++it)
    {
        if (strstr(strName.c_str(), it->c_str()))
            return TRUE;
    }
    return FALSE;
}
