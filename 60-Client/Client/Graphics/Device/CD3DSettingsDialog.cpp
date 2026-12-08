#include "CD3DSettingsDialog.h"
#include "CD3DEnumeration.h"
#include "D3DAdapterInfo.h"
#include "D3DDeviceInfo.h"
#include "D3DDeviceCombo.h"
#include "DXUtil.h"            // DXUtil_ConvertAnsiStringToGenericCch, D3DUtil_*ToString
#include <stdio.h>             // _snprintf_s
#include <basetsd.h>           // PtrToUlong, ULongToPtr

// The DirectX 9 SDK sample framework's device-settings dialog (d3dsettings.cpp) as the client links it.

namespace
{
    // Dialog resource and control ids (SDK resource.h).
    const int IDD_SELECTDEVICE                   = 0x90;
    const int IDC_DEVICE_COMBO                   = 1000;
    const int IDC_ADAPTER_COMBO                  = 1002;
    const int IDC_ADAPTERFORMAT_COMBO            = 1003;
    const int IDC_RESOLUTION_COMBO               = 1004;
    const int IDC_MULTISAMPLE_COMBO              = 1005;
    const int IDC_REFRESHRATE_COMBO              = 1006;
    const int IDC_BACKBUFFERFORMAT_COMBO         = 1007;
    const int IDC_DEPTHSTENCILBUFFERFORMAT_COMBO = 1008;
    const int IDC_VERTEXPROCESSING_COMBO         = 1009;
    const int IDC_PRESENTINTERVAL_COMBO          = 1010;
    const int IDC_MULTISAMPLE_QUALITY_COMBO      = 1011;
    const int IDC_WINDOW                         = 1016;
    const int IDC_FULLSCREEN                     = 1018;

    // 0x011114A4: the dialog the DLGPROC forwards to (set by the constructor).
    CD3DSettingsDialog* s_pSettingsDialog = NULL;

    // 0xBB4DC0 (file static of d3dsettings.cpp).
    LPCTSTR VertexProcessingTypeToString(VERTEXPROCESSING_TYPE vpt)
    {
        switch ( vpt )
        {
        case SOFTWARE_VP:      return TEXT("SOFTWARE_VP");
        case MIXED_VP:         return TEXT("MIXED_VP");
        case HARDWARE_VP:      return TEXT("HARDWARE_VP");
        case PURE_HARDWARE_VP: return TEXT("PURE_HARDWARE_VP");
        default:               return TEXT("Unknown VertexProcessingType");
        }
    }

    // The combo item text of a display-mode resolution: "W by H" (49 characters at most).
    void FormatResolution(TCHAR (&strResolution)[50], UINT nWidth, UINT nHeight)
    {
        _snprintf_s(strResolution, 50, 50, TEXT("%d by %d"), nWidth, nHeight);
        strResolution[49] = 0;
    }

    // The combo item text of a refresh rate: "N Hz", or "Default Rate" for 0.
    void FormatRefreshRate(TCHAR (&strRefreshRate)[50], UINT nRefreshRate)
    {
        if ( nRefreshRate == 0 )
            lstrcpy(strRefreshRate, TEXT("Default Rate"));
        else
            _snprintf_s(strRefreshRate, 50, 50, TEXT("%d Hz"), nRefreshRate);
        strRefreshRate[49] = 0;
    }
}

// 0xBB4E50
CD3DSettingsDialog::CD3DSettingsDialog(CD3DEnumeration* pEnumeration, CD3DSettings* pSettings)
{
    s_pSettingsDialog = this;
    m_pEnumeration = pEnumeration;
    m_d3dSettings = *pSettings;
    // m_hDlg stays unset until WM_INITDIALOG.
}

// 0xBB6220
INT_PTR CD3DSettingsDialog::ShowDialog(HWND hWndParent)
{
    return DialogBoxParam(NULL, MAKEINTRESOURCE(IDD_SELECTDEVICE), hWndParent, DialogProcHelper, 0);
}

// 0xBB6210
INT_PTR CALLBACK CD3DSettingsDialog::DialogProcHelper(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    return s_pSettingsDialog->DialogProc(hDlg, msg, wParam, lParam);
}

