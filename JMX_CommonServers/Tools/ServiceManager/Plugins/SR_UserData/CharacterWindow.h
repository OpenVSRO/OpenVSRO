#pragma once

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// Page "CHARACTER" (dialog 108, 0x84 bytes): the character of a name on a shard (request 0x4002
// selector 1 over the relay 0x7203, answer 0x8002 selector 1). vftable 0x100A6274, 18 slots, of
// which only the destructor is replaced.
class CCharacterWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x1000E690
    CCharacterWindow();
    // 0x1000E710 (scalar deleting destructor 0x1000E6F0)
    virtual ~CCharacterWindow();

    // 0x1000E760: the dialog (child of pParent), its handlers and the shard combo box.
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x1000EA20: enables the name, "Query" and the shard combo box.
    void EnableQuery();
    // 0x1000EA60: the fields of the answer 0x8002 selector 1.
    void ReadCharData(ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);       // 0x1000E830 WM_SIZE
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);      // 0x1000E840 "Query" (1001)

public:
    HWND    m_hShard;       // +7C  shard combo box (1045)
    int     m_nShardID;     // +80  shard of the last "Query" (-1 until then)
};
