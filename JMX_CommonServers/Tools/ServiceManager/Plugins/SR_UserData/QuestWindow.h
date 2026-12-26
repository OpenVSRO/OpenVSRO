#pragma once

#include <string>

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// Page "QUEST" (dialog 105, 0xA0 bytes): the quests of a character on a shard (request 0x4002
// selector 5, answer 0x8002 selector 5). vftable 18 slots, of which only the destructor is
// replaced.
class CQuestWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10018080 (the two handles are not initialised)
    CQuestWindow();
    // 0x10018110 (scalar deleting destructor 0x100180F0)
    virtual ~CQuestWindow();

    // 0x100181A0: the dialog (child of pParent), its handlers, the list and the shard combo.
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x100188D0: enables the name, "Query" and the shard combo box.
    void EnableQuery();
    // 0x10018330: the answer 0x8002 selector 5.
    void ReadQuestList(ServerFramework::CMassiveMsg* pMassive);
    // 0x100187C0: the text of a quest status into m_strStatus (" <count> Times" appended for
    // status 4).
    const char* GetStatusText(BYTE byStatus, WORD wAchievementCount);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);       // 0x10018320 WM_SIZE
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);      // 0x10018910 "Query" (1001)

public:
    HWND        m_hShard;       // +7C  shard combo box (1045)
    HWND        m_hList;        // +80  quests (1075)
    std::string m_strStatus;    // +84  the last status text
};
