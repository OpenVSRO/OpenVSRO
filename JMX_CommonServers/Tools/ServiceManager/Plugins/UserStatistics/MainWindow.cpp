#include "MainWindow.h"

#include <stdio.h>
#include <string.h>

#include "ServerFramework/GdiUtil.h"
#include "UserStatistics.h"

using namespace ServerFramework;

namespace
{

// 0x1003C0F8
const COLORREF s_aGraphColor[USERSTAT_GRAPH_COLOR_COUNT] =
{
    0xFFFFFF, 0xD0FF9A, 0x41B5FF, 0xFEFF9F, 0x73F5C2, 0x7AF5FF, 0xC3AEFF, 0xF2CFBA, 0x9BC9DB,
};

// Colours of the window (the back buffers take the nearest colours of the screen).
enum
{
    USERSTAT_COLOR_BACK     = 0x17261C,
    USERSTAT_COLOR_AXIS     = 0x6AA67A,
    USERSTAT_COLOR_TEXT     = 0xFFFFFF,
    USERSTAT_COLOR_GRID     = 0x6AA67A,
};

} // namespace

// 0x10001050: the user count of the shard, or of the division (the first of the console's
// division list) for dwShardID 0.
static bool __cdecl UserCounter_Update(USER_COUNTER* pCounter)
{
    if (pCounter->dwShardID)
    {
        SM_SHARD_STATUS* pStatus = g_pSMArch->GetShardStatus((WORD)pCounter->dwShardID);
        pCounter->fValue = (float)pStatus->dwUserCount;
    }
    else
    {
        CERT_DIVISION* pDivision = g_pSMArch->GetDivisionList()->front();
        SM_DIVISION_STATUS* pStatus = g_pSMArch->GetDivisionStatus(pDivision->byID);
        pCounter->fValue = (float)pStatus->dwUserCount;
    }
    return true;
}

// 0x100014D0
CMainWindow::CMainWindow()
{
    m_fMinValue = 0.0f;
    m_bShowLegend = true;
    m_fMaxValue = 120.0f;
    m_fInterval = 1.0f;
    m_hFrontDC = NULL;
    m_hGridDC = NULL;
    m_hFrontBitmap = NULL;
    m_hGridBitmap = NULL;
    m_clrBack = USERSTAT_COLOR_BACK;
    m_clrAxis = USERSTAT_COLOR_AXIS;
    m_clrText = USERSTAT_COLOR_TEXT;
    m_clrGrid = USERSTAT_COLOR_GRID;
    m_nGridStep = 50;
    strcpy_s(m_szValueLabel, sizeof(m_szValueLabel), "value");
    strcpy_s(m_szTimeLabel, sizeof(m_szTimeLabel), "time");
    m_hCursor = LoadCursorA(NULL, IDC_ARROW);
    m_dwScaleTick = 0;
    m_nNextColor = 0;
    m_bDetailStatistics = FALSE;
}

// 0x10001660
CMainWindow::~CMainWindow()
{
}

