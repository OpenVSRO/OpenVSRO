#pragma once

#include <windows.h>
#include <list>
#include <map>
#include <set>
#include <string>

#include "ServerFramework/ServerBody.h"
#include "ServerFramework/Win32PopupMenu.h"
#include "ServerFramework/WindowBase.h"
#include "AlarmWindow.h"

// Kinds of figure of the architecture view.
enum
{
    SC_FIGURE_DIVISION  = 0,    // "Common[<division>]": the division's bodies outside the shards
    SC_FIGURE_SHARD     = 1,    // "Shard[<name>]": the bodies of a shard
    SC_FIGURE_MACHINE   = 2,    // "ServerMachine [n] - [n+6]": up to 7 machines
    SC_FIGURE_KIND_COUNT,
};

// SERVER_BODY::nState values the plugin tests (it draws the state with the icon of that index).
enum
{
    SC_BODY_STATE_OFFLINE       = 0,
    SC_BODY_STATE_STANDBY       = 4,    // running, service stopped
    SC_BODY_STATE_OPERATING     = 5,    // SM_BODY_STATE_RUNNING
    SC_BODY_STATE_CLOSED        = 8,    // offline as well for the launch and shutdown checks
    SC_BODY_STATE_ICON_COUNT    = 8,
};

// Commands of the suspected user request (0x4014).
enum
{
    SC_SUSPECTED_USER_REGISTER      = 0,
    SC_SUSPECTED_USER_UNREGISTER    = 1,
    SC_SUSPECTED_USER_SHOW          = 2,
};

// One figure of the view (0xA0 bytes, allocated by the view's Create, freed by Release).
struct ARCH_FIGURE
{
    RECT                        rc;             // +0   in view coordinates
    int                         nKind;          // +10  SC_FIGURE_*
    union
    {
        CERT_DIVISION*          pDivision;      // +14  SC_FIGURE_DIVISION
        CERT_SHARD*             pShard;         //      SC_FIGURE_SHARD (NULL for machines)
    };
    BOOL                        bExpanded;      // +18  the body (machine) list is shown
    SIZE                        aSize[2];       // +1C  collapsed / expanded size
    BOOL                        bAlarmEnabled;  // +2C  "Disable Alarm" / "Enable Alarm"
    COLORREF                    clrFill;        // +30
    COLORREF                    clrShadow;      // +34
    COLORREF                    clrBorder;      // +38
    COLORREF                    clrSelected;    // +3C  border of the selected figure
    ServerBodyList              listBody;       // +40  sorted by module
    CertMachineList             listMachine;    // +4C
    POINT                       ptHome;         // +58  position of "RearrangeFigure"
    BOOL                        bVisible;       // +60  "Hide Figure" / "Show : <name>"
    // +64 1: the shard was launched with "All - AutoStart Process" (or with
    // ApplyAutoStartService), the view starts the service once every body runs; 2: done.
    int                         nAutoStart;
    std::string                 strTitle;       // +68  with colour codes
    std::string                 strName;        // +84
};

C_ASSERT(FIELD_OFFSET(ARCH_FIGURE, bExpanded) == 0x18);
C_ASSERT(FIELD_OFFSET(ARCH_FIGURE, bAlarmEnabled) == 0x2C);
C_ASSERT(FIELD_OFFSET(ARCH_FIGURE, listBody) == 0x40);
C_ASSERT(FIELD_OFFSET(ARCH_FIGURE, listMachine) == 0x4C);
C_ASSERT(FIELD_OFFSET(ARCH_FIGURE, bVisible) == 0x60);
C_ASSERT(FIELD_OFFSET(ARCH_FIGURE, strTitle) == 0x68);
C_ASSERT(FIELD_OFFSET(ARCH_FIGURE, strName) == 0x84);
C_ASSERT(sizeof(ARCH_FIGURE) == 0xA0);

typedef std::list<ARCH_FIGURE*> ArchFigureList;

// A body that was sent a launch, shutdown or service command: no other command until the
// time is up (or until a game server's saving shutdown ends).
struct ARCH_CONTROL_LOCK
{
    DWORD   dwStartTick;    // +0
    DWORD   dwTimeout;      // +4
};

class __single_inheritance CArchitectureView;

typedef void (CArchitectureView::*PFN_DRAW_FIGURE)(ARCH_FIGURE* pFigure);
typedef void (CArchitectureView::*PFN_BUILD_FIGURE_MENU)(
    ServerFramework::CWin32Control_PopupMenu* pMenu, ARCH_FIGURE* pFigure);
typedef void (CArchitectureView::*PFN_FIGURE_COMMAND)(int nCommand, ARCH_FIGURE* pFigure);
C_ASSERT(sizeof(PFN_DRAW_FIGURE) == 4);

