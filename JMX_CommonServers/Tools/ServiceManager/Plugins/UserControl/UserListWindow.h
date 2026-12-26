#pragma once

#include <windows.h>
#include <string>

#include "ServerFramework/WindowBase.h"

// A user of the division manager's content user list, as 0xB200 sends it (0x3C bytes, operator
// new; the item data of its list row).
struct UC_CONTENT_USER
{
    DWORD       dwIP;           // +0   the bytes of the address in network order
    DWORD       dwJID;          // +4
    std::string strUserID;      // +8
    BYTE        byContentID;    // +24
    WORD        wShardID;       // +26
    BYTE        byIPType;       // +28  the "UserGrade" column (0..4)
    SYSTEMTIME  stLogin;        // +2A
};

// Control ID of the list view.
enum
{
    IDC_UC_USER_LIST    = 102,
};

// The list of the queried users (vftable 0x1006FFE4, 2 slots, 0x74 bytes): a report list view
// "SysListView32" made as a window object.
class CUserListWindow : public ServerFramework::CWindowBase
{
public:
    // 0x10004460
    CUserListWindow();
    // 0x100044E0 (deleting 0x100044C0)
    virtual ~CUserListWindow();

    // 0x10004530: the list view (child of hParent, ID 102) and its 7 columns.
    bool Create(HINSTANCE hInstance, HWND hParent);
    // 0x10004880: empties the list view.
    LRESULT DeleteAllItems();
    // 0x100048A0: a row for the user (the user is the item data).
    LRESULT AddUser(UC_CONTENT_USER* pUser);

public:
    int     m_nColumns;     // +70
};
