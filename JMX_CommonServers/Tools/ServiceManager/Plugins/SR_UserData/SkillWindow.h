#pragma once

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// Page "SKILL & MASTERY" (dialog 106, 0x88 bytes): the skills and masteries of a character name
// on a shard (request 0x4002 selector 6 over the relay 0x7203, answer 0x8002 selector 6).
// 18 slots, of which only the destructor is replaced.
class CSkillWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10019F60
    CSkillWindow();
    // 0x10019FE0 (scalar deleting destructor 0x10019FC0)
    virtual ~CSkillWindow();

    // 0x1001A030: the dialog (child of pParent), its lists, handlers and the shard combo box.
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x1001A9D0: enables the name and "Query" (the shard combo box is never disabled).
    void EnableQuery();
    // 0x1001A4C0: the skills and masteries of the answer 0x8002 selector 6.
    void ReadSkillList(ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);       // 0x1001A1C0 WM_SIZE
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);      // 0x1001A1D0 "Query" (1001)

    // 0x1001A380: LVM_SORTITEMSEX callback; the numbers (atol) of the column of both items.
    static int CALLBACK CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);

public:
    HWND    m_hShard;           // +7C  shard combo box (1045)
    HWND    m_hMasteryList;     // +80  list 1055: the masteries ("Description")
    HWND    m_hSkillList;       // +84  list 1056: the skills ("Mastery" = ID, "Description")
};
