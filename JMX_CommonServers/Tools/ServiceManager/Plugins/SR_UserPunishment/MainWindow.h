#pragma once

#include <windows.h>

#include "ServerFramework/WindowBase.h"
#include "Tools/ServiceManager/Framework/TabWindow.h"
#include "PunishmentWindow.h"
#include "UserListWindow.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

// The plugin's tab page (vftable 0x10077ACC, 2 slots, 0x802A4 bytes): a window
// "CSR_UserPunishment" holding a tab window with the pages "UserList" and, with the permission
// "Punishment", "Punishment". Each page keeps its own table of message handlers.
class CMainWindow : public ServerFramework::CWindowBase
{
public:
    // 0x10001000
    CMainWindow();
    // 0x100010B0 (deleting 0x10001090)
    virtual ~CMainWindow();

    // 0x10001130: registers the window class "CSR_UserPunishment" (no cursor) and creates the
    // window (child of hParent), the tab window and the pages.
    bool Create(HINSTANCE hInstance, HWND hParent);
    // 0x10001260: the user list's handler of the opcode, else (with the permission) the
    // punishment page's. False when neither has one.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    // 0x10001240 (CSR_UserPunishment::Destroy): frees the accounts of the user list.
    void Destroy();

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x100012B0 WM_SIZE

public:
    CTabWindow          m_TabWindow;        // +70
    CUserListWindow     m_UserList;         // +100
    CPunishmentWindow   m_Punishment;       // +4018C
};