// 0xBB5F40
INT_PTR CD3DSettingsDialog::DialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM /*lParam*/)
{
    switch ( msg )
    {
    case WM_INITDIALOG:
    {
        m_hDlg = hDlg;

        // Fill the adapter combo; selecting the adapter cascades through the other controls.
        for ( UINT iai = 0; iai < m_pEnumeration->m_pAdapterInfoList->Count(); iai++ )
        {
            D3DAdapterInfo* pAdapterInfo = (D3DAdapterInfo*)m_pEnumeration->m_pAdapterInfoList->GetPtr(iai);
            TCHAR strDescription[512];
            DXUtil_ConvertAnsiStringToGenericCch(strDescription, pAdapterInfo->AdapterIdentifier.Description, 512);
            ComboBoxAdd(IDC_ADAPTER_COMBO, pAdapterInfo, strDescription);
            if ( (UINT)pAdapterInfo->AdapterOrdinal == m_d3dSettings.AdapterOrdinal() )
                ComboBoxSelect(IDC_ADAPTER_COMBO, pAdapterInfo);
        }
        if ( !ComboBoxSomethingSelected(IDC_ADAPTER_COMBO) && ComboBoxCount(IDC_ADAPTER_COMBO) > 0 )
            ComboBoxSelectIndex(IDC_ADAPTER_COMBO, 0);
        return TRUE;
    }

    case WM_COMMAND:
        switch ( LOWORD(wParam) )
        {
        case IDOK:
            EndDialog(hDlg, IDOK);
            break;
        case IDCANCEL:
            EndDialog(hDlg, IDCANCEL);
            break;
        case IDC_ADAPTER_COMBO:
            if ( CBN_SELCHANGE == HIWORD(wParam) )
                AdapterChanged();
            break;
        case IDC_DEVICE_COMBO:
            if ( CBN_SELCHANGE == HIWORD(wParam) )
                DeviceChanged();
            break;
        case IDC_ADAPTERFORMAT_COMBO:
            if ( CBN_SELCHANGE == HIWORD(wParam) )
                AdapterFormatChanged();
            break;
        case IDC_RESOLUTION_COMBO:
            if ( CBN_SELCHANGE == HIWORD(wParam) )
                ResolutionChanged();
            break;
        case IDC_REFRESHRATE_COMBO:
            if ( CBN_SELCHANGE == HIWORD(wParam) )
                RefreshRateChanged();
            break;
        case IDC_BACKBUFFERFORMAT_COMBO:
            if ( CBN_SELCHANGE == HIWORD(wParam) )
                BackBufferFormatChanged();
            break;
        case IDC_DEPTHSTENCILBUFFERFORMAT_COMBO:
            if ( CBN_SELCHANGE == HIWORD(wParam) )
                DepthStencilBufferFormatChanged();
            break;
        case IDC_MULTISAMPLE_COMBO:
            if ( CBN_SELCHANGE == HIWORD(wParam) )
                MultisampleTypeChanged();
            break;
        case IDC_MULTISAMPLE_QUALITY_COMBO:
            if ( CBN_SELCHANGE == HIWORD(wParam) )
                MultisampleQualityChanged();
            break;
        case IDC_VERTEXPROCESSING_COMBO:
            if ( CBN_SELCHANGE == HIWORD(wParam) )
                VertexProcessingChanged();
            break;
        case IDC_PRESENTINTERVAL_COMBO:
            if ( CBN_SELCHANGE == HIWORD(wParam) )
                PresentIntervalChanged();
            break;
        case IDC_WINDOW:
        case IDC_FULLSCREEN:
            WindowedFullscreenChanged();
            break;
        }
        return TRUE;

    default:
        return FALSE;
    }
}

// 0xBB4E80
void CD3DSettingsDialog::ComboBoxAdd(int id, void* pData, LPCTSTR pstrDesc)
{
    HWND hwndCtrl = GetDlgItem(m_hDlg, id);
    DWORD dwItem = (DWORD)SendMessage(hwndCtrl, CB_ADDSTRING, 0, (LPARAM)pstrDesc);
    SendMessage(hwndCtrl, CB_SETITEMDATA, dwItem, (LPARAM)pData);
}

// 0xBB5170
void CD3DSettingsDialog::ComboBoxSelect(int id, void* pData)
{
    HWND hwndCtrl = GetDlgItem(m_hDlg, id);
    UINT count = ComboBoxCount(id);
    for ( UINT iItem = 0; iItem < count; iItem++ )
    {
        if ( (void*)SendMessage(hwndCtrl, CB_GETITEMDATA, iItem, 0) == pData )
        {
            SendMessage(hwndCtrl, CB_SETCURSEL, iItem, 0);
            PostMessage(m_hDlg, WM_COMMAND, MAKEWPARAM(id, CBN_SELCHANGE), (LPARAM)hwndCtrl);
            return;
        }
    }
}

