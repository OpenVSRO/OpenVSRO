#pragma once

#include <windows.h>
#include <map>

#include "ServerFramework/WindowBase.h"
#include "MoniterGraphData.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

typedef std::map<DWORD, CMoniterGraphData*> UserGraphMap;

// Graph IDs: the division's user count, and USERSTAT_GRAPH_DIVISION + shard ID for each shard.
enum
{
    USERSTAT_GRAPH_DIVISION     = 0x300,
};

// Popup menu command IDs (the menu returns them, TPM_RETURNCMD); the graphs' items carry their
// graph ID.
enum
{
    IDM_USERSTAT_START          = 1,
    IDM_USERSTAT_STOP           = 2,
    IDM_USERSTAT_OPTION         = 3,
    IDM_USERSTAT_LEGEND         = 4,
    IDM_USERSTAT_SHOW_ALL       = 5,
    IDM_USERSTAT_HIDE_ALL       = 6,
};

enum
{
    USERSTAT_TIMER_ID           = 100,
    // Samples a graph keeps.
    USERSTAT_MAX_SAMPLES        = 5000,
    // Line colours, given to the graphs in turn.
    USERSTAT_GRAPH_COLOR_COUNT  = 9,
};

// The plugin's tab page (vftable 0x10036A30, 4 slots, 0x140 bytes), a window of the class
// "CUserStatistics": one graph per user count (the division and each shard), sampled once a
// second, drawn over a grid with an optional legend; the right button opens the view menu.
// The plugin's own copy of the servers' CServerMoniterView (ServerFramework/
// ServerMoniterView.h) without the title, the type names and the PERFMON log: the values on the
// axis and in the legend are only shown to a user with "Detail_Statistics".
class CMainWindow : public ServerFramework::CWindowBase
{
public:
    // 0x100014D0
    CMainWindow();
    // 0x10001660 (deleting 0x100015F0)
    virtual ~CMainWindow();

    // 0x10001A00: false when the ID has a graph.
    virtual bool AddGraph(DWORD dwID, const char* pszName, USER_COUNTER* pCounter);     // 2
    // 0x10001AF0: false when the ID has no graph.
    virtual bool RemoveGraph(DWORD dwID);                                               // 3

    // 0x100016D0: the window (child of hParent), its handlers, the timer and the graphs of the
    // division and of every shard.
    bool Create(HINSTANCE hInstance, HWND hParent);
    // 0x100018B0: frees the back buffers and every graph (not the counters). The window stays.
    void Destroy();
    // 0x100019F0: false (no message is handled).
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnPaint(WPARAM wParam, LPARAM lParam);          // 0x100025F0 WM_PAINT
    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x10002720 WM_SIZE
    LRESULT OnEraseBkgnd(WPARAM wParam, LPARAM lParam);     // 0x10002740 WM_ERASEBKGND
    LRESULT OnSetCursor(WPARAM wParam, LPARAM lParam);      // 0x10002750 WM_SETCURSOR
    LRESULT OnTimer(WPARAM wParam, LPARAM lParam);          // 0x10002770 WM_TIMER
    LRESULT OnRButtonUp(WPARAM wParam, LPARAM lParam);      // 0x10002790 WM_RBUTTONUP

    // 0x10001B80
    CMoniterGraphData* FindGraphData(DWORD dwID);
    // 0x10001BE0: timer step: one sample per graph, value scale update.
    void SampleGraphs();
    // 0x10001D10: back buffers, grid and value labels.
    void RenderGridBackground();
    // 0x10002000
    int ValueToY(float fValue);
    // 0x10002060
    void DrawGraphs(HDC hDC, int nLeft, int nTop, int nRight, int nBottom);
    // 0x10002150
    void DrawLegend(HDC hDC, int nLeft, int nTop, int nRight, int nBottom);

public:
    HDC             m_hFrontDC;             // +70  graphs and legend on top of the grid
    HBITMAP         m_hFrontBitmap;         // +74
    HDC             m_hGridDC;              // +78
    HBITMAP         m_hGridBitmap;          // +7C
    COLORREF        m_clrBack;              // +80
    COLORREF        m_clrAxis;              // +84
    COLORREF        m_clrGrid;              // +88
    COLORREF        m_clrText;              // +8C
    float           m_fMinValue;            // +90
    float           m_fMaxValue;            // +94
    int             m_nGridStep;            // +98
    float           m_fInterval;            // +9C seconds per sample
    char            m_szValueLabel[64];     // +A0 "value" (not drawn)
    char            m_szTimeLabel[64];      // +E0 "time" (not drawn)
    bool            m_bShowLegend;          // +120
    HCURSOR         m_hCursor;              // +124
    BOOL            m_bDetailStatistics;    // +128 "Detail_Statistics": numbers are shown
    UserGraphMap    m_mapGraph;             // +12C
    DWORD           m_dwScaleTick;          // +138
    int             m_nNextColor;           // +13C
};
