#include "Replacer.h"
#include "ReplacerDlg.h"

// Replacer.cpp: the application object. MFC wizard shape: one modal dialog, no
// document or frame.

CReplacerApp::CReplacerApp()
{
}

BEGIN_MESSAGE_MAP(CReplacerApp, CWinApp)
END_MESSAGE_MAP()

CReplacerApp theApp;

BOOL CReplacerApp::InitInstance()
{
    CReplacerDlg dlg;
    m_pMainWnd = &dlg;

    INT_PTR nResponse = dlg.DoModal();
    if (nResponse == IDOK)
    {
        // The dialog ended with OK (the process is being replaced by the client).
    }
    else if (nResponse == IDCANCEL)
    {
        // The dialog ended with Cancel.
    }

    return FALSE;
}