// 0xBB4EC0
void CD3DSettingsDialog::ComboBoxSelectIndex(int id, int index)
{
    HWND hwndCtrl = GetDlgItem(m_hDlg, id);
    SendMessage(hwndCtrl, CB_SETCURSEL, index, 0);
    PostMessage(m_hDlg, WM_COMMAND, MAKEWPARAM(id, CBN_SELCHANGE), (LPARAM)hwndCtrl);
}

// 0xBB4F10
void* CD3DSettingsDialog::ComboBoxSelected(int id)
{
    HWND hwndCtrl = GetDlgItem(m_hDlg, id);
    int index = (int)SendMessage(hwndCtrl, CB_GETCURSEL, 0, 0);
    if ( index < 0 )
        return NULL;
    return (void*)SendMessage(hwndCtrl, CB_GETITEMDATA, index, 0);
}

// 0xBB4F50
bool CD3DSettingsDialog::ComboBoxSomethingSelected(int id)
{
    HWND hwndCtrl = GetDlgItem(m_hDlg, id);
    int index = (int)SendMessage(hwndCtrl, CB_GETCURSEL, 0, 0);
    return index >= 0;
}

// 0xBB4F80
UINT CD3DSettingsDialog::ComboBoxCount(int id)
{
    HWND hwndCtrl = GetDlgItem(m_hDlg, id);
    return (UINT)SendMessage(hwndCtrl, CB_GETCOUNT, 0, 0);
}

// 0xBB4FB0
void CD3DSettingsDialog::ComboBoxClear(int id)
{
    HWND hwndCtrl = GetDlgItem(m_hDlg, id);
    SendMessage(hwndCtrl, CB_RESETCONTENT, 0, 0);
}

// 0xBB4FE0
bool CD3DSettingsDialog::ComboBoxContainsText(int id, LPCTSTR pstrText)
{
    TCHAR strItem[200];
    HWND hwndCtrl = GetDlgItem(m_hDlg, id);
    UINT numItems = ComboBoxCount(id);
    for ( UINT index = 0; index < numItems; index++ )
    {
        // The client's copy compares the length signed (the SDK text skips "> 199" unsigned).
        if ( SendMessage(hwndCtrl, CB_GETLBTEXTLEN, index, 0) >= 200 )
            continue;
        SendMessage(hwndCtrl, CB_GETLBTEXT, index, (LPARAM)strItem);
        if ( lstrcmp(strItem, pstrText) == 0 )
            return true;
    }
    return false;
}

// 0xBB5200: refill the device combo for the selected adapter.
void CD3DSettingsDialog::AdapterChanged()
{
    D3DAdapterInfo* pAdapterInfo = (D3DAdapterInfo*)ComboBoxSelected(IDC_ADAPTER_COMBO);
    if ( pAdapterInfo == NULL )
        return;

    m_d3dSettings.SetAdapterInfo(pAdapterInfo);

    ComboBoxClear(IDC_DEVICE_COMBO);
    for ( UINT idi = 0; idi < pAdapterInfo->pDeviceInfoList->Count(); idi++ )
    {
        D3DDeviceInfo* pDeviceInfo = (D3DDeviceInfo*)pAdapterInfo->pDeviceInfoList->GetPtr(idi);
        ComboBoxAdd(IDC_DEVICE_COMBO, pDeviceInfo, D3DUtil_D3DDevTypeToString(pDeviceInfo->DeviceType));
        if ( pDeviceInfo->DeviceType == m_d3dSettings.DevType() )
            ComboBoxSelect(IDC_DEVICE_COMBO, pDeviceInfo);
    }
    if ( !ComboBoxSomethingSelected(IDC_DEVICE_COMBO) && ComboBoxCount(IDC_DEVICE_COMBO) > 0 )
        ComboBoxSelectIndex(IDC_DEVICE_COMBO, 0);
}

// 0xBB5E50: enable the windowed / fullscreen radio buttons the device supports, check one, and
// refill the mode-dependent controls.
void CD3DSettingsDialog::DeviceChanged()
{
    D3DDeviceInfo* pDeviceInfo = (D3DDeviceInfo*)ComboBoxSelected(IDC_DEVICE_COMBO);
    if ( pDeviceInfo == NULL )
        return;

    m_d3dSettings.SetDeviceInfo(pDeviceInfo);

    bool bHasWindowedDeviceCombo = false;
    bool bHasFullscreenDeviceCombo = false;
    for ( UINT idc = 0; idc < pDeviceInfo->pDeviceComboList->Count(); idc++ )
    {
        D3DDeviceCombo* pDeviceCombo = (D3DDeviceCombo*)pDeviceInfo->pDeviceComboList->GetPtr(idc);
        if ( (BYTE)pDeviceCombo->IsWindowed )   // only the low byte is written
            bHasWindowedDeviceCombo = true;
        else
            bHasFullscreenDeviceCombo = true;
    }
    EnableWindow(GetDlgItem(m_hDlg, IDC_WINDOW), bHasWindowedDeviceCombo);
    EnableWindow(GetDlgItem(m_hDlg, IDC_FULLSCREEN), bHasFullscreenDeviceCombo);
    if ( m_d3dSettings.IsWindowed && bHasWindowedDeviceCombo )
        CheckRadioButton(m_hDlg, IDC_WINDOW, IDC_FULLSCREEN, IDC_WINDOW);
    else
        CheckRadioButton(m_hDlg, IDC_WINDOW, IDC_FULLSCREEN, IDC_FULLSCREEN);
    WindowedFullscreenChanged();
}

