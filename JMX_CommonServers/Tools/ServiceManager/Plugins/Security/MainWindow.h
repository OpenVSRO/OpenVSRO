#pragma once

#include <windows.h>

#include "ServerFramework/WindowBase.h"
#include "Tools/ServiceManager/Framework/TabWindow.h"
#include "SecurityDescriptionWindow.h"
#include "UserSecurityGroupWindow.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

// The plugin's tab page (vftable 0x10071AC8, 2 slots, 0x80214 bytes): a window holding a tab
// window with the pages "User Security" and "Security Description". Each page keeps its own
// table of message handlers. The window class is "CSR_UserPunishment", as in SR_UserPunishment.dll
// (the class is registered in the plugin's own module, so the two do not clash).
class CMainWindow : public ServerFramework::CWindowBase
{
public:
    // 0x10001000
    CMainWindow();
    // 0x100010B0 (deleting 0x10001090)
    virtual ~CMainWindow();

    // 0x10001130: registers the window class (no cursor) and creates the window (child of
    // hParent), the tab window and the pages. The pages' creation is not checked.
    bool Create(HINSTANCE hInstance, HWND hParent);
    // 0x10001240: the description page's handler of the opcode, else the user page's. False
    // when neither has one.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x10001270 WM_SIZE
    LRESULT OnEraseBkgnd(WPARAM wParam, LPARAM lParam);     // 0x100012C0 WM_ERASEBKGND

public:
    CTabWindow                  m_TabWindow;        // +70
    CSecurityDescriptionWindow  m_Description;      // +100
    CUserSecurityGroupWindow    m_UserSecurity;     // +4018C
};
