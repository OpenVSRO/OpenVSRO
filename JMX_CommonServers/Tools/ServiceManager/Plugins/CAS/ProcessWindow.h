#pragma once

#include <windows.h>

#include "ServerFramework/Win32Dialog.h"
#include "CASUtil.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// The page "CAS Process" (vftable 0x1007F60C, 18 slots, 0x9C bytes): the dialog 101.
// - "Waiting List": the CAS items to process ("Refresh Wait List", 0x7413 / 0xB413), kept up to
//   date by the notifications 0x3415; the delay grows every minute (timer 0x100). The right
//   click on an item offers "Take Charge Of This Item" (0x3414 {2}) or, for an item the logged-in
//   GM has in charge, "Process This Item", which shows it in "Process".
// - "Process": the item; its category ("Update Category", 0x3414 {1}), the online state of its
//   characters ("Refresh Status!", 0x4009 to the shard manager) and a GM call to them ("Talk",
//   0x400A), and the action ("Confirm": completed, unable or back to the waiting list, 0x3414
//   {5 | 4 | 3}).
// It replaces only the destructor of CWin32Dialog.
class CProcessWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x1000A5B0
    CProcessWindow();
    // 0x1000A6A0 (deleting 0x1000A630)
    virtual ~CProcessWindow();

    // 0x1000A710: the dialog (owner: the tab window), its handlers, the categories and actions,
    // the list columns and the timer.
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x1000B3C0: empties the items and the list.
    LRESULT ClearItems();

    // 0x1000CCA0: 0xB413 {(BYTE 1, the item)..., BYTE 0}: the waiting list.
    void OnQueryWaitListAck(ServerFramework::CMassiveMsg* pMassive);
    // 0x1000D260: 0x3415 {BYTE update, BYTE result, ...}.
    void OnUpdateItemNotify(ServerFramework::CMassiveMsg* pMassive);
    // 0x1000C890: 0x800A {1, string character, DWORD JID or -1}: the GM call for the item.
    void OnOnlineCharJIDAck(ServerFramework::CMassiveMsg* pMassive);
    // 0x1000CA80: 0x8009 {string character, BYTE online}.
    void OnCharOnlineStatusAck(ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);               // 0x1000B410 WM_SIZE
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);             // 0x1000C4C0 WM_NOTIFY
    LRESULT OnTimer(WPARAM wParam, LPARAM lParam);              // 0x1000B420 WM_TIMER
    LRESULT OnRefreshWaitList(WPARAM wParam, LPARAM lParam);    // 0x1000B6D0
    LRESULT OnUpdateCategory(WPARAM wParam, LPARAM lParam);     // 0x1000B760
    LRESULT OnTalkReporter(WPARAM wParam, LPARAM lParam);       // 0x1000B860
    LRESULT OnTalkTarget(WPARAM wParam, LPARAM lParam);         // 0x1000B960
    LRESULT OnConfirm(WPARAM wParam, LPARAM lParam);            // 0x1000BA60
    LRESULT OnRefreshStatus(WPARAM wParam, LPARAM lParam);      // 0x1000B5D0

private:
    // 0x1000AC20: "Process" empty and off.
    void ClearForm();
    // 0x1000AD50: "Process" on.
    void EnableForm();
    // 0x1000AE10: "Remained Count".
    void UpdateCount();
    // 0x1000AE30: a row for the item.
    void AddRow(const CAS_ITEM* pItem);
    // 0x1000B0A0: the texts of the item's row.
    LRESULT UpdateRow(const CAS_ITEM* pItem);
    // 0x1000B340: deletes the item's row.
    LRESULT DeleteRow(const CAS_ITEM* pItem);
    // 0x1000BEE0: asks the shard manager of the shard for the online state of the characters
    // (0x7203 with 0x4009, for the reporter and, if any, the target).
    void QueryOnlineStatus(WORD wShardID);
    // 0x1000C250: the item in "Process".
    void ShowItem(DWORD dwSerial);
    // 0x1000C6F0: the popup menu of the list.
    LRESULT OnListRClick(int nCtrlID);
    // 0x1000B860 / 0x1000B960: the JID request for a character of the item (0x7203 with 0x400A
    // {1, name}).
    LRESULT TalkTo(bool bTarget);

    // 0x1000BE90: 0x3414 {2, serial}.
    static void TakeCharge(DWORD dwSerial);

public:
    HWND        m_hCategory;    // +7C   combo box 1001
    HWND        m_hAction;      // +80   combo box 1003
    HWND        m_hList;        // +84
    DWORD       m_dwSerial;     // +88   the item in "Process"
    BYTE        m_bListed;      // +8C   the waiting list has arrived: notifications apply
    CasItemMap  m_mapItem;      // +90
};
