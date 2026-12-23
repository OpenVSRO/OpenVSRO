#pragma once

#include <afxwin.h>
#include "resource.h"

// ReplacerDlg.h: the dialog of Replacer.exe. MFC wizard shape (system-menu About
// box, icon, timer) with the replacement procedure the timer runs once.
// The command line it receives from the launcher is
// "<launcher exe> <launcher handle> <new version> <client path>".
class CReplacerDlg : public CDialog
{
public:
    CReplacerDlg(CWnd* pParent = NULL);

    enum { IDD = IDD_REPLACER_DIALOG };

    // 0x404680: parses the command line, applies TempPath\Replace.pk, rewrites
    // the version in Media.pk2 and starts the launcher named by the first token. Always 0 (OnTimer then
    // closes the dialog).
    int Replace(char* pszCmdLine);
    // 0x402500: hides the window, shows "Update failed with error_code[<code>]"
    // and closes the dialog.
    void Fail(int nErrorCode);
    // 0x402460: a missing or one-character parameter fails with code 3 (the
    // closing window does not stop the caller, which goes on parsing).
    void Fail(const char* pszParam);
    // 0x401D20: 1 when pszPath can be found, else 0.
    int FileExists(const char* pszPath);

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();

    afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
    afx_msg void OnTimer(UINT_PTR nIDEvent);

    DECLARE_MESSAGE_MAP()

private:
    HICON m_hIcon;
};

// 0x403980: writes the Blowfish-encrypted version text into Media.pk2 (entry
// SV.T, key "SILKROAD" - the first 8 bytes of "SILKROADVERSION"). TRUE on success.
BOOL SaveUpdatedVersion(const char* pszDir, WORD wVersion);
