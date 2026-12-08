#pragma once

#include <windows.h>

// FileDialog.h: the dialog procedure of the file dialog (resource IDD_FILE_DIALOG 101), shown by
// IFileManager::ShowFileDialog (IFileManager.cpp). FileDialog.cpp also holds the file-local
// FillFileList 0x10001005 (WM_MEASUREITEM goes to CWin32ListCtrl::OnMeasureItem 0x1000FF62).

// 0x100013EA
INT_PTR CALLBACK DialogFunc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
