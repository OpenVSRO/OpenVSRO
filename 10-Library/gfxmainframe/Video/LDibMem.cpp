#include "LDibMem.h"

#include <string.h>

#include <mmsystem.h>

// 0xBAC780
CLDibMem::CLDibMem()
{
    m_nWidth = 0;
    m_nHeight = 0;
    m_nPitch = 0;
    m_hBitmap = NULL;
    m_hDC = NULL;
    m_hPalette = NULL;
    m_pLogPalette = NULL;
    m_pColorTable = NULL;
    m_pBits = NULL;
    m_bCreated = FALSE;
}

// 0xBACF20. BUG(CL-012): the handles and buffers are cleared before Release, so Release finds
// nothing to free: the DIB section, the DC, the palette and both palette buffers of a created
// object leak when it is destroyed.
CLDibMem::~CLDibMem()
{
    m_nWidth = 0;
    m_nHeight = 0;
    m_nPitch = 0;
    m_hBitmap = NULL;
    m_hDC = NULL;
    m_hPalette = NULL;
    m_pLogPalette = NULL;
    m_pColorTable = NULL;
    m_pBits = NULL;
    Release();
}

// 0xBAC7B0 (the bitmap is deleted while still selected into the DC)
void CLDibMem::Release()
{
    m_bCreated = FALSE;
    if (m_hPalette)
    {
        DeleteObject(m_hPalette);
        m_hPalette = NULL;
    }
    if (m_hBitmap)
    {
        DeleteObject(m_hBitmap);
        m_hBitmap = NULL;
    }
    if (m_hDC)
    {
        DeleteDC(m_hDC);
        m_hDC = NULL;
    }
    if (m_pLogPalette)
    {
        delete[] (BYTE*)m_pLogPalette;
        m_pLogPalette = NULL;
    }
    if (m_pColorTable)
    {
        delete[] (BYTE*)m_pColorTable;
        m_pColorTable = NULL;
    }
}

// 0xBACF50. BUG(CL-010): the window DC from GetDC is only released on success (not when the
// memory DC, the DIB section or SelectObject fails), and the palette buffer failures do not reach
// it either way.
BOOL CLDibMem::Create(HWND hWnd, int nWidth, int nHeight, int nBitCount, int nBackBuffers,
                      bool bFullScreen)
{
    if (m_bCreated == TRUE)
        Release();

    BITMAPINFO* pInfo = (BITMAPINFO*)new BYTE[sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD)];
    if (!pInfo)
        return FALSE;
    memset(&pInfo->bmiHeader, 0, sizeof(BITMAPINFOHEADER));
    pInfo->bmiHeader.biHeight = -nHeight;
    pInfo->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    pInfo->bmiHeader.biWidth = nWidth;
    pInfo->bmiHeader.biPlanes = 1;
    pInfo->bmiHeader.biBitCount = (WORD)nBitCount;
    pInfo->bmiHeader.biCompression = BI_RGB;
    m_nHeight = nHeight;
    m_nWidth = nWidth;
    switch (nBitCount)
    {
    case 8:  m_nPitch = nWidth; break;
    case 16: m_nPitch = 2 * nWidth; break;
    case 24: m_nPitch = 3 * nWidth; break;
    case 32: m_nPitch = 4 * nWidth; break;
    default: m_nPitch = 0; break;
    }

    HDC hWndDC = GetDC(hWnd);
    m_hDC = CreateCompatibleDC(hWndDC);
    if (!m_hDC)
    {
        delete[] (BYTE*)pInfo;
        return FALSE;
    }
    m_hBitmap = CreateDIBSection(hWndDC, pInfo, DIB_RGB_COLORS, &m_pBits, NULL, 0);
    if (!m_hBitmap)
    {
        delete[] (BYTE*)pInfo;
        DeleteDC(m_hDC);
        m_hDC = NULL;
        return FALSE;
    }
    if (!SelectObject(m_hDC, m_hBitmap))
    {
        delete[] (BYTE*)pInfo;
        DeleteDC(m_hDC);
        m_hDC = NULL;
        DeleteObject(m_hBitmap);
        m_hBitmap = NULL;
        return FALSE;
    }
    ReleaseDC(hWnd, hWndDC);
    delete[] (BYTE*)pInfo;

    m_pLogPalette = (LOGPALETTE*)new BYTE[sizeof(LOGPALETTE) + 255 * sizeof(PALETTEENTRY)];
    if (!m_pLogPalette)
    {
        DeleteDC(m_hDC);
        m_hDC = NULL;
        DeleteObject(m_hBitmap);
        m_hBitmap = NULL;
        return FALSE;
    }
    m_pColorTable = (RGBQUAD*)new BYTE[256 * sizeof(RGBQUAD)];
    if (!m_pColorTable)
    {
        DeleteDC(m_hDC);
        m_hDC = NULL;
        DeleteObject(m_hBitmap);
        m_hBitmap = NULL;
        delete[] (BYTE*)m_pLogPalette;
        m_pLogPalette = NULL;
        return FALSE;
    }
    m_bCreated = TRUE;
    return TRUE;
}

