#pragma once

// Helpers shared by the launcher's image windows and controls: every one of them draws through
// memory DCs that hold a back buffer or one of the launcher's images (Launcher/ImageResource.h).

// A memory DC compatible with hRefDC is attached to dc and a bitmap of nWidth x nHeight
// compatible with hRefDC is selected into it. Returns the DC's previous bitmap. The bitmap stays
// selected; DeleteMemDC deletes it with the DC.
CBitmap* CreateBufferDC(CDC& dc, HDC hRefDC, int nWidth, int nHeight);

// As CreateBufferDC, with the launcher image pszImage selected (nothing selected when the image
// is not loaded; *pbLoaded, when given, receives GetImageBitmap's result).
CBitmap* CreateImageDC(CDC& dc, HDC hRefDC, const char* pszImage, BOOL* pbLoaded = NULL);

// Deletes a memory DC and the bitmap selected into it (GDI does not delete a bitmap while it is
// selected, so the launcher's memory DCs keep their bitmaps until here). Nothing for an empty dc.
void DeleteMemDC(CDC& dc);

// A memory DC and the bitmap it held before CreateBufferDC / CreateImageDC (0x14 bytes, the
// shape the image controls repeat).
struct IMAGE_DC
{
    IMAGE_DC()
        : pOldBitmap(NULL)
    {
    }

    void CreateBuffer(HDC hRefDC, int nWidth, int nHeight)
    {
        pOldBitmap = CreateBufferDC(dc, hRefDC, nWidth, nHeight);
    }
    BOOL CreateImage(HDC hRefDC, const char* pszImage)
    {
        BOOL bLoaded;
        pOldBitmap = CreateImageDC(dc, hRefDC, pszImage, &bLoaded);
        return bLoaded;
    }

    CDC         dc;             // +0
    CBitmap*    pOldBitmap;     // +10
};

C_ASSERT(sizeof(IMAGE_DC) == 0x14);

// Deletes a child window object the launcher created with new and clears the pointer.
template <class T>
void DeleteWindowObject(T*& pWnd)
{
    if (pWnd)
    {
        delete pWnd;
        pWnd = NULL;
    }
}

// The OnMouseMove part of the hover controls: unless bTracking is set, asks for WM_MOUSEHOVER
// (after 1 ms) and WM_MOUSELEAVE and stores TrackMouseEvent's result in bTracking.
void TrackMouseHover(HWND hWnd, BOOL& bTracking);

// The PreSubclassWindow part of the hover controls: loads the system hand cursor into hCursor
// and sends it to the control with uSetImage (BM_SETIMAGE / STM_SETIMAGE, IMAGE_CURSOR). (The
// original took cursor 106 of <windows directory>\Winhlp32.exe and freed the module again.)
void SetHandCursor(HWND hWnd, UINT uSetImage, HCURSOR& hCursor);

// 0x452b00: bState = TRUE and the whole window is invalidated; returns 0. The message handler
// of two classes in the original (CDivisionInfoButton's DIVISION_WM_SELECT, CToolBarButton's
// WM_MOUSEHOVER), folded into one function by the linker; both call this.
LRESULT SetStateAndRedraw(HWND hWnd, BOOL& bState);
