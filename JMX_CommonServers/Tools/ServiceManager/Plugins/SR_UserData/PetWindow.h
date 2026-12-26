#pragma once

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// Page "PET" (dialog 109, 0x88 bytes): the pets (COS) of a character on a shard (request 0x4002
// selector 9, answer 0x8002 selector 9) and, from the pet list's context menu, the inventory of
// one of them (request 0x4002 selector 10 with the pet ID, answer 0x8002 selector 10).
// vftable 0x100A6974, 18 slots, of which only the destructor is replaced.
class CPetWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10015D40
    CPetWindow();
    // 0x10015DD0 (scalar deleting destructor 0x10015DB0)
    virtual ~CPetWindow();

    // 0x10015E20: the dialog (child of pParent), its handlers, the two lists and the shard combo.
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x10017E80: enables the name, "Query" and the shard combo box.
    void EnableQuery();
    // 0x100175E0: the answer 0x8002 selector 9 (the pets) or 10 (the inventory of a pet).
    void ReadPetData(ServerFramework::CMassiveMsg* pMassive, BYTE byKind);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);       // 0x10017E70 WM_SIZE
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);     // 0x100160E0 WM_NOTIFY
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);      // 0x10016480 "Query" (1001)
    LRESULT OnCopy(WPARAM wParam, LPARAM lParam);       // 0x10016680 "Copy" (1093)
    // 0x10017340: the context menu of a list (NM_RCLICK of 1089 or 1092).
    int OnContextMenu(int nListID);

public:
    HWND    m_hShard;       // +7C  shard combo box (1045)
    HWND    m_hPetList;     // +80  pets (1089)
    HWND    m_hItemList;    // +84  inventory of a pet (1092)
};
