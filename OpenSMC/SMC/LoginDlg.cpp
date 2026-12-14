#include "LoginDlg.h"
#include <string.h>
#include <stdio.h>

namespace
{
    const char* const kLoginWndClass = "OpenSMC_LoginDlg";
    const int IDC_USER   = 2001;
    const int IDC_PASS   = 2002;
    const int IDC_KEY    = 2003;
    const int IDC_OK     = IDOK;
    const int IDC_CANCEL = IDCANCEL;

    struct sLoginDlgState
    {
        sSMCLoginCreds* pCreds;
        const char*     pszEndpoint;
        HWND            hUserEdit;
        HWND            hPassEdit;
        HWND            hKeyEdit;
        HFONT           hFont;
        bool            bAccepted;
        bool            bDone;
    };

    void ApplyFont(HWND hCtrl, HFONT hFont)
    {
        if (hCtrl && hFont)
            SendMessageA(hCtrl, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    LRESULT CALLBACK LoginWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        sLoginDlgState* pState = (sLoginDlgState*)GetWindowLongPtrA(hWnd, GWLP_USERDATA);
        switch (uMsg)
        {
        case WM_CREATE:
        {
            CREATESTRUCTA* pCs = (CREATESTRUCTA*)lParam;
            pState = (sLoginDlgState*)pCs->lpCreateParams;
            SetWindowLongPtrA(hWnd, GWLP_USERDATA, (LONG_PTR)pState);

            HINSTANCE hInst = GetModuleHandleA(NULL);
            pState->hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

            HWND hLbl = NULL;
            hLbl = CreateWindowExA(0, "STATIC", "Username:", WS_CHILD | WS_VISIBLE,
                16, 18, 86, 20, hWnd, NULL, hInst, NULL);
            ApplyFont(hLbl, pState->hFont);
            pState->hUserEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", pState->pCreds->szUsername,
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                108, 15, 190, 22, hWnd, (HMENU)(INT_PTR)IDC_USER, hInst, NULL);
            ApplyFont(pState->hUserEdit, pState->hFont);

            hLbl = CreateWindowExA(0, "STATIC", "Password:", WS_CHILD | WS_VISIBLE,
                16, 48, 86, 20, hWnd, NULL, hInst, NULL);
            ApplyFont(hLbl, pState->hFont);
            pState->hPassEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", pState->pCreds->szPassword,
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL,
                108, 45, 190, 22, hWnd, (HMENU)(INT_PTR)IDC_PASS, hInst, NULL);
            ApplyFont(pState->hPassEdit, pState->hFont);

            hLbl = CreateWindowExA(0, "STATIC", "Security Key:", WS_CHILD | WS_VISIBLE,
                16, 78, 86, 20, hWnd, NULL, hInst, NULL);
            ApplyFont(hLbl, pState->hFont);
            pState->hKeyEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", pState->pCreds->szKey,
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                108, 75, 190, 22, hWnd, (HMENU)(INT_PTR)IDC_KEY, hInst, NULL);
            ApplyFont(pState->hKeyEdit, pState->hFont);

            if (pState->pszEndpoint && pState->pszEndpoint[0])
            {
                hLbl = CreateWindowExA(0, "STATIC", pState->pszEndpoint, WS_CHILD | WS_VISIBLE,
                    16, 106, 282, 16, hWnd, NULL, hInst, NULL);
                ApplyFont(hLbl, pState->hFont);
            }

            HWND hBtnOk = CreateWindowExA(0, "BUTTON", "Login", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                108, 128, 90, 26, hWnd, (HMENU)(INT_PTR)IDC_OK, hInst, NULL);
            ApplyFont(hBtnOk, pState->hFont);

            HWND hBtnCancel = CreateWindowExA(0, "BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                208, 128, 90, 26, hWnd, (HMENU)(INT_PTR)IDC_CANCEL, hInst, NULL);
            ApplyFont(hBtnCancel, pState->hFont);

            if (pState->pCreds->szUsername[0])
            {
                SetFocus(pState->hPassEdit);
                SendMessageA(pState->hPassEdit, EM_SETSEL, 0, -1);
            }
            else
            {
                SetFocus(pState->hUserEdit);
            }
            return 0;
        }
        case DM_GETDEFID:
            return MAKELRESULT(IDC_OK, DC_HASDEFID);
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_OK && pState)
            {
                GetWindowTextA(pState->hUserEdit, pState->pCreds->szUsername, sizeof(pState->pCreds->szUsername));
                GetWindowTextA(pState->hPassEdit, pState->pCreds->szPassword, sizeof(pState->pCreds->szPassword));
                GetWindowTextA(pState->hKeyEdit, pState->pCreds->szKey, sizeof(pState->pCreds->szKey));
                pState->bAccepted = true;
                pState->bDone = true;
                DestroyWindow(hWnd);
                return 0;
            }
            if (LOWORD(wParam) == IDC_CANCEL && pState)
            {
                pState->bAccepted = false;
                pState->bDone = true;
                DestroyWindow(hWnd);
                return 0;
            }
            break;
        case WM_CLOSE:
            if (pState)
            {
                pState->bAccepted = false;
                pState->bDone = true;
            }
            DestroyWindow(hWnd);
            return 0;
        }
        return DefWindowProcA(hWnd, uMsg, wParam, lParam);
    }
}

