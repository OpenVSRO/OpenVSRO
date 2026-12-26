#pragma once

#include <windows.h>
#include <list>

struct USER_COUNTER;

// Writes the counter's current value to fValue. The return value is not used.
typedef bool (__cdecl* PFN_USER_COUNTER_UPDATE)(USER_COUNTER* pCounter);

// A user count the graph samples (0x18 bytes, allocated by CMainWindow::Create and never freed;
// dw4 is not initialised). The plugin's own layout: the servers' MONITOR_COUNTER is 0x1C bytes
// with the callback at +0x18.
struct USER_COUNTER
{
    int                         nMaxSamples;    // +0   samples the graph keeps (5000)
    DWORD                       dw4;            // +4
    float                       fValue;         // +8   current value
    int                         nSampleCount;   // +C   samples taken (counted by the graph)
    DWORD                       dwShardID;      // +10  0: the division
    PFN_USER_COUNTER_UPDATE     pfnUpdate;      // +14
};

// One graph of the plugin's window (vftable 0x10036A28, 1 slot, 0x68 bytes): the samples taken
// from a user counter. The plugin's own copy of the servers' CMoniterGraphData
// (ServerFramework/ServerMoniterView.h): the same fields, but the name is copied with
// strcpy_s(64), the counter's callback is called by AddSample itself and the constructor leaves
// the counter and the colour unset.
class CMoniterGraphData
{
public:
    // 0x100010C0
    CMoniterGraphData();
    // 0x10001170 (deleting 0x10001150)
    virtual ~CMoniterGraphData();

    // 0x10001200: name, counter (its sample count is reset) and line colour.
    void Init(const char* pszName, COLORREF clr, USER_COUNTER* pCounter);
    // 0x10001230
    void ClearSamples();
    // 0x10001270: updates the counter, appends its value, drops the oldest sample beyond the
    // counter's limit and tracks the minimum and maximum.
    void AddSample();
    // 0x10001340: newest sample at the right edge, 4 pixels per sample to the left.
    void DrawSeries(HDC hDC, float fMin, float fMax, int nLeft, int nTop, int nRight,
                    int nBottom);

    bool IsVisible() const;                         // 0x10001000 (not referenced)
    COLORREF GetLineColor() const;                  // 0x10001010 (not referenced)
    char* GetName();                                // 0x10001020 (not referenced)
    USER_COUNTER* GetCounter() const;               // 0x10001030 (not referenced)
    void SetVisible(bool bVisible);                 // 0x10001320
    CMoniterGraphData* SetLineColor(COLORREF clr);  // 0x10001330 (not referenced)

public:
    char                m_szName[64];   // +4
    std::list<float>    m_listSample;   // +44
    float               m_fCurrent;     // +50
    float               m_fMin;         // +54
    float               m_fMax;         // +58
    USER_COUNTER*       m_pCounter;     // +5C
    bool                m_bVisible;     // +60
    COLORREF            m_clrLine;      // +64
};