// 0x100016D0
bool CMainWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    m_bDetailStatistics = g_pSMArch->HasPermission("Detail_Statistics");
    if (!RegisterWindowClass(hInstance, "CUserStatistics"))
        return false;
    RECT rc = { 0, 0, 10, 10 };
    if (!CreateWin32Window(WS_EX_CLIENTEDGE, "CUserStatistics", "CUserStatistics",
                           WS_CHILD | WS_VISIBLE, hParent, hInstance, rc, NULL))
        return false;

    InsertMsgHandler(WM_PAINT, &CMainWindow::OnPaint);
    InsertMsgHandler(WM_SIZE, &CMainWindow::OnSize);
    InsertMsgHandler(WM_ERASEBKGND, &CMainWindow::OnEraseBkgnd);
    InsertMsgHandler(WM_SETCURSOR, &CMainWindow::OnSetCursor);
    InsertMsgHandler(WM_TIMER, &CMainWindow::OnTimer);
    InsertMsgHandler(WM_RBUTTONUP, &CMainWindow::OnRButtonUp);
    Show(SW_SHOW);
    Update();
    SetTimer(m_hWnd, USERSTAT_TIMER_ID, (UINT)(__int64)(m_fInterval * 1000.0), NULL);

    // The counters are never freed (Destroy frees only the graphs).
    CertDivisionList* pDivisionList = g_pSMArch->GetDivisionList();
    USER_COUNTER* pCounter = new USER_COUNTER;
    pCounter->nMaxSamples = USERSTAT_MAX_SAMPLES;
    pCounter->dwShardID = 0;
    pCounter->pfnUpdate = UserCounter_Update;
    AddGraph(USERSTAT_GRAPH_DIVISION, (pDivisionList->front())->szName, pCounter);

    CertShardList* pShardList = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShardList->begin(); it != pShardList->end(); ++it)
    {
        CERT_SHARD* pShard = *it;
        pCounter = new USER_COUNTER;
        pCounter->nMaxSamples = USERSTAT_MAX_SAMPLES;
        pCounter->dwShardID = pShard->wID;
        pCounter->pfnUpdate = UserCounter_Update;
        AddGraph(USERSTAT_GRAPH_DIVISION + pShard->wID, pShard->szName, pCounter);
    }
    return true;
}

// 0x100018B0
void CMainWindow::Destroy()
{
    if (m_hFrontDC)
        DeleteDC(m_hFrontDC);
    if (m_hGridDC)
        DeleteDC(m_hGridDC);
    if (m_hFrontBitmap)
        DeleteObject(m_hFrontBitmap);
    if (m_hGridBitmap)
        DeleteObject(m_hGridBitmap);
    m_hFrontDC = NULL;
    m_hGridDC = NULL;
    m_hFrontBitmap = NULL;
    m_hGridBitmap = NULL;
    for (UserGraphMap::iterator it = m_mapGraph.begin(); it != m_mapGraph.end(); ++it)
    {
        CMoniterGraphData* pGraph = it->second;
        pGraph->ClearSamples();
        delete pGraph;
    }
    m_mapGraph.clear();
}

// 0x100019F0
bool CMainWindow::OnMsg(CMsg* /*pMsg*/, CMassiveMsg* /*pMassive*/)
{
    return false;
}

// 0x10001B80
CMoniterGraphData* CMainWindow::FindGraphData(DWORD dwID)
{
    UserGraphMap::iterator it = m_mapGraph.find(dwID);
    if (it == m_mapGraph.end())
        return NULL;
    return it->second;
}

// 0x10001A00
bool CMainWindow::AddGraph(DWORD dwID, const char* pszName, USER_COUNTER* pCounter)
{
    if (FindGraphData(dwID))
        return false;
    CMoniterGraphData* pGraph = new CMoniterGraphData;
    pGraph->Init(pszName, s_aGraphColor[m_nNextColor++], pCounter);
    m_nNextColor %= USERSTAT_GRAPH_COLOR_COUNT;
    m_mapGraph.insert(std::make_pair(dwID, pGraph));
    return true;
}

// 0x10001AF0
bool CMainWindow::RemoveGraph(DWORD dwID)
{
    UserGraphMap::iterator it = m_mapGraph.find(dwID);
    if (it == m_mapGraph.end())
        return false;
    CMoniterGraphData* pGraph = it->second;
    m_mapGraph.erase(it);
    pGraph->ClearSamples();
    delete pGraph;
    return true;
}

// 0x10001BE0
void CMainWindow::SampleGraphs()
{
    int nScale = 120;
    for (UserGraphMap::iterator it = m_mapGraph.begin(); it != m_mapGraph.end(); ++it)
    {
        CMoniterGraphData* pGraph = it->second;
        pGraph->AddSample();
        if ((double)nScale < pGraph->m_fMax)
            nScale = (int)(pGraph->m_fMax * 9.0 * 0.125);
    }

    float fScale = (float)nScale;
    if (!(m_fMaxValue < fScale))
    {
        // Shrinking the scale waits until a second after m_dwScaleTick, which is never set.
        if (GetTickCount() - m_dwScaleTick <= 1000)
            return;
    }
    m_fMaxValue = fScale;
    m_nGridStep = (int)(fScale / 3.0);
    RenderGridBackground();
}