// The architecture view of the ServerControl tab (vftable 0x10051710, 0x1DC bytes): the
// figures, drawn into a memory DC; drag a figure to move it, drag the background to scroll; a
// right click opens the menu of the figure or of the view.
class CArchitectureView : public ServerFramework::CWindowBase
{
public:
    // 0x10003DE0
    CArchitectureView();
    // 0x10004070 (deleting 0x10003F60): the figures are not freed (Release does).
    virtual ~CArchitectureView();

    // 0x10004140: the window "ArchitectureView", the alarm window, the figures of the
    // division, the shards and the machines with their bodies, the saved layout, the icons and
    // the excepted shards.
    bool Create(HINSTANCE hInstance, HWND hParent);
    // 0x10004C10: saves the layout and frees the figures, the control locks and the icons.
    void Release();
    // 0x10004AF0: the shard titles again (after a name change).
    void RefreshShardTitles();
    // 0x10005E20: a ping answer of the body.
    void OnFacultyAck(WORD wBodyID, DWORD dwResponseTime);
    // 0x10008DC0: launches the game servers of the shards whose manager was launched and is
    // now in standby. False when a body or figure is missing.
    BOOL LaunchPendingGameServers();

    // message handlers
    LRESULT OnPaint(WPARAM wParam, LPARAM lParam);          // 0x10004D70 WM_PAINT
    LRESULT OnEraseBkgnd(WPARAM wParam, LPARAM lParam);     // 0x10005010 WM_ERASEBKGND
    LRESULT OnLButtonDown(WPARAM wParam, LPARAM lParam);    // 0x10005B60 WM_LBUTTONDOWN
    LRESULT OnMouseMove(WPARAM wParam, LPARAM lParam);      // 0x10005C20 WM_MOUSEMOVE
    LRESULT OnLButtonUp(WPARAM wParam, LPARAM lParam);      // 0x10005CD0 WM_LBUTTONUP
    LRESULT OnRButtonDown(WPARAM wParam, LPARAM lParam);    // 0x10005E70 WM_RBUTTONDOWN
    // 0x10007580 WM_TIMER (0x1001, 500 ms): expires the control locks and raises the alarms.
    LRESULT OnTimer(WPARAM wParam, LPARAM lParam);

    // drawing
    void DrawFigureFrame(ARCH_FIGURE* pFigure);                                 // 0x10005020
    void DrawBody(SERVER_BODY* pBody, int x, int y, int nWidth);                // 0x10005110
    void DrawDivisionFigure(ARCH_FIGURE* pFigure);                              // 0x10005370
    void DrawShardFigure(ARCH_FIGURE* pFigure);                                 // 0x10005500
    void DrawMachineFigure(ARCH_FIGURE* pFigure);                               // 0x10005700

    // figures
    ARCH_FIGURE* HitTest(POINT pt);                                             // 0x10005AC0
    void ToggleExpand(ARCH_FIGURE* pFigure);                                    // 0x10005D30
    void UpdateFigureSize(ARCH_FIGURE* pFigure);                                // 0x10005D70
    bool HitTestExpandButton(ARCH_FIGURE* pFigure, int x, int y);               // 0x10005DC0
    void AddBodyToFigure(ARCH_FIGURE* pFigure, SERVER_BODY* pBody);             // 0x10007510
    void RearrangeFigures();                                                    // 0x10007970
    void SaveLayout();                                                          // 0x10007A30
    void LoadLayout();                                                          // 0x10007B90
    void BringToFront(ARCH_FIGURE* pFigure);                                    // 0x10007D40
    void SortFigureBodies(ARCH_FIGURE* pFigure);                                // 0x10008180

    // figure menus and their commands
    void BuildDivisionMenu(ServerFramework::CWin32Control_PopupMenu* pMenu,
                           ARCH_FIGURE* pFigure);                               // 0x10006340
    void BuildShardMenu(ServerFramework::CWin32Control_PopupMenu* pMenu,
                        ARCH_FIGURE* pFigure);                                  // 0x100064F0
    void BuildMachineMenu(ServerFramework::CWin32Control_PopupMenu* pMenu,
                          ARCH_FIGURE* pFigure);                                // 0x10006790
    void OnDivisionCommand(int nCommand, ARCH_FIGURE* pFigure);                 // 0x100067B0
    void OnShardCommand(int nCommand, ARCH_FIGURE* pFigure);                    // 0x10006A60
    void OnMachineCommand(int nCommand, ARCH_FIGURE* pFigure);                  // 0x100074F0

