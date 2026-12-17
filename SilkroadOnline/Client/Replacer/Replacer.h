#pragma once

#include <afxwin.h>

// Replacer.h: the application of Replacer.exe, the small MFC dialog the launcher
// (Silkroad.exe) starts after a patch download. Its only window replaces the
// downloaded plain files with the ones in TempPath\Replace.pk, rewrites the client
// version in Media.pk2 and starts the client. Class names and layout are the
// original's (RTTI .?AVCReplacerApp@@ / .?AVCReplacerDlg@@).
class CReplacerApp : public CWinApp
{
public:
    CReplacerApp();

    virtual BOOL InitInstance();

    DECLARE_MESSAGE_MAP()
};

extern CReplacerApp theApp;