// 0x10002000
int CMainWindow::ValueToY(float fValue)
{
    RECT rc;
    GetClientRect(&rc);
    double dHeight = (double)(rc.bottom - 16);
    return (int)(dHeight - fValue * dHeight / (m_fMaxValue - m_fMinValue));
}

// 0x10001D10
void CMainWindow::RenderGridBackground()
{
    RECT rc;
    GetClientRect(&rc);
    HDC hDC = GetDC(m_hWnd);
    if (!m_hFrontDC)
    {
        m_hFrontDC = CreateCompatibleDC(hDC);
        m_hGridDC = CreateCompatibleDC(hDC);
        m_clrBack = GetNearestColor(hDC, USERSTAT_COLOR_BACK);
        m_clrAxis = GetNearestColor(hDC, USERSTAT_COLOR_AXIS);
        m_clrText = GetNearestColor(hDC, USERSTAT_COLOR_TEXT);
        m_clrGrid = GetNearestColor(hDC, USERSTAT_COLOR_GRID);
    }
    if (m_hFrontBitmap)
        DeleteObject(m_hFrontBitmap);
    if (m_hGridBitmap)
        DeleteObject(m_hGridBitmap);
    int nWidth = rc.right - rc.left;
    int nHeight = rc.bottom - rc.top;
    m_hFrontBitmap = CreateCompatibleBitmap(hDC, nWidth, nHeight);
    m_hGridBitmap = CreateCompatibleBitmap(hDC, nWidth, nHeight);
    GetDeviceCaps(m_hFrontDC, NUMCOLORS);
    SelectObject(m_hFrontDC, m_hFrontBitmap);
    SelectObject(m_hGridDC, m_hGridBitmap);

    Gdi_DrawRectFillOutline(m_hGridDC, &rc, m_clrBack, 0);
    int nAxisY = rc.bottom - 16;
    int nAxisX = rc.left + 35;
    Gdi_DrawLine(m_hGridDC, 1, nAxisX, rc.top + 4, nAxisX, nAxisY, m_clrAxis, PS_SOLID);
    int nRight = rc.right - 4;
    Gdi_DrawLine(m_hGridDC, 1, nAxisX, nAxisY, nRight, nAxisY, m_clrAxis, PS_SOLID);

    CGdiScopedArialFont font(m_hGridDC, 8);
    SetBkMode(m_hGridDC, TRANSPARENT);
    SetTextColor(m_hGridDC, m_clrText);
    if (m_bDetailStatistics)
    {
        Gdi_TextOutf(m_hGridDC, nAxisX, 0, TA_RIGHT, "%d", (int)m_fMaxValue);
        Gdi_TextOutf(m_hGridDC, nAxisX, nAxisY, TA_RIGHT | TA_BOTTOM, "%d", (int)m_fMinValue);
    }

    int nValue = (int)m_fMinValue + m_nGridStep;
    for (int y = ValueToY((float)nValue); y > rc.top; y = ValueToY((float)nValue))
    {
        Gdi_DrawLine(m_hGridDC, 1, nAxisX, y, nRight, y, m_clrGrid, PS_DOT);
        if (m_bDetailStatistics)
            Gdi_TextOutf(m_hGridDC, nAxisX, y - 4, TA_RIGHT, "%d", nValue);
        nValue += m_nGridStep;
    }
    ReleaseDC(m_hWnd, hDC);
}

// 0x10002060
void CMainWindow::DrawGraphs(HDC hDC, int nLeft, int nTop, int nRight, int nBottom)
{
    for (UserGraphMap::iterator it = m_mapGraph.begin(); it != m_mapGraph.end(); ++it)
    {
        CMoniterGraphData* pGraph = it->second;
        if (pGraph->m_bVisible)
            pGraph->DrawSeries(hDC, m_fMinValue, m_fMaxValue, nLeft, nTop, nRight, nBottom);
    }
}

