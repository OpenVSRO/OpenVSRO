#pragma once

#include <windows.h>

#include "ServerFramework/WindowBase.h"

enum
{
    // Control ID of the log list (the frame window's WM_NOTIFY checks it).
    SMC_LOG_LIST_ID     = 0x100,
};

// The console's log list (vftable 0x494EB8, 112 bytes: no members of its own), the bottom pane
// of the frame window: a report list view with the columns Type, Log and Time.
class CLogWindow : public ServerFramework::CWindowBase
{
public:
    // 0x4042C0
    CLogWindow();
    // 0x404340 (deleting 0x404320)
    virtual ~CLogWindow();

    // 0x404390: the list view (child 0x100 of hParent) with its columns and the font of the
    // user's language.
    bool Create(HWND hParent, HINSTANCE hInstance);
    // 0x404460: appends a line (type from the severity of dwFlags, the text, the local time)
    // and scrolls to it. The item data is dwFlags.
    void AddLog(DWORD dwFlags, const char* pszText);
    // 0x404620: every line to <exe folder>\SMCReportLog_[<date> <time>].txt.
    void Save();
    // 0x404A60
    void Clear();

    // 0x404440: "notify", "warnning", "fatal", "unknown" for severities 0..3 (dwFlags >> 24).
    static const char* GetSeverityName(DWORD dwFlags);
};
