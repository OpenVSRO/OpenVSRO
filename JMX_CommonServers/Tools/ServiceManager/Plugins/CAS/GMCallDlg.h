#pragma once

#include <windows.h>
#include <string>
#include <vector>

#include "ServerFramework/Win32Dialog.h"

// The window message the chat edit posts to its dialog for the Enter key (as "Send").
enum
{
    CAS_WM_GMCALL_SEND = WM_USER + 0x76,    // 0x476
};

// Longest chat line the dialog sends.
enum
{
    CAS_CHAT_TEXT_MAX = 100,
};

// The chat with a user of a GM call session (vftable 0x1007EE6C, 18 slots, 0xE4 bytes, operator
// new): the modeless dialog 110 "GM Call", without owner. It is created by CGMCallManager when
// the user accepts the call (0xB416), shows the chat (the GM's lines as "GM") and sends the GM's
// lines (0x7416 {2}); "Exit" or closing it ends the session (0x7416 {1}). It replaces the
// destructor and OnOK (slot 3) of CWin32Dialog.
class CGMCallDlg : public ServerFramework::CWin32Dialog
{
public:
    // 0x10004F20
    CGMCallDlg();
    // 0x10005090 (deleting 0x10005070)
    virtual ~CGMCallDlg();

    // 0x100032D0 (slot 3; "Exit" and WM_CLOSE of an open session): asks the division manager to
    // end the session (0x7416 {1, session}).
    virtual LRESULT OnOK(WPARAM wParam, LPARAM lParam);

    // 0x10002FF0: the dialog, its handlers, the chat edit's subclass, the title and the caption
    // with the shard and the character.
    bool Create();
    // 0x100034C0: "(time) who: text" at the end of the chat (who: "GM" or the character).
    void AddChat(bool bGM, const std::string& strText);
    // 0x100037D0: the session has ended: a message box, then the dialog closes itself.
    BOOL OnSessionClosed();
    // 0x10003800: the user accepted the call: the chat edit and "Send" on.
    HWND EnableChat();

    LRESULT OnClose(WPARAM wParam, LPARAM lParam);  // 0x10003280 WM_CLOSE
    LRESULT OnSend(WPARAM wParam, LPARAM lParam);   // 0x10003330 "Send", CAS_WM_GMCALL_SEND

public:
    HINSTANCE                   m_hDlgInstance;     // +7C   0x10005060
    HWND                        m_hChatLog;         // +80
    BYTE                        m_bClosed;          // +84   the session has ended
    DWORD                       m_dwCASSerial;      // +88   0 for a direct call (0x10005050,
                                                    //       0x10002EB0)
    BYTE                        m_b8C;              // +8C   1, never read
    DWORD                       m_dwSessionID;      // +90   -1 until registered (0x10005010,
                                                    //       0x10002EA0)
    DWORD                       m_dwJID;            // +94   the character's JID
    WORD                        m_wShardID;         // +98   0x10005020
    std::string                 m_strCharName;      // +9C   0x10005030
    std::string                 m_strChatLog;       // +B8
    std::vector<std::string>    m_vecChatLine;      // +D4   0x10005040
};