// 0xBB52D0: windowed: the adapter format / resolution / refresh rate are the desktop mode's (disabled);
// fullscreen: refill the adapter formats of the device's fullscreen combos.
void CD3DSettingsDialog::WindowedFullscreenChanged()
{
    D3DAdapterInfo* pAdapterInfo = (D3DAdapterInfo*)ComboBoxSelected(IDC_ADAPTER_COMBO);
    D3DDeviceInfo* pDeviceInfo = (D3DDeviceInfo*)ComboBoxSelected(IDC_DEVICE_COMBO);
    if ( pAdapterInfo == NULL || pDeviceInfo == NULL )
        return;

    if ( IsDlgButtonChecked(m_hDlg, IDC_WINDOW) )
    {
        m_d3dSettings.IsWindowed = true;
        m_d3dSettings.pWindowed_AdapterInfo = pAdapterInfo;
        m_d3dSettings.pWindowed_DeviceInfo = pDeviceInfo;

        // Adapter format: the desktop format only.
        ComboBoxClear(IDC_ADAPTERFORMAT_COMBO);
        ComboBoxAdd(IDC_ADAPTERFORMAT_COMBO, ULongToPtr(m_d3dSettings.Windowed_DisplayMode.Format),
                    D3DUtil_D3DFormatToString(m_d3dSettings.Windowed_DisplayMode.Format));
        ComboBoxSelectIndex(IDC_ADAPTERFORMAT_COMBO, 0);
        EnableWindow(GetDlgItem(m_hDlg, IDC_ADAPTERFORMAT_COMBO), FALSE);

        // Resolution: the desktop size only.
        DWORD dwResolutionData = MAKELONG(m_d3dSettings.Windowed_DisplayMode.Width,
                                          m_d3dSettings.Windowed_DisplayMode.Height);
        TCHAR strResolution[50];
        FormatResolution(strResolution, m_d3dSettings.Windowed_DisplayMode.Width,
                         m_d3dSettings.Windowed_DisplayMode.Height);
        ComboBoxClear(IDC_RESOLUTION_COMBO);
        ComboBoxAdd(IDC_RESOLUTION_COMBO, ULongToPtr(dwResolutionData), strResolution);
        ComboBoxSelectIndex(IDC_RESOLUTION_COMBO, 0);
        EnableWindow(GetDlgItem(m_hDlg, IDC_RESOLUTION_COMBO), FALSE);

        // Refresh rate: the desktop rate only.
        TCHAR strRefreshRate[50];
        FormatRefreshRate(strRefreshRate, m_d3dSettings.Windowed_DisplayMode.RefreshRate);
        ComboBoxClear(IDC_REFRESHRATE_COMBO);
        ComboBoxAdd(IDC_REFRESHRATE_COMBO, ULongToPtr(m_d3dSettings.Windowed_DisplayMode.RefreshRate), strRefreshRate);
        ComboBoxSelectIndex(IDC_REFRESHRATE_COMBO, 0);
        EnableWindow(GetDlgItem(m_hDlg, IDC_REFRESHRATE_COMBO), FALSE);
    }
    else
    {
        m_d3dSettings.IsWindowed = false;
        m_d3dSettings.pFullscreen_AdapterInfo = pAdapterInfo;
        m_d3dSettings.pFullscreen_DeviceInfo = pDeviceInfo;

        // Adapter formats of the device's fullscreen combos.
        ComboBoxClear(IDC_ADAPTERFORMAT_COMBO);
        for ( UINT idc = 0; idc < pDeviceInfo->pDeviceComboList->Count(); idc++ )
        {
            D3DDeviceCombo* pDeviceCombo = (D3DDeviceCombo*)pDeviceInfo->pDeviceComboList->GetPtr(idc);
            if ( (BYTE)pDeviceCombo->IsWindowed )
                continue;
            D3DFORMAT adapterFormat = pDeviceCombo->AdapterFormat;
            if ( !ComboBoxContainsText(IDC_ADAPTERFORMAT_COMBO, D3DUtil_D3DFormatToString(adapterFormat)) )
            {
                ComboBoxAdd(IDC_ADAPTERFORMAT_COMBO, ULongToPtr(adapterFormat), D3DUtil_D3DFormatToString(adapterFormat));
                if ( adapterFormat == m_d3dSettings.Fullscreen_DisplayMode.Format )
                    ComboBoxSelect(IDC_ADAPTERFORMAT_COMBO, ULongToPtr(adapterFormat));
            }
        }
        if ( !ComboBoxSomethingSelected(IDC_ADAPTERFORMAT_COMBO) && ComboBoxCount(IDC_ADAPTERFORMAT_COMBO) > 0 )
            ComboBoxSelectIndex(IDC_ADAPTERFORMAT_COMBO, 0);

        EnableWindow(GetDlgItem(m_hDlg, IDC_ADAPTERFORMAT_COMBO), TRUE);
        EnableWindow(GetDlgItem(m_hDlg, IDC_RESOLUTION_COMBO), TRUE);
        EnableWindow(GetDlgItem(m_hDlg, IDC_REFRESHRATE_COMBO), TRUE);
    }
}