bool ShowSMCLoginDialog(HWND hParent, sSMCLoginCreds& inoutCreds, const char* pszEndpointInfo)
{
    static bool s_bLoginOpen = false;
    if (s_bLoginOpen)
        return false;
    s_bLoginOpen = true;

    HINSTANCE hInst = GetModuleHandleA(NULL);
    WNDCLASSEXA wc = { 0 };
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = LoginWndProc;
    wc.hInstance     = hInst;
    wc.hIcon         = LoadIconA(hInst, MAKEINTRESOURCEA(101));
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = kLoginWndClass;
    RegisterClassExA(&wc);

    const int nDlgW = 324;
    const int nDlgH = 196;
    int x = CW_USEDEFAULT;
    int y = CW_USEDEFAULT;
    RECT rcRef = { 0 };
    if (hParent && IsWindow(hParent))
        GetWindowRect(hParent, &rcRef);
    else
        SystemParametersInfoA(SPI_GETWORKAREA, 0, &rcRef, 0);
    x = rcRef.left + ((rcRef.right - rcRef.left) - nDlgW) / 2;
    y = rcRef.top  + ((rcRef.bottom - rcRef.top) - nDlgH) / 2;

    sLoginDlgState state = { &inoutCreds, pszEndpointInfo, NULL, NULL, NULL, NULL, false, false };

    HWND hDlg = CreateWindowExA(WS_EX_DLGMODALFRAME, kLoginWndClass, "SMC Login",
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        x, y, nDlgW, nDlgH,
        hParent, NULL, hInst, &state);
    if (!hDlg)
    {
        s_bLoginOpen = false;
        return false;
    }

    if (hParent)
        EnableWindow(hParent, FALSE);

    MSG msg;
    while (!state.bDone && GetMessageA(&msg, NULL, 0, 0) > 0)
    {
        if (msg.message == WM_KEYDOWN)
        {
            if (msg.wParam == VK_RETURN)
            {
                SendMessageA(hDlg, WM_COMMAND, IDC_OK, 0);
                continue;
            }
            if (msg.wParam == VK_ESCAPE)
            {
                SendMessageA(hDlg, WM_COMMAND, IDC_CANCEL, 0);
                continue;
            }
        }
        if (!IsDialogMessageA(hDlg, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

    if (hParent)
    {
        EnableWindow(hParent, TRUE);
        SetForegroundWindow(hParent);
    }
    s_bLoginOpen = false;
    return state.bAccepted;
}
