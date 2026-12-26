#pragma once

#include <windows.h>
#include <string>

#include "ServerFramework/Win32Dialog.h"

// The login dialog (template IDD_LOGIN, vftable 0x494D9C, 0xD0 bytes): user ID, password and
// "SSNumber2"; the protocol version is shown read-only. WinMain hashes the password and
// SSNumber2 (MD5) for the login request.
class CLoginDlg : public ServerFramework::CWin32Dialog
{
public:
    // 0x403F50
    explicit CLoginDlg(HINSTANCE hInstance);
    // 0x404020 (deleting 0x404000)
    virtual ~CLoginDlg();

    // 0x404110: the protocol version (24) and the font of height 11.
    virtual LRESULT OnInitDialog(WPARAM wParam, LPARAM lParam);            // 2
    // 0x404150: keeps the three texts and closes the dialog with IDOK.
    virtual LRESULT OnOK(WPARAM wParam, LPARAM lParam);                    // 3

public:
    std::string m_strUserID;        // +7C
    std::string m_strPassword;      // +98
    std::string m_strSSNumber2;     // +B4
};