// 0x10002150: a box with a line in the graph's colour, its name (with the current value for
// "Detail_Statistics") and a marker for a visible graph. The servers' version adds the counter's
// type name; here an empty text takes its place.
void CMainWindow::DrawLegend(HDC hDC, int nLeft, int /*nTop*/, int /*nRight*/, int /*nBottom*/)
{
    static const char s_szNoType[] = "";
    char szText[260];
    CGdiScopedArialFont font(hDC, 8);
    SetBkMode(hDC, TRANSPARENT);

    int x = nLeft + 10;
    RECT rcLegend;
    rcLegend.left = x + 35;
    rcLegend.top = 0;
    rcLegend.right = x + 45;
    rcLegend.bottom = 1;
    int y = 10;
    UserGraphMap::iterator it;
    for (it = m_mapGraph.begin(); it != m_mapGraph.end(); ++it)
    {
        CMoniterGraphData* pGraph = it->second;
        if (m_bDetailStatistics)
            sprintf_s(szText, sizeof(szText), "(%d)%s", (int)pGraph->m_pCounter->fValue,
                      pGraph->m_szName);
        else
            sprintf_s(szText, sizeof(szText), "%s", pGraph->m_szName);
        SIZE sizeText;
        GetTextExtentPoint32A(hDC, szText, (int)strlen(szText), &sizeText);
        SIZE sizeType;
        GetTextExtentPoint32A(hDC, s_szNoType, (int)strlen(s_szNoType), &sizeType);
        RECT rcLine;
        rcLine.left = x + 35;
        rcLine.right = sizeText.cx + sizeType.cx + x + 35 + 29;
        rcLine.top = y;
        rcLine.bottom = y + 16;
        y += 16;
        UnionRect(&rcLegend, &rcLegend, &rcLine);
    }
    InflateRect(&rcLegend, 4, 0);
    Gdi_DrawRectFillOutline(hDC, &rcLegend, m_clrBack, m_clrAxis);

    y = 2;
    for (it = m_mapGraph.begin(); it != m_mapGraph.end(); ++it)
    {
        CMoniterGraphData* pGraph = it->second;
        COLORREF clr = pGraph->m_clrLine;
        Gdi_DrawLine(hDC, 1, x + 35, y + 8, x + 45, y + 8, clr, PS_SOLID);
        SetTextColor(hDC, clr);
        if (m_bDetailStatistics)
            sprintf_s(szText, sizeof(szText), "(%d)%s", (int)pGraph->m_pCounter->fValue,
                      pGraph->m_szName);
        else
            sprintf_s(szText, sizeof(szText), "%s", pGraph->m_szName);
        // The texts go through "%s" (the binary passes them as the format).
        Gdi_TextOutf(hDC, x + 47, y, 0, "%s", szText);
        SIZE sizeText;
        GetTextExtentPoint32A(hDC, szText, (int)strlen(szText), &sizeText);
        SetTextColor(hDC, m_clrText);
        Gdi_TextOutf(hDC, sizeText.cx + x + 52, y, 0, "%s", s_szNoType);
        SIZE sizeType;
        GetTextExtentPoint32A(hDC, s_szNoType, (int)strlen(s_szNoType), &sizeType);
        if (pGraph->m_bVisible)
            Gdi_DrawCircleMarker10(hDC, sizeText.cx + sizeType.cx + x + 54, y + 3);
        y += 16;
    }
}

// 0x100025F0
LRESULT CMainWindow::OnPaint(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    PAINTSTRUCT ps;
    HDC hDC = BeginPaint(m_hWnd, &ps);
    RECT rc;
    GetClientRect(&rc);
    if (m_hFrontDC && m_hGridDC)
    {
        int nWidth = rc.right - rc.left;
        int nHeight = rc.bottom - rc.top;
        BitBlt(m_hFrontDC, 0, 0, nWidth, nHeight, m_hGridDC, 0, 0, SRCCOPY);
        if (m_bShowLegend)
            DrawLegend(m_hFrontDC, rc.left, rc.top, rc.right, rc.bottom);
        DrawGraphs(m_hFrontDC, rc.left, rc.top, rc.right, rc.bottom);
        BitBlt(hDC, 0, 0, nWidth, nHeight, m_hFrontDC, 0, 0, SRCCOPY);
    }
    EndPaint(m_hWnd, &ps);
    return 0;
}