// 0xBB5560: fullscreen: refill the resolutions of the adapter format; then the back-buffer formats of
// the matching device combos.
void CD3DSettingsDialog::AdapterFormatChanged()
{
    if ( !IsDlgButtonChecked(m_hDlg, IDC_WINDOW) )
    {
        D3DAdapterInfo* pAdapterInfo = (D3DAdapterInfo*)ComboBoxSelected(IDC_ADAPTER_COMBO);
        D3DFORMAT adapterFormat = (D3DFORMAT)PtrToUlong(ComboBoxSelected(IDC_ADAPTERFORMAT_COMBO));
        m_d3dSettings.Fullscreen_DisplayMode.Format = adapterFormat;

        ComboBoxClear(IDC_RESOLUTION_COMBO);
        for ( UINT idm = 0; idm < pAdapterInfo->pDisplayModeList->Count(); idm++ )
        {
            D3DDISPLAYMODE displayMode = *(D3DDISPLAYMODE*)pAdapterInfo->pDisplayModeList->GetPtr(idm);
            if ( displayMode.Format != adapterFormat )
                continue;
            DWORD dwResolutionData = MAKELONG(displayMode.Width, displayMode.Height);
            TCHAR strResolution[50];
            FormatResolution(strResolution, displayMode.Width, displayMode.Height);
            if ( !ComboBoxContainsText(IDC_RESOLUTION_COMBO, strResolution) )
            {
                ComboBoxAdd(IDC_RESOLUTION_COMBO, ULongToPtr(dwResolutionData), strResolution);
                if ( m_d3dSettings.Fullscreen_DisplayMode.Width == displayMode.Width &&
                     m_d3dSettings.Fullscreen_DisplayMode.Height == displayMode.Height )
                {
                    ComboBoxSelect(IDC_RESOLUTION_COMBO, ULongToPtr(dwResolutionData));
                }
            }
        }
        if ( !ComboBoxSomethingSelected(IDC_RESOLUTION_COMBO) && ComboBoxCount(IDC_RESOLUTION_COMBO) > 0 )
            ComboBoxSelectIndex(IDC_RESOLUTION_COMBO, 0);
    }

    // Back-buffer formats of the device combos of this mode and adapter format.
    D3DDeviceInfo* pDeviceInfo = (D3DDeviceInfo*)ComboBoxSelected(IDC_DEVICE_COMBO);
    if ( pDeviceInfo == NULL )
        return;
    ComboBoxClear(IDC_BACKBUFFERFORMAT_COMBO);
    for ( UINT idc = 0; idc < pDeviceInfo->pDeviceComboList->Count(); idc++ )
    {
        D3DDeviceCombo* pDeviceCombo = (D3DDeviceCombo*)pDeviceInfo->pDeviceComboList->GetPtr(idc);
        if ( (BYTE)pDeviceCombo->IsWindowed == (BYTE)m_d3dSettings.IsWindowed &&
             pDeviceCombo->AdapterFormat == m_d3dSettings.DisplayMode().Format )
        {
            if ( !ComboBoxContainsText(IDC_BACKBUFFERFORMAT_COMBO, D3DUtil_D3DFormatToString(pDeviceCombo->BackBufferFormat)) )
            {
                ComboBoxAdd(IDC_BACKBUFFERFORMAT_COMBO, ULongToPtr(pDeviceCombo->BackBufferFormat),
                            D3DUtil_D3DFormatToString(pDeviceCombo->BackBufferFormat));
                if ( pDeviceCombo->BackBufferFormat == m_d3dSettings.BackBufferFormat() )
                    ComboBoxSelect(IDC_BACKBUFFERFORMAT_COMBO, ULongToPtr(pDeviceCombo->BackBufferFormat));
            }
        }
    }
    if ( !ComboBoxSomethingSelected(IDC_BACKBUFFERFORMAT_COMBO) && ComboBoxCount(IDC_BACKBUFFERFORMAT_COMBO) > 0 )
        ComboBoxSelectIndex(IDC_BACKBUFFERFORMAT_COMBO, 0);
}

