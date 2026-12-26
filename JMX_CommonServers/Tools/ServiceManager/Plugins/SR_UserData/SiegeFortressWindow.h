#pragma once

#include "ServerFramework/Win32Dialog.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// Page "Siege Fortress" (dialog 114, 0x94 bytes): a fortress of a shard with its owner guild's
// members of siege authority, guard towers, hired NPCs and siege requests (request 0x4010
// {BYTE 1, DWORD fortress ID} over the relay 0x7203, answer 0x8010 kind 1). 18 slots, of which
// only the destructor is replaced. The last member of CMainWindow (+0x406C0; CMainWindow is
// 0x40754 bytes and CSR_UserData 0x40758: the next global of the original is 0x10140B88).
class CSiegeFortressWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10018C70
    CSiegeFortressWindow();
    // 0x10018CF0 (scalar deleting destructor 0x10018CD0)
    virtual ~CSiegeFortressWindow();

    // 0x10018D40: the dialog (child of pParent), its handlers, the four lists, the shard combo
    // box and the fortress combo box (the fortresses in service of the reference data).
    bool Create(HINSTANCE hInstance, ServerFramework::CWindowBase* pParent);
    // 0x10019A50: enables "Query", the shard and the fortress combo boxes.
    void EnableQuery();
    // 0x10019110: the fortress of the answer 0x8010 kind 1.
    void ReadSiegeData(ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);       // 0x10019100 WM_SIZE
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);      // 0x10019A90 "Query" (1001)

public:
    HWND    m_hShard;           // +7C  shard combo box (1045)
    HWND    m_hFortress;        // +80  fortress combo box (1113)
    HWND    m_hMemberList;      // +84  list 1121: members of siege authority
    HWND    m_hStructList;      // +88  list 1120: guard towers
    HWND    m_hNPCList;         // +8C  list 1122: hired NPCs
    HWND    m_hRequestList;     // +90  list 1123: siege requests
};
