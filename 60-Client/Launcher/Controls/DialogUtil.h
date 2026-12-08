#pragma once

// 0x4317e0: PreTranslateMessage of the launcher's dialogs (CAgreement and CBSClientDlg share
// this one function): the Escape key is swallowed so that it does not close the dialog, every
// other message goes to CDialog::PreTranslateMessage of pDialog.
BOOL PreTranslateDialogMessage(CDialog* pDialog, MSG* pMsg);