// 0xBB57D0: fullscreen: take the resolution and refill the refresh rates of that mode.
void CD3DSettingsDialog::ResolutionChanged()
{
    if ( m_d3dSettings.IsWindowed )
        return;

    D3DAdapterInfo* pAdapterInfo = (D3DAdapterInfo*)ComboBoxSelected(IDC_ADAPTER_COMBO);
    if ( pAdapterInfo == NULL )
        return;

    DWORD dwResolutionData = PtrToUlong(ComboBoxSelected(IDC_RESOLUTION_COMBO));
    UINT width = LOWORD(dwResolutionData);
    UINT height = HIWORD(dwResolutionData);
    m_d3dSettings.Fullscreen_DisplayMode.Width = width;
    m_d3dSettings.Fullscreen_DisplayMode.Height = height;

    D3DFORMAT adapterFormat = (D3DFORMAT)PtrToUlong(ComboBoxSelected(IDC_ADAPTERFORMAT_COMBO));
    ComboBoxClear(IDC_REFRESHRATE_COMBO);
    for ( UINT idm = 0; idm < pAdapterInfo->pDisplayModeList->Count(); idm++ )
    {
        D3DDISPLAYMODE displayMode = *(D3DDISPLAYMODE*)pAdapterInfo->pDisplayModeList->GetPtr(idm);
        if ( displayMode.Format == adapterFormat && displayMode.Width == width && displayMode.Height == height )
        {
            TCHAR strRefreshRate[50];
            FormatRefreshRate(strRefreshRate, displayMode.RefreshRate);
            if ( !ComboBoxContainsText(IDC_REFRESHRATE_COMBO, strRefreshRate) )
            {
                ComboBoxAdd(IDC_REFRESHRATE_COMBO, ULongToPtr(displayMode.RefreshRate), strRefreshRate);
                if ( m_d3dSettings.Fullscreen_DisplayMode.RefreshRate == displayMode.RefreshRate )
                    ComboBoxSelect(IDC_REFRESHRATE_COMBO, ULongToPtr(displayMode.RefreshRate));
            }
        }
    }
    if ( !ComboBoxSomethingSelected(IDC_REFRESHRATE_COMBO) && ComboBoxCount(IDC_REFRESHRATE_COMBO) > 0 )
        ComboBoxSelectIndex(IDC_REFRESHRATE_COMBO, 0);
}

// 0xBB5090: fullscreen: take the refresh rate.
void CD3DSettingsDialog::RefreshRateChanged()
{
    if ( m_d3dSettings.IsWindowed )
        return;
    m_d3dSettings.Fullscreen_DisplayMode.RefreshRate = PtrToUlong(ComboBoxSelected(IDC_REFRESHRATE_COMBO));
}

