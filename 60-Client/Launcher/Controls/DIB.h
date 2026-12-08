#pragma once

#include <windows.h>

// A device independent bitmap held in memory (vftable 0x49414c, 0x1C bytes): the info header
// with its colour table and the pixel rows of a .bmp file image, bottom-up. The launcher's
// images (Launcher/ImageResource.h) are kept as CDIBs and turned into device dependent bitmaps
// on demand.
class CDIB
{
public:
    // 0x43c0b0: loads pBmpFile when it is not NULL; on failure the buffers are freed again.
    CDIB(const void* pBmpFile);
    // 0x43bde0: copies the buffers; m_bLoaded only when there are pixel rows.
    CDIB(const CDIB& other);
    // 0x43bea0 (deleting 0x43bf50)
    virtual ~CDIB();                                                        // 0

    // 0x43bee0: copies the buffers of a loaded image.
    CDIB& operator=(const CDIB& other);

    // 0x43bf70: takes the info header, the colour table and the pixel rows of a .bmp file
    // image. FALSE for data that is no bitmap ("BM") or has less than 8 bits per pixel.
    BOOL Load(const void* pBmpFile);
    // 0x43bda0: a device dependent bitmap for the screen.
    HBITMAP CreateBitmap();
    // 0x43be60
    void Free();

    // 0x43bd80
    int GetBytesPerPixel() const
    {
        return m_pInfoHeader->biBitCount >> 3;
    }
    // 0x43bd90 (shared with CObList::GetTail by identical code folding)
    LONG GetHeight() const
    {
        return m_pInfoHeader->biHeight;
    }
    // 0x43beb0: bytes of a pixel row (DWORD aligned).
    DWORD GetRowSize() const
    {
        return (m_pInfoHeader->biWidth * GetBytesPerPixel() + 3) & ~3;
    }
    // 0x43bed0
    LONG GetRowCount() const
    {
        LONG nHeight = m_pInfoHeader->biHeight;
        return nHeight < 0 ? -nHeight : nHeight;
    }

public:
    BITMAPINFO*         m_pInfo;        // +4   info header and colour table
    BITMAPINFOHEADER*   m_pInfoHeader;  // +8   same buffer
    BYTE*               m_pBits;        // +C
    DWORD               m_dwInfoSize;   // +10
    DWORD               m_dwBitsSize;   // +14
    BOOL                m_bLoaded;      // +18
};

C_ASSERT(FIELD_OFFSET(CDIB, m_pInfo) == 4);
C_ASSERT(FIELD_OFFSET(CDIB, m_pBits) == 0xC);
C_ASSERT(FIELD_OFFSET(CDIB, m_bLoaded) == 0x18);
C_ASSERT(sizeof(CDIB) == 0x1C);
