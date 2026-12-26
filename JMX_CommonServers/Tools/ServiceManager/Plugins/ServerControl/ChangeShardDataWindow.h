#pragma once

#include <windows.h>
#include <string>

#include "ServerFramework/ServerBody.h"
#include "ServerFramework/Win32Dialog.h"

// What the dialog changes.
enum
{
    SC_CHANGE_SHARD_NAME        = 0,
    SC_CHANGE_SHARD_MAX_USER    = 1,
    // A shard name of the change request (0x7010) has at most this many characters.
    SC_SHARD_NAME_MAX           = 16,
};

// "Change Shard Data" (vftable 0x1005177C, 0xA4 bytes): the modal dialog 121 with the current
// name and maximum users of a shard and an edit field for the new value; only the field of the
// change asked for is enabled.
class CChangeShardDataWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10010AF0
    CChangeShardDataWindow(BYTE byChange, CERT_SHARD* pShard, HINSTANCE hInstance,
                           HWND hParent);
    // 0x10010BB0 (deleting 0x10010B90)
    virtual ~CChangeShardDataWindow();

    // 0x10010D70 (slot 2): the current values in both rows, the field of the change enabled,
    // selected and focused. 0.
    virtual LRESULT OnInitDialog(WPARAM wParam, LPARAM lParam);
    // 0x10010C40 (slot 3): takes both fields; closes the dialog unless the name is longer than
    // 16 characters or the maximum is 0.
    virtual LRESULT OnOK(WPARAM wParam, LPARAM lParam);

public:
    BYTE            m_byChange;         // +7C  SC_CHANGE_SHARD_*
    std::string     m_strName;          // +80  the new name (IDC 1009)
    WORD            m_wMaxUser;         // +9C  the new maximum (IDC 1010)
    CERT_SHARD*     m_pShard;           // +A0
};
