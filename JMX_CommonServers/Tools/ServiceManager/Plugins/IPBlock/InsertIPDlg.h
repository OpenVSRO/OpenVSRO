#pragma once

#include <windows.h>
#include <string>

#include "ServerFramework/Win32Dialog.h"
#include "resource.h"

// Controls of the dialog 102 that reuse the IDs of the dialog 101's buttons.
enum
{
    IDC_ISP_NAME    = IDC_COPY_TO_CLIPBOARD,    // 1008
    IDC_DESCRIPTION = IDC_QUERY,                // 1009
};

enum
{
    // Longest ISP name and description OK accepts.
    INSERT_IP_ISP_NAME_MAX      = 256,
    INSERT_IP_DESCRIPTION_MAX   = 512,
};

// "New IP Block" (vftable 0x1003AC0C, 18 slots, 0xF4 bytes): the modal dialog 102 with the first
// and last IP address of a range, an ISP name and a description. OK keeps the four texts. Only
// CMainWindow::InsertIP, which nothing calls, opens it.
class CInsertIPDlg : public ServerFramework::CWin32Dialog
{
public:
    // 0x10002040
    CInsertIPDlg();
    // 0x10002170 (deleting 0x10002150)
    virtual ~CInsertIPDlg();

    // 0x100012E0: clears both IP addresses and the kept IP texts.
    virtual LRESULT OnInitDialog(WPARAM wParam, LPARAM lParam);                     // 2
    // 0x10001370: keeps the texts; refuses an ISP name over 256 bytes or a description over
    // 512.
    virtual LRESULT OnOK(WPARAM wParam, LPARAM lParam);                             // 3

    // 0x10002110..0x10002140 (not referenced)
    const std::string& GetIPBegin() const;
    const std::string& GetIPEnd() const;
    const std::string& GetISPName() const;
    const std::string& GetDescription() const;

public:
    HWND        m_hIPBegin;         // +7C
    HWND        m_hIPEnd;           // +80
    std::string m_strIPBegin;       // +84 "a.b.c.d"
    std::string m_strIPEnd;         // +A0
    std::string m_strISPName;       // +BC
    std::string m_strDescription;   // +D8
};
