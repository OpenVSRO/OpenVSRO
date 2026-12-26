#pragma once

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// Page "GUILD" (dialog 103, 0x88 bytes): a guild by name on a shard, with its members and its
// alliance (request 0x4002 selector 8 over the relay 0x7203, answer 0x8002 selector 8). 18 slots,
// of which only the destructor is replaced.
class CGuildWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10011E20
    CGuildWindow();
    // 0x10011EA0 (scalar deleting destructor 0x10011E80)
    virtual ~CGuildWindow();

    // 0x10011EF0: the dialog (child of pParent), its handlers, the shard combo box and the
    // columns of both lists.
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x10012C80: enables "Query", the shard combo box and the name.
    void EnableQuery();
    // 0x10012180: the guild, its members and its alliance of the answer 0x8002 selector 8.
    void ReadGuildData(ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);       // 0x10012170 WM_SIZE
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);      // 0x10012CC0 "Query" (1001)

public:
    HWND    m_hShard;           // +7C  shard combo box (1045)
    HWND    m_hMemberList;      // +80  list 1072
    HWND    m_hAllianceList;    // +84  list 1073
};
