#include "gfx/gfxmainframe/Tga.h"

#include "gfx/gfxmainframe/TgaHeader.h"
#include "GFXFileManager/GFXFileManager.h"
#include "GFXFileManager/JArchiveFm.h"

// 0xBBA250
CTga::CTga()
{
    m_pData = NULL;
    Release();
}

// 0xBBA270
CTga::~CTga()
{
    Release();
}

// 0xBB9600
void CTga::Release()
{
    if (m_pData)
    {
        delete[] m_pData;
        m_pData = NULL;
    }
    m_nWidth = 0;
    m_nHeight = 0;
    m_nBitCount = 0;
    m_nPitch = 0;
    m_nFormat = 0;
}

// 0xBB9630
BYTE* CTga::Create(int nWidth, int nHeight)
{
    Release();
    m_nWidth = nWidth;
    m_nHeight = nHeight;
    m_nPitch = nWidth * 4;
    m_nBitCount = 32;
    m_pData = (BYTE*)new DWORD[nWidth * nHeight];
    return m_pData;
}

// 0xBB96B0. BUG(CL-008): the row order
// tests descriptor bit 0x10 (right-to-left) instead of 0x20 (top-to-bottom), and a run-length
// packet that crosses the end of a row goes on writing behind it (behind the buffer for the first
// row of a bottom-up image); every other bit depth than 24 is read as 32-bit runs.
BOOL CTga::Load(LPCSTR pszFileName)
{
    HANDLE hFile = CreateFileA(pszFileName, GENERIC_READ, 0, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_ARCHIVE, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return FALSE;

    STgaHeader hdr;
    DWORD dwRead;
    ReadFile(hFile, &hdr, sizeof(hdr), &dwRead, NULL);
    if (hdr.byColorMapType || (hdr.byImageType != 10 && hdr.byImageType != 2))
    {
        CloseHandle(hFile);
        return FALSE;
    }
    if (hdr.byIdLength)
        SetFilePointer(hFile, hdr.byIdLength, NULL, FILE_CURRENT);

    Release();   // the pixels of a previous load
    m_nBitCount = hdr.byBitCount;
    m_nPitch = hdr.wWidth * (m_nBitCount / 8);
    m_nWidth = hdr.wWidth;
    m_nHeight = hdr.wHeight;
    // Not in the original (fix): one run-length packet (up to 128 pixels of 4 bytes) of slack behind the pixels, so a
    // packet that crosses the end of the last row decoded no longer writes behind the buffer.
    m_pData = new BYTE[m_nHeight * m_nPitch + 128 * 4];
    if (!m_pData)
    {
        CloseHandle(hFile);
        Release();
        return FALSE;
    }

    for (int y = 0; y < m_nHeight; ++y)
    {
        BYTE* p;
        if (hdr.byDescriptor & 0x10)
            p = m_pData + y * m_nPitch;
        else
            p = m_pData + m_nPitch * (m_nHeight - y - 1);
        if (hdr.byImageType == 10)
        {
            int nCount = 0;
            char cPacket;
            BYTE byBlue, byGreen, byRed, byAlpha;
            if (m_nBitCount == 24)
            {
                while (nCount < m_nWidth)
                {
                    ReadFile(hFile, &cPacket, 1, &dwRead, NULL);
                    WORD n = (WORD)((cPacket & 0x7F) + 1);
                    if (cPacket >= 0)
                    {
                        // Raw packet: n pixels follow.
                        if (n)
                        {
                            nCount += n;
                            do
                            {
                                --n;
                                ReadFile(hFile, &byBlue, 1, &dwRead, NULL);
                                ReadFile(hFile, &byGreen, 1, &dwRead, NULL);
                                ReadFile(hFile, &byRed, 1, &dwRead, NULL);
                                *p++ = byBlue;
                                *p++ = byGreen;
                                *p++ = byRed;
                            } while (n);
                        }
                    }
                    else
                    {
                        // Run packet: one pixel n times.
                        ReadFile(hFile, &byBlue, 1, &dwRead, NULL);
                        ReadFile(hFile, &byGreen, 1, &dwRead, NULL);
                        ReadFile(hFile, &byRed, 1, &dwRead, NULL);
                        if (n)
                        {
                            nCount += n;
                            do
                            {
                                *p++ = byBlue;
                                *p++ = byGreen;
                                --n;
                                *p++ = byRed;
                            } while (n);
                        }
                    }
                }
            }
            else
            {
                while (nCount < m_nWidth)
                {
                    ReadFile(hFile, &cPacket, 1, &dwRead, NULL);
                    WORD n = (WORD)((cPacket & 0x7F) + 1);
                    if (cPacket >= 0)
                    {
                        if (n)
                        {
                            nCount += n;
                            do
                            {
                                --n;
                                ReadFile(hFile, &byBlue, 1, &dwRead, NULL);
                                ReadFile(hFile, &byGreen, 1, &dwRead, NULL);
                                ReadFile(hFile, &byRed, 1, &dwRead, NULL);
                                ReadFile(hFile, &byAlpha, 1, &dwRead, NULL);
                                *p++ = byBlue;
                                *p++ = byGreen;
                                *p++ = byRed;
                                *p++ = byAlpha;
                            } while (n);
                        }
                    }
                    else
                    {
                        ReadFile(hFile, &byBlue, 1, &dwRead, NULL);
                        ReadFile(hFile, &byGreen, 1, &dwRead, NULL);
                        ReadFile(hFile, &byRed, 1, &dwRead, NULL);
                        ReadFile(hFile, &byAlpha, 1, &dwRead, NULL);
                        if (n)
                        {
                            nCount += n;
                            do
                            {
                                *p++ = byBlue;
                                *p++ = byGreen;
                                *p++ = byRed;
                                --n;
                                *p++ = byAlpha;
                            } while (n);
                        }
                    }
                }
            }
        }
        else
        {
            ReadFile(hFile, p, m_nPitch, &dwRead, NULL);
        }
    }
    CloseHandle(hFile);
    return TRUE;
}

// 0xBB9AF0. The file is 32 bits: a 24-bit image is widened row by row (opaque), a 16-bit one is
// refused (the original writes every row as 4 * width bytes whatever the bit depth, reading behind
// its rows and the pixels).
BOOL CTga::Save(LPCSTR pszFileName)
{
    if (!m_pData || (m_nBitCount != 32 && m_nBitCount != 24))
        return FALSE;
    HANDLE hFile = CreateFileA(pszFileName, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                               FILE_ATTRIBUTE_ARCHIVE, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return FALSE;

    STgaHeader hdr;
    hdr.wWidth = (WORD)m_nWidth;
    hdr.wHeight = (WORD)m_nHeight;
    DWORD dwWritten;
    WriteFile(hFile, &hdr, sizeof(hdr), &dwWritten, NULL);
    BYTE* pRow = (m_nBitCount == 24) ? new BYTE[4 * m_nWidth] : NULL;
    for (int i = 0; i < m_nHeight; ++i)
    {
        const BYTE* pSource = m_pData + m_nPitch * (m_nHeight - i - 1);
        if (pRow)
        {
            for (int x = 0; x < m_nWidth; ++x)
            {
                pRow[4 * x]     = pSource[3 * x];
                pRow[4 * x + 1] = pSource[3 * x + 1];
                pRow[4 * x + 2] = pSource[3 * x + 2];
                pRow[4 * x + 3] = 0xFF;
            }
            pSource = pRow;
        }
        WriteFile(hFile, pSource, 4 * m_nWidth, &dwWritten, NULL);
    }
    delete[] pRow;
    CloseHandle(hFile);
    return TRUE;
}

// 0xBB9BE0
BOOL CTga::ConvertToA1R5G5B5()
{
    if (m_nBitCount < 24 || !m_pData)
        return FALSE;
    WORD* pNew = new WORD[m_nWidth * m_nHeight];
    if (!pNew)
        return FALSE;

    const BYTE* p = m_pData;
    WORD* q = pNew;
    if (m_nBitCount == 24)
    {
        for (int y = 0; y < m_nHeight; ++y)
        {
            for (int x = 0; x < m_nWidth; ++x, ++q)
            {
                *q = (WORD)((p[0] >> 3) | (((p[1] >> 3) | (((p[2] >> 3) | 0x20) << 5)) << 5));
                p += 3;
            }
        }
    }
    else
    {
        for (int y = 0; y < m_nHeight; ++y)
        {
            for (int x = 0; x < m_nWidth; ++x, ++q)
            {
                WORD w = (WORD)((p[0] >> 3) | (((p[1] >> 3) | ((p[2] >> 3) << 5)) << 5));
                if (p[3])
                    w |= 0x8000;
                p += 4;
                *q = w;
            }
        }
    }
    delete[] m_pData;
    m_pData = (BYTE*)pNew;
    m_nPitch = 2 * m_nWidth;
    m_nBitCount = 16;
    m_nFormat = 2;
    return TRUE;
}

// 0xBB9D80
BOOL CTga::ConvertToR5G6B5()
{
    if (m_nBitCount < 24 || !m_pData)
        return FALSE;
    WORD* pNew = new WORD[m_nWidth * m_nHeight];
    if (!pNew)
        return FALSE;

    const BYTE* p = m_pData;
    WORD* q = pNew;
    if (m_nBitCount == 24)
    {
        for (int y = 0; y < m_nHeight; ++y)
        {
            for (int x = 0; x < m_nWidth; ++x, ++q)
            {
                *q = (WORD)((p[0] >> 3) | (((p[1] >> 2) | ((p[2] >> 3) << 6)) << 5));
                p += 3;
            }
        }
    }
    else
    {
        for (int y = 0; y < m_nHeight; ++y)
        {
            for (int x = 0; x < m_nWidth; ++x, ++q)
            {
                *q = (WORD)((p[0] >> 3) | (((p[1] >> 2) | ((p[2] >> 3) << 6)) << 5));
                p += 4;
            }
        }
    }
    delete[] m_pData;
    m_pData = (BYTE*)pNew;
    m_nPitch = 2 * m_nWidth;
    m_nBitCount = 16;
    m_nFormat = 4;
    return TRUE;
}

// 0xBB9EF0
BOOL CTga::ConvertToA4R4G4B4()
{
    if (m_nBitCount < 24 || !m_pData)
        return FALSE;
    WORD* pNew = new WORD[m_nWidth * m_nHeight];
    if (!pNew)
        return FALSE;

    const BYTE* p = m_pData;
    WORD* q = pNew;
    if (m_nBitCount == 24)
    {
        for (int y = 0; y < m_nHeight; ++y)
        {
            for (int x = 0; x < m_nWidth; ++x, ++q)
            {
                *q = (WORD)((p[0] >> 4) | (((p[1] >> 4) | (((p[2] >> 4) | 0xF0) << 4)) << 4));
                p += 3;
            }
        }
    }
    else
    {
        for (int y = 0; y < m_nHeight; ++y)
        {
            for (int x = 0; x < m_nWidth; ++x)
            {
                *q = (WORD)((p[0] >> 4) | (((p[1] >> 4) | (((p[3] & 0xF0) | (p[2] >> 4)) << 4)) << 4));
                p += 4;
                ++q;
            }
        }
    }
    delete[] m_pData;
    m_nPitch = 2 * m_nWidth;
    m_pData = (BYTE*)pNew;
    m_nBitCount = 16;
    m_nFormat = 1;
    return TRUE;
}

// 0xBBA0D0
void CTga::SetPixel(int x, int y, STgaColor color)
{
    if (x >= 0 && y >= 0 && x < m_nWidth && y < m_nHeight)
    {
        BYTE* p = m_pData + y * m_nPitch + x * (m_nBitCount / 8);
        *p++ = color.byBlue;
        *p++ = color.byGreen;
        *p = color.byRed;
        if (m_nBitCount == 32)
            p[1] = color.byAlpha;
    }
}

// 0xBBA140
BOOL CTga::GetImageSize(LPCSTR pszFileName, int* pnWidth, int* pnHeight)
{
    HANDLE hFile = CreateFileA(pszFileName, GENERIC_READ, 0, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_ARCHIVE, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return FALSE;

    STgaHeader hdr;
    DWORD dwRead;
    ReadFile(hFile, &hdr, sizeof(hdr), &dwRead, NULL);
    CloseHandle(hFile);
    if (hdr.byColorMapType || (hdr.byImageType != 10 && hdr.byImageType != 2))
        return FALSE;
    *pnWidth = hdr.wWidth;
    *pnHeight = hdr.wHeight;
    return TRUE;
}

// 0xBBA280
STgaColor CTga::GetPixel(int x, int y)
{
    STgaColor color;
    if (x >= 0 && y >= 0 && x < m_nWidth && y < m_nHeight)
    {
        int nBitCount = m_nBitCount;
        const BYTE* p = m_pData + y * m_nPitch + x * (nBitCount / 8);
        color.byBlue = p[0];
        color.byGreen = p[1];
        color.byRed = p[2];
        if (nBitCount == 32)
            color.byAlpha = p[3];
        else
            color.byAlpha = 0xFF;
    }
    return color;
}

// 0xBBA310
void CTga::Resize(int nWidth, int nHeight)
{
    if (!m_pData)
        return;

    CTga tmp;
    tmp.Create(nWidth, nHeight);
    int nStepY = (m_nHeight << 16) / nHeight;
    int nStepX = (m_nWidth << 16) / nWidth;
    DWORD dwSrcY = 0;
    for (int y = 0; y < nHeight; ++y)
    {
        DWORD dwSrcX = 0;
        for (int x = 0; x < nWidth; ++x)
        {
            tmp.SetPixel(x, y, GetPixel(dwSrcX >> 16, dwSrcY >> 16));
            dwSrcX += nStepX;
        }
        dwSrcY += nStepY;
    }
    Release();
    *this = tmp;
    tmp.m_pData = NULL;
}

// 0xBBA450
void CTga::CopyChannel(int nSrc, int nDst)
{
    // Channel number -> byte of STgaColor (alpha, red, green, blue).
    int nFrom = 0;
    int nTo = 0;
    switch (nSrc)
    {
    case 0: nFrom = 3; break;
    case 1: nFrom = 0; break;
    case 2: nFrom = 1; break;
    case 3: nFrom = 2; break;
    }
    switch (nDst)
    {
    case 0: nTo = 3; break;
    case 1: nTo = 0; break;
    case 2: nTo = 1; break;
    case 3: nTo = 2; break;
    }
    for (int y = 0; y < m_nHeight; ++y)
    {
        for (int x = 0; x < m_nWidth; ++x)
        {
            STgaColor color = GetPixel(x, y);
            ((BYTE*)&color)[nTo] = ((BYTE*)&color)[nFrom];
            SetPixel(x, y, color);
        }
    }
}

// 0xBBA600
BOOL CTga::ConvertTo32()
{
    if (m_nBitCount < 24 || !m_pData)
        return FALSE;
    if (m_nBitCount != 32)
    {
        CTga tmp;
        tmp.Create(m_nWidth, m_nHeight);
        for (int y = 0; y < m_nHeight; ++y)
        {
            for (int x = 0; x < m_nWidth; ++x)
                tmp.SetPixel(x, y, GetPixel(x, y));
        }
        Release();
        *this = tmp;
        tmp.m_pData = NULL;
    }
    return TRUE;
}

// 0xBBA720. The archive's inline constructor, reads (CJArchiveFm::ReadValue), Skip (out-of-line
// 0x43CE10) and destructor (inline at the early returns, 0x425D70 after the failed allocation).
// BUG(CL-008) as in Load. The version check's result is not used.
BOOL CTga::LoadFromArchive(const char* pszName, IFileManager* pFileManager)
{
    pFileManager->CheckVersion(GFXDLL_INTERFACE_VERSION);
    CJArchiveFm ar;
    if (!pFileManager->OpenArchive(&ar, pszName, GENERIC_READ, 0))
        return FALSE;

    STgaHeader hdr;
    ar.Read((char*)&hdr, sizeof(hdr));
    if (hdr.byColorMapType || (hdr.byImageType != 10 && hdr.byImageType != 2))
        return FALSE;
    if (hdr.byIdLength)
        ar.Skip(hdr.byIdLength);

    Release();   // the pixels of a previous load
    m_nBitCount = hdr.byBitCount;
    m_nHeight = hdr.wHeight;
    m_nWidth = hdr.wWidth;
    m_nPitch = hdr.wWidth * (m_nBitCount / 8);
    m_pData = new BYTE[m_nPitch * m_nHeight + 128 * 4];   // Not in the original (fix): the slack of Load
    if (!m_pData)
    {
        Release();
        return FALSE;
    }

    for (int y = 0; y < m_nHeight; ++y)
    {
        BYTE* p;
        if (hdr.byDescriptor & 0x10)
            p = m_pData + y * m_nPitch;
        else
            p = m_pData + m_nPitch * (m_nHeight - y - 1);
        if (hdr.byImageType == 10)
        {
            BYTE byPacket, byBlue, byGreen, byRed, byAlpha;
            if (m_nBitCount == 24)
            {
                int nCount = 0;
                while (nCount < m_nWidth)
                {
                    ar.ReadValue(byPacket);
                    WORD n = (WORD)((byPacket & 0x7F) + 1);
                    if (byPacket & 0x80)
                    {
                        // Run packet: one pixel n times.
                        ar.ReadValue(byBlue);
                        ar.ReadValue(byGreen);
                        ar.ReadValue(byRed);
                        if (n)
                        {
                            nCount += n;
                            do
                            {
                                *p++ = byBlue;
                                *p++ = byGreen;
                                --n;
                                *p++ = byRed;
                            } while (n);
                        }
                    }
                    else
                    {
                        // Raw packet: n pixels follow.
                        nCount += n;
                        do
                        {
                            --n;
                            ar.ReadValue(byBlue);
                            ar.ReadValue(byGreen);
                            ar.ReadValue(byRed);
                            *p++ = byBlue;
                            *p++ = byGreen;
                            *p++ = byRed;
                        } while (n);
                    }
                }
            }
            else
            {
                int nCount = 0;
                while (nCount < m_nWidth)
                {
                    ar.ReadValue(byPacket);
                    WORD n = (WORD)((byPacket & 0x7F) + 1);
                    if (byPacket & 0x80)
                    {
                        ar.ReadValue(byBlue);
                        ar.ReadValue(byGreen);
                        ar.ReadValue(byRed);
                        ar.ReadValue(byAlpha);
                        if (n)
                        {
                            nCount += n;
                            do
                            {
                                *p++ = byBlue;
                                *p++ = byGreen;
                                *p++ = byRed;
                                --n;
                                *p++ = byAlpha;
                            } while (n);
                        }
                    }
                    else
                    {
                        nCount += n;
                        do
                        {
                            --n;
                            ar.ReadValue(byBlue);
                            ar.ReadValue(byGreen);
                            ar.ReadValue(byRed);
                            ar.ReadValue(byAlpha);
                            *p++ = byBlue;
                            *p++ = byGreen;
                            *p++ = byRed;
                            *p++ = byAlpha;
                        } while (n);
                    }
                }
            }
        }
        else
        {
            ar.Read((char*)p, m_nPitch);
        }
    }
    return TRUE;
}