// 0xBAC820
BOOL CLDibMem::SetPalette(const PALETTEENTRY* pEntries)
{
    if (m_hPalette)
    {
        DeleteObject(m_hPalette);
        m_hPalette = NULL;
    }
    m_pLogPalette->palVersion = 0x300;
    m_pLogPalette->palNumEntries = 256;
    for (int i = 0; i < 256; ++i)
    {
        m_pLogPalette->palPalEntry[i] = pEntries[i];
        m_pColorTable[i].rgbBlue = m_pLogPalette->palPalEntry[i].peBlue;
        m_pColorTable[i].rgbGreen = m_pLogPalette->palPalEntry[i].peGreen;
        m_pColorTable[i].rgbRed = m_pLogPalette->palPalEntry[i].peRed;
        m_pColorTable[i].rgbReserved = 0;
    }
    m_hPalette = CreatePalette(m_pLogPalette);
    if (m_hPalette)
    {
        if (!m_hDC || SetDIBColorTable(m_hDC, 0, m_pLogPalette->palNumEntries, m_pColorTable))
            return TRUE;
    }
    return FALSE;
}

// 0xBAC9D0
UINT CLDibMem::Realize(HDC hDC)
{
    SelectPalette(hDC, m_hPalette, FALSE);
    return RealizePalette(hDC);
}

// 0xBAC9F0
void CLDibMem::UpdatePalette(int nStart, int nCount, PALETTEENTRY* pEntries, HDC hDC)
{
    if (m_hPalette)
    {
        for (int i = 0; i < 256; ++i)
        {
            m_pColorTable[i].rgbBlue = pEntries[i].peBlue;
            m_pColorTable[i].rgbGreen = pEntries[i].peGreen;
            m_pColorTable[i].rgbRed = pEntries[i].peRed;
        }
        SetPaletteEntries(m_hPalette, 0, 256, pEntries);
        SetDIBColorTable(m_hDC, 0, 256, m_pColorTable);
        SelectPalette(hDC, m_hPalette, FALSE);
        RealizePalette(hDC);
    }
}

// 0xBACB30
BOOL CLDibMem::Draw(HDC hDC)
{
    Realize(hDC);
    return BitBlt(hDC, 0, 0, m_nWidth, m_nHeight, m_hDC, 0, 0, SRCCOPY);
}

// 0xBACB70
BOOL CLDibMem::Lock(SVideoLock* pLock)
{
    if (pLock->bLocked == TRUE)
        return pLock->Clear();
    pLock->nWidth = m_nWidth;
    pLock->nHeight = m_nHeight;
    pLock->nPitch = m_nPitch;
    pLock->pBits = m_pBits;
    pLock->hDC = m_hDC;
    pLock->bLocked = TRUE;
    return TRUE;
}

