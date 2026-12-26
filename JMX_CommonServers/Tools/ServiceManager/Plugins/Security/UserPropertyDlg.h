#pragma once

#include <windows.h>

#include "ServerFramework/Win32Dialog.h"

#pragma pack(push, 1)
// An account of the console as _QueryUser gives it and 0x7401 / 0x7403 send it (0x206 bytes; the
// GlobalManager's SM_USER_RECORD). The hashes are 32 hex digits without terminator.
struct SEC_SMC_USER
{
    DWORD   dwID;                   // +0   serial
    char    szUserID[128];          // +4
    char    szPasswordMD5[32];      // +84
    char    szName[16];             // +A4
    char    szSSNumber1MD5[32];     // +B4
    char    szSSNumber2MD5[32];     // +D4
    char    szOrganization[128];    // +F4
    char    szRole[128];            // +174
    BYTE    byPrimaryGroup;         // +1F4 security group of the console
    BYTE    byContentGroup;         // +1F5 security group of the contents
    char    szGrantedIP[16];        // +1F6
};
#pragma pack(pop)

// What the dialog is for.
enum
{
    UP_MODE_ADD             = 0,    // every field
    UP_MODE_CHANGE_GROUP    = 1,    // the two security groups
    UP_MODE_CHANGE_PASSWORD = 2,    // the password and the second part of the SS number
};

// The dialog "User Property" (template 105; vftable 0x1007204C, 18 slots, 0x290 bytes). It
// replaces OnInitDialog (2) and OnOK (3) of CWin32Dialog. OK writes the fields into the account
// it was given (in place: the list's own record when editing) or into its own empty one.
class CUserPropertyDlg : public ServerFramework::CWin32Dialog
{
public:
    // 0x10003DE0: pUser NULL for a new account (the dialog's own, zeroed).
    CUserPropertyDlg(ServerFramework::CWindowBase* pParent, HINSTANCE hInstance, BYTE byMode,
                     SEC_SMC_USER* pUser);
    // 0x10003E90 (deleting 0x10003E70)
    virtual ~CUserPropertyDlg();

    // 0x10003EE0: the security groups into the two combo boxes; when editing, the account's
    // texts, the fields that cannot change disabled and its groups selected.
    virtual LRESULT OnInitDialog(WPARAM wParam, LPARAM lParam);     // 2
    // 0x10004270: checks the fields of the mode and writes them into the account (the password
    // and the SS numbers as MD5 hex digits); a message box and no close on an empty or too long
    // field or a password typed differently twice.
    virtual LRESULT OnOK(WPARAM wParam, LPARAM lParam);             // 3

public:
    BYTE            m_byMode;           // +7C
    SEC_SMC_USER    m_NewUser;          // +7D
    SEC_SMC_USER*   m_pUser;            // +284
    HWND            m_hPrimaryGroup;    // +288
    HWND            m_hContentGroup;    // +28C
};