    // server control
    void LaunchShard(ARCH_FIGURE* pFigure);                                     // 0x100073B0
    int LaunchServer(SERVER_BODY* pBody);                                       // 0x10007DD0
    void ShutdownServer(SERVER_BODY* pBody, BOOL bSaveUserData);                // 0x10007F70
    bool ShutdownAllServers(bool bConfirm = true);                              // 0x10008380
    bool LaunchAllServers(bool bConfirm = true);                                // 0x10008660
    void SetAllShardServiceType(BYTE byType);                                   // 0x10008840
    void OperateService(ARCH_FIGURE* pFigure, BOOL bStart, BOOL bNoConfirm);    // 0x10008940
    void StartAllService();                                                     // 0x10008BF0
    void AutoStartService(ARCH_FIGURE* pFigure);                                // 0x10008D70
    void SuspectedUser(WORD wShardManagerID, DWORD dwCommand);                  // 0x10008F40

    // control locks
    bool IsControlLocked(WORD wBodyID);                                         // 0x100077E0
    BYTE GetControlLockProgress(WORD wBodyID);                                  // 0x10007820
    void UnlockControl(WORD wBodyID);                                           // 0x10007890
    void LockControl(WORD wBodyID, DWORD dwTimeout);                            // 0x100078E0

    // shards without alarm (ExceptedMonitoringShard.txt)
    BOOL LoadExceptedShards();                                                  // 0x10009300
    BOOL IsExceptedShard(const char* pszShardName);                             // 0x100094F0

public:
    // shard manager body -> its shard figure: launch the game servers once it is in standby
    std::map<WORD, ARCH_FIGURE*>            m_mapPendingLaunch;     // +70
    HDC                                     m_hMemDC;               // +7C
    HBITMAP                                 m_hMemBitmap;           // +80
    // icon of a division or shard figure: not every body running / all running
    HICON                                   m_ahAllRunningIcon[2];  // +84
    HICON                                   m_ahStateIcon[SC_BODY_STATE_ICON_COUNT];   // +8C
    RECT                                    m_rcClient;             // +AC
    POINT                                   m_ptLast;               // +BC
    ARCH_FIGURE*                            m_pSelected;            // +C4
    BOOL                                    m_bDragging;            // +C8
    ArchFigureList                          m_listFigure;           // +CC
    ArchFigureList                          m_listDrawOrder;        // +D8  last drawn on top
    POINT                                   m_ptScroll;             // +E4
    BOOL                                    m_bScrolling;           // +EC
    CAlarmWindow                            m_AlarmWindow;          // +F0
    PFN_DRAW_FIGURE                         m_apfnDrawFigure[SC_FIGURE_KIND_COUNT];    // +190
    PFN_BUILD_FIGURE_MENU                   m_apfnBuildMenu[SC_FIGURE_KIND_COUNT];     // +19C
    PFN_FIGURE_COMMAND                      m_apfnOnCommand[SC_FIGURE_KIND_COUNT];     // +1A8
    HCURSOR                                 m_hCursor;              // +1B4
    BOOL                                    m_bDetailStatistics;    // +1B8 "Detail_Statistics"
    BOOL                                    m_bBlink;               // +1BC "alarm deactivated !!"
    DWORD                                   m_dwBlinkTick;          // +1C0
    std::map<WORD, ARCH_CONTROL_LOCK>       m_mapControlLock;       // +1C4
    std::set<std::string>                   m_setExceptedShard;     // +1D0
};

C_ASSERT(FIELD_OFFSET(CArchitectureView, m_mapPendingLaunch) == 0x70);
C_ASSERT(FIELD_OFFSET(CArchitectureView, m_hMemDC) == 0x7C);
C_ASSERT(FIELD_OFFSET(CArchitectureView, m_ahStateIcon) == 0x8C);
C_ASSERT(FIELD_OFFSET(CArchitectureView, m_rcClient) == 0xAC);
C_ASSERT(FIELD_OFFSET(CArchitectureView, m_pSelected) == 0xC4);
C_ASSERT(FIELD_OFFSET(CArchitectureView, m_listFigure) == 0xCC);
C_ASSERT(FIELD_OFFSET(CArchitectureView, m_ptScroll) == 0xE4);
C_ASSERT(FIELD_OFFSET(CArchitectureView, m_AlarmWindow) == 0xF0);
C_ASSERT(FIELD_OFFSET(CArchitectureView, m_apfnDrawFigure) == 0x190);
C_ASSERT(FIELD_OFFSET(CArchitectureView, m_hCursor) == 0x1B4);
C_ASSERT(FIELD_OFFSET(CArchitectureView, m_mapControlLock) == 0x1C4);
C_ASSERT(FIELD_OFFSET(CArchitectureView, m_setExceptedShard) == 0x1D0);
C_ASSERT(sizeof(CArchitectureView) == 0x1DC);
