#include "Launcher/StdAfx.h"

#include "Launcher/MemDC.h"

#include <string.h>

#include "Launcher/ImageResource.h"

CBitmap* CreateBufferDC(CDC& dc, HDC hRefDC, int nWidth, int nHeight)
{
    CBitmap bitmap;
    dc.Attach(CreateCompatibleDC(hRefDC));
    bitmap.Attach(CreateCompatibleBitmap(hRefDC, nWidth, nHeight));
    CBitmap* pOld = dc.SelectObject(&bitmap);
    bitmap.Detach();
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
    bitmap.Detach();
    return pOld;
}

void DeleteMemDC(CDC& dc)
{
    if (dc.m_hDC == NULL)
        return;
    HGDIOBJ hBitmap = ::GetCurrentObject(dc.m_hDC, OBJ_BITMAP);
    dc.DeleteDC();
    if (hBitmap)
        ::DeleteObject(hBitmap);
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

void SetHandCursor(HWND hWnd, UINT uSetImage, HCURSOR& hCursor)
{
    hCursor = LoadCursor(NULL, IDC_HAND);
    ::SendMessageA(hWnd, uSetImage, IMAGE_CURSOR, (LPARAM)hCursor);
}

LRESULT SetStateAndRedraw(HWND hWnd, BOOL& bState)
{
    bState = TRUE;
    ::InvalidateRect(hWnd, NULL, TRUE);
    return 0;
}
