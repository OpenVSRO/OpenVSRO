#pragma once

#include <windows.h>

#include "ServerFramework/Win32Dialog.h"
#include "CASUtil.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// The page "Search Previous" (vftable 0x1007F7BC, 18 slots, 0x9C bytes): the dialog 108. The CAS
// items of a period, by category, state, shard, serial, reporting account and characters
// ("Search", 0x7419 / 0xB419); a click on a row shows its statement, chat, memo and answer.
// "Search" stays off until "Clear". It replaces only the destructor of CWin32Dialog.
class CSearchWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x1000F9B0
    CSearchWindow();
    // 0x1000FA50 (deleting 0x1000FA30)
    virtual ~CSearchWindow();

    // 0x1000FAC0: the dialog (owner: the tab window), its handlers, the list columns and the
    // shards, categories and states, then "Clear".
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x100100F0: empties the items and the list.
    LRESULT ClearItems();
    // 0x10010B60: 0xB419 {(BYTE 1, the item)..., BYTE 0}.
    void OnSearchAck(ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);       // 0x10010140 WM_SIZE
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);     // 0x10011170 WM_NOTIFY
    LRESULT OnClear(WPARAM wParam, LPARAM lParam);      // 0x10010150 "Clear"
    LRESULT OnSearch(WPARAM wParam, LPARAM lParam);     // 0x10010700 "Search"
    LRESULT OnCopy(WPARAM wParam, LPARAM lParam);       // 0x10011110 "CopyToClipboard"

private:
    // 0x10010310: a row for the item, and the item into the map (an item already there stays).
    void AddRow(const CAS_ITEM* pItem);
    // 0x10010660: the texts of the item.
    void ShowItem(DWORD dwSerial);

public:
    HWND        m_hList;        // +7C
    HWND        m_hShard;       // +80   combo box 1040
    HWND        m_hCategory;    // +84   combo box 1043
    HWND        m_hStatus;      // +88   combo box 1029
    int         m_nColumns;     // +8C
    CasItemMap  m_mapItem;      // +90
};
