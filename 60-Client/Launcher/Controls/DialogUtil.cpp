#include "Launcher/StdAfx.h"

#include "DialogUtil.h"

BOOL PreTranslateDialogMessage(CDialog* pDialog, MSG* pMsg)
{
    if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_ESCAPE)
        return TRUE;
    return pDialog->CDialog::PreTranslateMessage(pMsg);
}
