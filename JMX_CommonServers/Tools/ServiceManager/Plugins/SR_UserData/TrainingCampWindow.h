#pragma once

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// Page "TRAINING CAMP" (dialog 113, 0x88 bytes): the training camp (academy) of a character on a
// shard (request 0x4002 selector 12, answer 0x8002 selector 12): the camp, its members and the
// buff status rows. vftable 18 slots, of which only the destructor is replaced.
class CTrainingCampWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x1001ABB0
    CTrainingCampWindow();
    // 0x1001AC30 (scalar deleting destructor 0x1001AC10)
    virtual ~CTrainingCampWindow();

    // 0x1001AC80: the dialog (child of pParent), its handlers, the two lists and the shard combo.
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x1001B9B0: enables "Query", the shard combo box and the name.
    void EnableQuery();
    // 0x1001AF30: the answer 0x8002 selector 12.
    void ReadTrainingCampData(ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);       // 0x1001AF20 WM_SIZE
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);      // 0x1001B9F0 "Query" (1001)

public:
    HWND    m_hShard;           // +7C  shard combo box (1045)
    HWND    m_hMemberList;      // +80  members (1102)
    HWND    m_hBuffList;        // +84  buff status (1107)
};
