#pragma once

#include <windows.h>

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// The page "Statistics" (vftable 0x1007F9F4, 18 slots, 0x88 bytes; only with the permission
// "CAS_Statistics"): the dialog 111. The CAS statistics of yesterday, of the last 7 days or of a
// period (by hour, shard, category, GM or GM process; 0x741A / 0xB41A), after a warning about
// the load on the account database. "By Hour" takes a week at most. It replaces only the
// destructor of CWin32Dialog.
class CStatisticsWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x100113D0
    CStatisticsWindow();
    // 0x10011460 (deleting 0x10011440)
    virtual ~CStatisticsWindow();

    // 0x100114B0: the dialog (owner: the tab window), its handlers and the kinds of statistics
    // ("Yesterday" selected; the period is set only when the selection changes).
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x10011980: 0xB41A {BYTE kind, (BYTE 1, the row)..., BYTE 0}.
    void OnStatisticsAck(ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x10012560 WM_SIZE
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);         // 0x10012570 WM_NOTIFY
    LRESULT OnClear(WPARAM wParam, LPARAM lParam);          // 0x10012010 "Clear"
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);          // 0x10012070 "Query"
    LRESULT OnCopy(WPARAM wParam, LPARAM lParam);           // 0x10012410 "CopyToClipboard"
    LRESULT OnKindChange(WPARAM wParam, LPARAM lParam);     // 0x10012470 CBN_SELCHANGE

private:
    // 0x10011640: the period of nDays days to the end of yesterday (bToNow false) or to now.
    void SetPeriod(int nDays, bool bToNow);
    // 0x10011730: the list columns of the kind.
    void SetColumns(BYTE byKind);

public:
    HWND    m_hList;        // +7C
    HWND    m_hKind;        // +80   combo box 1043
    int     m_nColumns;     // +84
};
