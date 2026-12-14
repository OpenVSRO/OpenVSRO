#include <windows.h>

#include "Launcher/DIB.h"

#include <string.h>

CDIB::CDIB(const void* pBmpFile)
{
    m_pInfo = NULL;
    m_pInfoHeader = NULL;
    m_pBits = NULL;
    m_dwInfoSize = 0;
    m_dwBitsSize = 0;
    m_bLoaded = FALSE;
    if (pBmpFile && !Load(pBmpFile))
    {
        if (m_pInfo)
        {
            operator delete(m_pInfo);
            m_pInfo = NULL;
            m_pInfoHeader = NULL;
        }
        if (m_pBits)
        {
            operator delete(m_pBits);
            m_pBits = NULL;
        }
    }
}

CDIB::CDIB(const CDIB& other)
{
    m_pInfo = NULL;
    m_pInfoHeader = NULL;
    m_pBits = NULL;
    m_dwInfoSize = other.m_dwInfoSize;
    m_dwBitsSize = other.m_dwBitsSize;
    m_bLoaded = FALSE;
    if (m_dwInfoSize)
    {
        m_pInfo = (BITMAPINFO*)operator new(m_dwInfoSize);
        m_pInfoHeader = &m_pInfo->bmiHeader;
        memcpy(m_pInfo, other.m_pInfo, m_dwInfoSize);
    }
    if (m_dwBitsSize)
    {
        m_pBits = (BYTE*)operator new(m_dwBitsSize);
        memcpy(m_pBits, other.m_pBits, m_dwBitsSize);
        m_bLoaded = TRUE;
    }
}

CDIB::~CDIB()
{
    Free();
}

void CDIB::Free()
{
    if (m_pInfo)
    {
        operator delete(m_pInfo);
        m_pInfo = NULL;
        m_pInfoHeader = NULL;
    }
    if (m_pBits)
    {
        operator delete(m_pBits);
        m_pBits = NULL;
    }
    m_dwInfoSize = 0;
    m_dwBitsSize = 0;
    m_bLoaded = FALSE;
}

CDIB& CDIB::operator=(const CDIB& other)
{
    if (this != &other)
    {
        Free();
        m_bLoaded = other.m_bLoaded;
        if (m_bLoaded)
        {
            m_dwBitsSize = other.m_dwBitsSize;
            m_dwInfoSize = other.m_dwInfoSize;
            m_pInfo = (BITMAPINFO*)operator new(m_dwInfoSize);
            m_pInfoHeader = &m_pInfo->bmiHeader;
            memcpy(m_pInfo, other.m_pInfo, m_dwInfoSize);
            m_pBits = (BYTE*)operator new(m_dwBitsSize);
            memcpy(m_pBits, other.m_pBits, m_dwBitsSize);
        }
    }
    return *this;
}

BOOL CDIB::Load(const void* pBmpFile)
{
    const BYTE* pData = (const BYTE*)pBmpFile;

    BITMAPFILEHEADER* pFileHeader = (BITMAPFILEHEADER*)operator new(sizeof(BITMAPFILEHEADER));
    memcpy(pFileHeader, pData, sizeof(BITMAPFILEHEADER));
    if (pFileHeader->bfType != 0x4D42)     // "BM"
    {
        operator delete(pFileHeader);
        return FALSE;
    }

    m_dwInfoSize = pFileHeader->bfOffBits - sizeof(BITMAPFILEHEADER);
    m_pInfo = (BITMAPINFO*)operator new(m_dwInfoSize);
    m_pInfoHeader = &m_pInfo->bmiHeader;
    memcpy(m_pInfo, pData + sizeof(BITMAPFILEHEADER), m_dwInfoSize);
    if (m_pInfoHeader->biBitCount < 8)
    {
        operator delete(pFileHeader);
        return FALSE;
    }

    m_dwBitsSize = GetRowSize() * GetRowCount();
    m_pBits = (BYTE*)operator new(m_dwBitsSize);
    memcpy(m_pBits, pData + sizeof(BITMAPFILEHEADER) + m_dwInfoSize, m_dwBitsSize);

    if (GetHeight() < 0)
    {
        // The rows of a top-down bitmap are turned bottom-up, and the header says so.
        BYTE* pRows = (BYTE*)operator new(m_dwBitsSize);
        BYTE* pDst = pRows;
        const BYTE* pSrc = m_pBits + m_dwBitsSize - GetRowSize();
        LONG nRows = GetRowCount();
        DWORD dwRowSize = GetRowSize();
        for (LONG i = nRows; i > 0; --i)
        {
            memcpy(pDst, pSrc, dwRowSize);
            pDst += dwRowSize;
            pSrc -= dwRowSize;
        }
        memcpy(m_pBits, pRows, m_dwBitsSize);
        operator delete(pRows);
        m_pInfoHeader->biHeight = -m_pInfoHeader->biHeight;
    }

    operator delete(pFileHeader);
    m_bLoaded = TRUE;
    return TRUE;
}

HBITMAP CDIB::CreateBitmap()
{
    HDC hDC = GetDC(NULL);
    HBITMAP hBitmap = CreateDIBitmap(hDC, m_pInfoHeader, CBM_INIT, m_pBits, m_pInfo,
                                     DIB_RGB_COLORS);
    ReleaseDC(NULL, hDC);
    return hBitmap;
}