// 0xBACBC0
BOOL CLDibMem::Unlock(SVideoLock* pLock)
{
    pLock->pBits = NULL;
    if (!pLock->bLocked)
        return pLock->Clear();
    pLock->bLocked = FALSE;
    return TRUE;
}

// 0xBACBF0 (eax is left from the last timeGetTime; no caller). BUG(CL-011): nSteps 0 divides by
// zero in the first frame.
void CLDibMem::FadeOut(HDC hDC, int nSteps)
{
    DWORD dwTime = timeGetTime();
    PALETTEENTRY aEntries[256];
    for (int i = nSteps; i >= 0; --i)
    {
        for (int j = 0; j < 256; ++j)
        {
            const PALETTEENTRY& src = m_pLogPalette->palPalEntry[j];
            aEntries[j].peRed = (BYTE)(src.peRed * i / nSteps);
            aEntries[j].peGreen = (BYTE)(src.peGreen * i / nSteps);
            aEntries[j].peBlue = (BYTE)(src.peBlue * i / nSteps);
            aEntries[j].peFlags = 0;
            m_pColorTable[j].rgbBlue = aEntries[j].peBlue;
            m_pColorTable[j].rgbGreen = aEntries[j].peGreen;
            m_pColorTable[j].rgbRed = aEntries[j].peRed;
        }
        SetPaletteEntries(m_hPalette, 0, 256, aEntries);
        SetDIBColorTable(m_hDC, 0, 256, m_pColorTable);
        SelectPalette(hDC, m_hPalette, FALSE);
        RealizePalette(hDC);
        BitBlt(hDC, 0, 0, m_nWidth, m_nHeight, m_hDC, 0, 0, SRCCOPY);
        DWORD dwNow;
        do
        {
            dwNow = timeGetTime();
        } while ((int)(dwNow - dwTime) <= 30);
        dwTime = dwNow;
    }
}

// 0xBACD20 (eax is left from the last timeGetTime; no caller)
void CLDibMem::FadeIn(HDC hDC, const PALETTEENTRY* pEntries, int nSteps)
{
    DWORD dwTime = timeGetTime();
    for (int k = 0; k < 256; ++k)
        m_pLogPalette->palPalEntry[k] = pEntries[k];

    bool bDraw = true;
    if (nSteps < 0)
    {
        bDraw = false;
        nSteps = 1;
    }
    else if (nSteps == 0)
    {
        nSteps = 1;
    }

    PALETTEENTRY aEntries[256];
    for (int i = 0; i <= nSteps; ++i)
    {
        for (int j = 0; j < 256; ++j)
        {
            aEntries[j].peRed = (BYTE)(pEntries[j].peRed * i / nSteps);
            aEntries[j].peGreen = (BYTE)(pEntries[j].peGreen * i / nSteps);
            aEntries[j].peBlue = (BYTE)(pEntries[j].peBlue * i / nSteps);
            aEntries[j].peFlags = 0;
            m_pColorTable[j].rgbBlue = aEntries[j].peBlue;
            m_pColorTable[j].rgbGreen = aEntries[j].peGreen;
            m_pColorTable[j].rgbRed = aEntries[j].peRed;
        }
        SetPaletteEntries(m_hPalette, 0, 256, aEntries);
        SetDIBColorTable(m_hDC, 0, 256, m_pColorTable);
        if (bDraw == true)
        {
            SelectPalette(hDC, m_hPalette, FALSE);
            RealizePalette(hDC);
            BitBlt(hDC, 0, 0, m_nWidth, m_nHeight, m_hDC, 0, 0, SRCCOPY);
        }
        DWORD dwNow;
        do
        {
            dwNow = timeGetTime();
        } while ((int)(dwNow - dwTime) <= 30);
        dwTime = dwNow;
    }
}