// 0xBB5930: pick the device combo of the mode / adapter format / back-buffer format and refill the
// depth-stencil, vertex-processing and present-interval combos from it.
void CD3DSettingsDialog::BackBufferFormatChanged()
{
    D3DDeviceInfo* pDeviceInfo = (D3DDeviceInfo*)ComboBoxSelected(IDC_DEVICE_COMBO);
    D3DFORMAT adapterFormat = (D3DFORMAT)PtrToUlong(ComboBoxSelected(IDC_ADAPTERFORMAT_COMBO));
    D3DFORMAT backBufferFormat = (D3DFORMAT)PtrToUlong(ComboBoxSelected(IDC_BACKBUFFERFORMAT_COMBO));
    if ( pDeviceInfo == NULL )
        return;

    for ( UINT idc = 0; idc < pDeviceInfo->pDeviceComboList->Count(); idc++ )
    {
        D3DDeviceCombo* pDeviceCombo = (D3DDeviceCombo*)pDeviceInfo->pDeviceComboList->GetPtr(idc);
        if ( (BYTE)pDeviceCombo->IsWindowed != (BYTE)m_d3dSettings.IsWindowed ||
             pDeviceCombo->AdapterFormat != adapterFormat ||
             pDeviceCombo->BackBufferFormat != backBufferFormat )
        {
            continue;
        }

        m_d3dSettings.SetDeviceCombo(pDeviceCombo);

        ComboBoxClear(IDC_DEPTHSTENCILBUFFERFORMAT_COMBO);
        if ( m_pEnumeration->m_bUsesDepthBuffer )
        {
            for ( UINT ifmt = 0; ifmt < pDeviceCombo->pDepthStencilFormatList->Count(); ifmt++ )
            {
                D3DFORMAT fmt = *(D3DFORMAT*)pDeviceCombo->pDepthStencilFormatList->GetPtr(ifmt);
                ComboBoxAdd(IDC_DEPTHSTENCILBUFFERFORMAT_COMBO, ULongToPtr(fmt), D3DUtil_D3DFormatToString(fmt));
                if ( fmt == m_d3dSettings.DepthStencilBufferFormat() )
                    ComboBoxSelect(IDC_DEPTHSTENCILBUFFERFORMAT_COMBO, ULongToPtr(fmt));
            }
            if ( !ComboBoxSomethingSelected(IDC_DEPTHSTENCILBUFFERFORMAT_COMBO) &&
                 ComboBoxCount(IDC_DEPTHSTENCILBUFFERFORMAT_COMBO) > 0 )
            {
                ComboBoxSelectIndex(IDC_DEPTHSTENCILBUFFERFORMAT_COMBO, 0);
            }
        }
        else
        {
            EnableWindow(GetDlgItem(m_hDlg, IDC_DEPTHSTENCILBUFFERFORMAT_COMBO), FALSE);
            ComboBoxAdd(IDC_DEPTHSTENCILBUFFERFORMAT_COMBO, NULL, TEXT("(not used)"));
            ComboBoxSelectIndex(IDC_DEPTHSTENCILBUFFERFORMAT_COMBO, 0);
        }

        ComboBoxClear(IDC_VERTEXPROCESSING_COMBO);
        for ( UINT ivpt = 0; ivpt < pDeviceCombo->pVertexProcessingTypeList->Count(); ivpt++ )
        {
            VERTEXPROCESSING_TYPE vpt = *(VERTEXPROCESSING_TYPE*)pDeviceCombo->pVertexProcessingTypeList->GetPtr(ivpt);
            ComboBoxAdd(IDC_VERTEXPROCESSING_COMBO, ULongToPtr(vpt), VertexProcessingTypeToString(vpt));
            if ( vpt == m_d3dSettings.GetVertexProcessingType() )
                ComboBoxSelect(IDC_VERTEXPROCESSING_COMBO, ULongToPtr(vpt));
        }
        if ( !ComboBoxSomethingSelected(IDC_VERTEXPROCESSING_COMBO) && ComboBoxCount(IDC_VERTEXPROCESSING_COMBO) > 0 )
            ComboBoxSelectIndex(IDC_VERTEXPROCESSING_COMBO, 0);

        ComboBoxClear(IDC_PRESENTINTERVAL_COMBO);
        for ( UINT ipi = 0; ipi < pDeviceCombo->pPresentIntervalList->Count(); ipi++ )
        {
            UINT pi = *(UINT*)pDeviceCombo->pPresentIntervalList->GetPtr(ipi);
            ComboBoxAdd(IDC_PRESENTINTERVAL_COMBO, ULongToPtr(pi), D3DUtil_PresentIntervalToString(pi));
            if ( pi == m_d3dSettings.PresentInterval() )
                ComboBoxSelect(IDC_PRESENTINTERVAL_COMBO, ULongToPtr(pi));
        }
        if ( !ComboBoxSomethingSelected(IDC_PRESENTINTERVAL_COMBO) && ComboBoxCount(IDC_PRESENTINTERVAL_COMBO) > 0 )
            ComboBoxSelectIndex(IDC_PRESENTINTERVAL_COMBO, 0);

        break;
    }
}

