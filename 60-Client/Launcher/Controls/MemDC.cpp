#include "Launcher/StdAfx.h"

#include "MemDC.h"

#include <string.h>

#include "Launcher/ImageResource.h"

CBitmap* CreateBufferDC(CDC& dc, HDC hRefDC, int nWidth, int nHeight)
{
    CBitmap bitmap;
    dc.Attach(CreateCompatibleDC(hRefDC));
    bitmap.Attach(CreateCompatibleBitmap(hRefDC, nWidth, nHeight));
    CBitmap* pOld = dc.SelectObject(&bitmap);
    bitmap.DeleteObject();
    return pOld;
}

CBitmap* CreateImageDC(CDC& dc, HDC hRefDC, const char* pszImage, BOOL* pbLoaded)
{
    CBitmap bitmap;
    dc.Attach(CreateCompatibleDC(hRefDC));
    BOOL bLoaded = GetImageBitmap(pszImage, &bitmap);
    if (pbLoaded)
        *pbLoaded = bLoaded;
    CBitmap* pOld = dc.SelectObject(&bitmap);
    bitmap.DeleteObject();
    return pOld;
}

void TrackMouseHover(HWND hWnd, BOOL& bTracking)
{
    if (bTracking)
        return;
    TRACKMOUSEEVENT tme;
    tme.cbSize = sizeof(tme);
    tme.hwndTrack = hWnd;
    tme.dwFlags = TME_HOVER | TME_LEAVE;
    tme.dwHoverTime = 1;
    bTracking = TrackMouseEvent(&tme);
}

void SetWinHelpHandCursor(HWND hWnd, UINT uSetImage, HCURSOR& hCursor, UINT nDirSize)
{
    char szPath[2 * MAX_PATH];
    GetWindowsDirectoryA(szPath, nDirSize);
    strcat(szPath, "\\Winhlp32.exe");
    HMODULE hModule = LoadLibraryA(szPath);
    if (hModule)
        hCursor = LoadCursorA(hModule, MAKEINTRESOURCEA(106));
    ::SendMessageA(hWnd, uSetImage, IMAGE_CURSOR, (LPARAM)hCursor);
    if (hModule)
        FreeLibrary(hModule);
}

LRESULT SetStateAndRedraw(HWND hWnd, BOOL& bState)
{
    bState = TRUE;
    ::InvalidateRect(hWnd, NULL, TRUE);
    return 0;
}
