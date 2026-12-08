#pragma once

// Helpers shared by the launcher's image windows and controls: every one of them draws through
// memory DCs that hold a back buffer or one of the launcher's images (Launcher/ImageResource.h).

// A memory DC compatible with hRefDC is attached to dc and a bitmap of nWidth x nHeight
// compatible with hRefDC is selected into it. Returns the DC's previous bitmap.
// BUG(LD-100): the bitmap's CBitmap calls DeleteObject while the bitmap is selected; GDI refuses
// and the handle is detached, so the bitmap is only freed when the process ends.
CBitmap* CreateBufferDC(CDC& dc, HDC hRefDC, int nWidth, int nHeight);

// As CreateBufferDC, with the launcher image pszImage selected (nothing selected when the image
// is not loaded; *pbLoaded, when given, receives GetImageBitmap's result). BUG(LD-100) as above.
CBitmap* CreateImageDC(CDC& dc, HDC hRefDC, const char* pszImage, BOOL* pbLoaded = NULL);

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

// The PreSubclassWindow part of the hover controls: loads the hand cursor (resource 106) of
// <windows directory>\Winhlp32.exe into hCursor (left alone when the module does not load),
// sends it to the control with uSetImage (BM_SETIMAGE / STM_SETIMAGE, IMAGE_CURSOR) and frees
// the module. nDirSize is the buffer size the original passes to GetWindowsDirectoryA.
// BUG(LD-120): the cursor is used after its module is freed, and Winhlp32.exe has no cursor
// 106 on current Windows: hCursor stays NULL and the controls' WM_SETCURSOR handlers hide the
// mouse pointer.
void SetWinHelpHandCursor(HWND hWnd, UINT uSetImage, HCURSOR& hCursor, UINT nDirSize);

// 0x452b00: bState = TRUE and the whole window is invalidated; returns 0. The message handler
// of two classes in the original (CDivisionInfoButton's DIVISION_WM_SELECT, CToolBarButton's
// WM_MOUSEHOVER), folded into one function by the linker; both call this.
LRESULT SetStateAndRedraw(HWND hWnd, BOOL& bState);