// 0xBB5BB0: take the depth-stencil format (when the application uses one) and refill the multisample
// types that do not conflict with it.
void CD3DSettingsDialog::DepthStencilBufferFormatChanged()
{
    D3DFORMAT fmt = (D3DFORMAT)PtrToUlong(ComboBoxSelected(IDC_DEPTHSTENCILBUFFERFORMAT_COMBO));
    if ( m_pEnumeration->m_bUsesDepthBuffer )
        m_d3dSettings.SetDepthStencilBufferFormat(fmt);

    D3DDeviceCombo* pDeviceCombo = m_d3dSettings.PDeviceCombo();
    ComboBoxClear(IDC_MULTISAMPLE_COMBO);
    for ( UINT ims = 0; ims < pDeviceCombo->pMultiSampleTypeList->Count(); ims++ )
    {
        D3DMULTISAMPLE_TYPE msType = *(D3DMULTISAMPLE_TYPE*)pDeviceCombo->pMultiSampleTypeList->GetPtr(ims);

        // Skip a multisample type that conflicts with the depth-stencil format.
        bool bConflictFound = false;
        for ( UINT iConf = 0; iConf < pDeviceCombo->pDSMSConflictList->Count(); iConf++ )
        {
            DSMSConflict* pDSMSConf = (DSMSConflict*)pDeviceCombo->pDSMSConflictList->GetPtr(iConf);
            if ( pDSMSConf->DepthStencilFormat == fmt && pDSMSConf->MultiSampleType == msType )
            {
                bConflictFound = true;
                break;
            }
        }
        if ( !bConflictFound )
        {
            ComboBoxAdd(IDC_MULTISAMPLE_COMBO, ULongToPtr(msType), D3DUtil_MultisampleTypeToString(msType));
            if ( msType == m_d3dSettings.MultisampleType() )
                ComboBoxSelect(IDC_MULTISAMPLE_COMBO, ULongToPtr(msType));
        }
    }
    if ( !ComboBoxSomethingSelected(IDC_MULTISAMPLE_COMBO) && ComboBoxCount(IDC_MULTISAMPLE_COMBO) > 0 )
        ComboBoxSelectIndex(IDC_MULTISAMPLE_COMBO, 0);
}

// 0xBB5CD0: take the multisample type and refill the quality levels (0 .. max-1) of that type.
void CD3DSettingsDialog::MultisampleTypeChanged()
{
    D3DMULTISAMPLE_TYPE mst = (D3DMULTISAMPLE_TYPE)PtrToUlong(ComboBoxSelected(IDC_MULTISAMPLE_COMBO));
    m_d3dSettings.SetMultisampleType(mst);

    D3DDeviceCombo* pDeviceCombo = m_d3dSettings.PDeviceCombo();
    DWORD maxQuality = 0;
    for ( UINT ims = 0; ims < pDeviceCombo->pMultiSampleTypeList->Count(); ims++ )
    {
        D3DMULTISAMPLE_TYPE msType = *(D3DMULTISAMPLE_TYPE*)pDeviceCombo->pMultiSampleTypeList->GetPtr(ims);
        if ( msType == mst )
        {
            maxQuality = *(DWORD*)pDeviceCombo->pMultiSampleQualityList->GetPtr(ims);
            break;
        }
    }

    ComboBoxClear(IDC_MULTISAMPLE_QUALITY_COMBO);
    for ( UINT msq = 0; msq < maxQuality; msq++ )
    {
        TCHAR str[100];
        wsprintf(str, TEXT("%d"), msq);
        ComboBoxAdd(IDC_MULTISAMPLE_QUALITY_COMBO, ULongToPtr(msq), str);
        if ( msq == m_d3dSettings.MultisampleQuality() )
            ComboBoxSelect(IDC_MULTISAMPLE_QUALITY_COMBO, ULongToPtr(msq));
    }
    if ( !ComboBoxSomethingSelected(IDC_MULTISAMPLE_QUALITY_COMBO) && ComboBoxCount(IDC_MULTISAMPLE_QUALITY_COMBO) > 0 )
        ComboBoxSelectIndex(IDC_MULTISAMPLE_QUALITY_COMBO, 0);
}

// 0xBB5DF0
void CD3DSettingsDialog::MultisampleQualityChanged()
{
    m_d3dSettings.SetMultisampleQuality(PtrToUlong(ComboBoxSelected(IDC_MULTISAMPLE_QUALITY_COMBO)));
}

// 0xBB5E10
void CD3DSettingsDialog::VertexProcessingChanged()
{
    m_d3dSettings.SetVertexProcessingType(
        (VERTEXPROCESSING_TYPE)PtrToUlong(ComboBoxSelected(IDC_VERTEXPROCESSING_COMBO)));
}

// 0xBB5E30
void CD3DSettingsDialog::PresentIntervalChanged()
{
    m_d3dSettings.SetPresentInterval(PtrToUlong(ComboBoxSelected(IDC_PRESENTINTERVAL_COMBO)));
}