// 0x10002720
LRESULT CMainWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    RenderGridBackground();
    Redraw(RDW_INVALIDATE | RDW_INTERNALPAINT);
    return 0;
}

// 0x10002740
LRESULT CMainWindow::OnEraseBkgnd(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    return 1;
}

// 0x10002750
LRESULT CMainWindow::OnSetCursor(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    SetCursor(m_hCursor);
    return 1;
}

// 0x10002770
LRESULT CMainWindow::OnTimer(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    SampleGraphs();
    Redraw(RDW_INVALIDATE | RDW_INTERNALPAINT);
    return 0;
}

// 0x10002790: "Start Moniter", "Stop Moniter" and "Option" do nothing.
LRESULT CMainWindow::OnRButtonUp(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    HMENU hMenu = CreatePopupMenu();
    HMENU hView = CreatePopupMenu();
    AppendMenuA(hMenu, MF_STRING, IDM_USERSTAT_START, "Start Moniter");
    AppendMenuA(hMenu, MF_STRING, IDM_USERSTAT_STOP, "Stop Moniter");
    AppendMenuA(hMenu, MF_STRING, IDM_USERSTAT_OPTION, "Option");
    AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hView, "View");
    AppendMenuA(hView, MF_STRING, IDM_USERSTAT_LEGEND, "Show Legend");
    CheckMenuItem(hView, IDM_USERSTAT_LEGEND, m_bShowLegend ? MF_CHECKED : MF_UNCHECKED);
    AppendMenuA(hView, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hView, MF_STRING, IDM_USERSTAT_SHOW_ALL, "Show All Moniter");
    AppendMenuA(hView, MF_STRING, IDM_USERSTAT_HIDE_ALL, "Hide All Moniter");
    AppendMenuA(hView, MF_SEPARATOR, 0, NULL);

    UserGraphMap::iterator it;
    for (it = m_mapGraph.begin(); it != m_mapGraph.end(); ++it)
    {
        char szItem[260];
        CMoniterGraphData* pGraph = it->second;
        sprintf_s(szItem, 255, "Show %s", pGraph->m_szName);
        AppendMenuA(hView, MF_STRING, it->first, szItem);
        CheckMenuItem(hView, it->first, pGraph->m_bVisible ? MF_CHECKED : MF_UNCHECKED);
    }

    POINT pt;
    GetCursorPos(&pt);
    int nCmd = TrackPopupMenu(hMenu, TPM_RETURNCMD, pt.x, pt.y, 0, m_hWnd, NULL);
    switch (nCmd)
    {
    case 0:
    case IDM_USERSTAT_START:
    case IDM_USERSTAT_STOP:
    case IDM_USERSTAT_OPTION:
        break;
    case IDM_USERSTAT_LEGEND:
        m_bShowLegend = !m_bShowLegend;
        break;
    case IDM_USERSTAT_SHOW_ALL:
        for (it = m_mapGraph.begin(); it != m_mapGraph.end(); ++it)
            it->second->SetVisible(true);
        break;
    case IDM_USERSTAT_HIDE_ALL:
        for (it = m_mapGraph.begin(); it != m_mapGraph.end(); ++it)
            it->second->SetVisible(false);
        break;
    default:
        it = m_mapGraph.find((DWORD)nCmd);
        if (it != m_mapGraph.end())
            it->second->SetVisible(!it->second->m_bVisible);
        break;
    }
    Redraw(RDW_INVALIDATE | RDW_INTERNALPAINT);
    DestroyMenu(hView);
    DestroyMenu(hMenu);
    return 0;
}
