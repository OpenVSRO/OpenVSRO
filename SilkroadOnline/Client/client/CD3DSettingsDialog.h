#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "CD3DSettings.h"

class CD3DEnumeration;

// CD3DSettingsDialog (no vtable, no RTTI; class name as in the DirectX 9 SDK sample framework,
// d3dsettings.h / d3dsettings.cpp). sizeof 0x74 (CD3DApplication::UserSelectNewDevice keeps one in a
// 0x74-byte stack frame). The modal device-settings dialog (dialog resource 0x90) that lets the user
// pick an adapter / device / windowed or fullscreen mode / formats / multisampling / vertex processing /
// present interval. It edits its own copy of the settings and hands them back on IDOK. The client links
// the SDK code unchanged (index rows lib:d3dutil plus the change handlers indexed as free functions).
//
// Combo box control ids of the dialog resource (SDK resource.h): see the IDC_* constants in the .cpp.
class CD3DSettingsDialog
{
public:
    // 0xBB4E50: s_pSettingsDialog = this, keep the enumeration, copy the settings.
    CD3DSettingsDialog(CD3DEnumeration* pEnumeration, CD3DSettings* pSettings);

    // 0xBB6220: DialogBoxParam(resource 0x90, parent hWndParent); IDOK when the user accepted.
    INT_PTR ShowDialog(HWND hWndParent);
    // 0xBB5F40: the dialog procedure (WM_INITDIALOG fills the adapter combo; WM_COMMAND dispatches the
    // combo-change handlers and IDOK / IDCANCEL).
    INT_PTR DialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

    // Inlined by the callers (out-of-line copy 0xBB08F0, unreferenced): the edited settings.
    void GetFinalSettings(CD3DSettings* pSettings) { *pSettings = m_d3dSettings; }

private:
    // 0xBB6210: the DLGPROC handed to DialogBoxParam: forwards to s_pSettingsDialog->DialogProc.
    static INT_PTR CALLBACK DialogProcHelper(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

    // Combo box helpers.
    // 0xBB4E80: add a string with its item data.
    void ComboBoxAdd(int id, void* pData, LPCTSTR pstrDesc);
    // 0xBB5170: select the first item whose data is pData (and post CBN_SELCHANGE).
    void ComboBoxSelect(int id, void* pData);
    // 0xBB4EC0: select item index (and post CBN_SELCHANGE).
    void ComboBoxSelectIndex(int id, int index);
    // 0xBB4F10: the selected item's data, NULL when nothing is selected.
    void* ComboBoxSelected(int id);
    // 0xBB4F50: an item is selected.
    bool ComboBoxSomethingSelected(int id);
    // 0xBB4F80: the item count.
    UINT ComboBoxCount(int id);
    // 0xBB4FB0: remove every item.
    void ComboBoxClear(int id);
    // 0xBB4FE0: an item's text is pstrText (items of 200 characters or more are skipped).
    bool ComboBoxContainsText(int id, LPCTSTR pstrText);

    // Change handlers (one per control; each refills the dependent controls).
    void AdapterChanged();                    // 0xBB5200
    void DeviceChanged();                     // 0xBB5E50
    void WindowedFullscreenChanged();         // 0xBB52D0
    void AdapterFormatChanged();              // 0xBB5560
    void ResolutionChanged();                 // 0xBB57D0
    void RefreshRateChanged();                // 0xBB5090
    void BackBufferFormatChanged();           // 0xBB5930
    void DepthStencilBufferFormatChanged();   // 0xBB5BB0
    void MultisampleTypeChanged();            // 0xBB5CD0
    void MultisampleQualityChanged();         // 0xBB5DF0
    void VertexProcessingChanged();           // 0xBB5E10
    void PresentIntervalChanged();            // 0xBB5E30

public:
    HWND             m_hDlg;           // +0x00 set by WM_INITDIALOG
    CD3DEnumeration* m_pEnumeration;   // +0x04
    CD3DSettings     m_d3dSettings;    // +0x08
};

C_ASSERT(offsetof(CD3DSettingsDialog, m_pEnumeration) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CD3DSettingsDialog, m_d3dSettings) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(sizeof(CD3DSettingsDialog) == (sizeof(void*) == 8 ? 160 : 0x74));
