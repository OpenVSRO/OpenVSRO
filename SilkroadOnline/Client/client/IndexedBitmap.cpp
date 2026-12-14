#include "client/IndexedBitmap.h"

#include <stdlib.h>
#include <string.h>

#include "client/CGlobalDataManager.h"      // g_GlobalDataManager.m_abSilkData

namespace
{
    const WORD kBitmapMagic = 0x4D42;       // "BM"
    const int  kPaletteColors = 256;
}

// 0x4F9D70
int BmpToPaletteIndices(const char* pszPath, BYTE* pabyIndices, const BYTE* pabyPalette)
{
    if (!pabyIndices)
        return 3;

    HANDLE hFile = CreateFileA(pszPath, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return 1;

    BITMAPFILEHEADER fileHeader;
    memset(&fileHeader, 0, sizeof(fileHeader));     // the original leaves it unset when the read fails
    DWORD dwRead;
    ReadFile(hFile, &fileHeader, sizeof(fileHeader), &dwRead, NULL);
    if (fileHeader.bfType != kBitmapMagic)
    {
        CloseHandle(hFile);
        return 2;
    }

    // The info header (and whatever lies between it and the pixels).
    const DWORD dwHeaderBytes = fileHeader.bfOffBits - sizeof(BITMAPFILEHEADER);
    BITMAPINFOHEADER* pInfo = static_cast<BITMAPINFOHEADER*>(::operator new(dwHeaderBytes));
    ReadFile(hFile, pInfo, dwHeaderBytes, &dwRead, NULL);
    if (pInfo->biBitCount != 24 || pInfo->biWidth != kCrestBitmapSide || pInfo->biHeight != kCrestBitmapSide)
    {
        free(pInfo);                    // ::operator new is malloc in this CRT
        CloseHandle(hFile);
        return 2;
    }

    const int nRows = abs(pInfo->biHeight);
    const int nRowBytes = 3 * kCrestBitmapSide;
    BYTE* pabyPixels = static_cast<BYTE*>(::operator new(nRowBytes * nRows));
    ReadFile(hFile, pabyPixels, nRowBytes * nRows, &dwRead, NULL);

    BYTE byBestIndex = 0;
    const BYTE* pabyRow = pabyPixels;
    for (int nRow = 0; nRow < nRows; ++nRow, pabyRow += nRowBytes)
    {
        const unsigned int nWidth = 0x30 / (pInfo->biBitCount >> 3);     // pixels per row
        for (unsigned int nColumn = 0; nColumn < nWidth; ++nColumn)
        {
            // Bitmap pixels are blue, green, red; the palette is red, green, blue.
            const int nBlue = pabyRow[3 * nColumn];
            const int nGreen = pabyRow[3 * nColumn + 1];
            const int nRed = pabyRow[3 * nColumn + 2];
            unsigned int nBestDistance = (unsigned int)-1;
            for (int nColor = 0; nColor < kPaletteColors; ++nColor)
            {
                const BYTE* pabyColor = pabyPalette + 3 * nColor;
                const unsigned int nDistance = abs(nRed - pabyColor[0]) + abs(nGreen - pabyColor[1]) +
                                               abs(nBlue - pabyColor[2]);
                if (nBestDistance >= nDistance)
                {
                    nBestDistance = nDistance;
                    byBestIndex = (BYTE)nColor;
                }
            }
            pabyIndices[nColumn + nRow * nWidth] = byBestIndex;
        }
    }

    free(pabyPixels);                   // ::operator new is malloc in this CRT
    free(pInfo);
    CloseHandle(hFile);
    return 0;
}

// 0x4FB2A0
int WriteIndexedBmpWithTag(const LString& strSource, const LString& strDest, DWORD dwTag)
{
    HANDLE hSource = CreateFileA(strSource.c_str(), GENERIC_READ, 0, NULL, OPEN_EXISTING,
                                 FILE_ATTRIBUTE_NORMAL, NULL);
    if (hSource == INVALID_HANDLE_VALUE)
        return 0;

    BYTE abyIndices[kCrestImageBytes];
    DWORD dwRead;
    ReadFile(hSource, abyIndices, sizeof(abyIndices), &dwRead, NULL);
    if (dwRead != sizeof(abyIndices))
    {
        CloseHandle(hSource);
        return 0;
    }
    CloseHandle(hSource);

    BITMAPFILEHEADER fileHeader;
    memset(&fileHeader, 0, sizeof(fileHeader));
    fileHeader.bfType = kBitmapMagic;
    BITMAPINFOHEADER info;
    info.biSize = sizeof(BITMAPINFOHEADER);
    info.biWidth = kCrestBitmapSide;
    info.biHeight = kCrestBitmapSide;
    info.biPlanes = 1;
    info.biBitCount = 8;
    info.biCompression = BI_RGB;
    info.biSizeImage = kCrestImageBytes;
    info.biXPelsPerMeter = 0;
    info.biYPelsPerMeter = 0;
    info.biClrUsed = kPaletteColors;
    info.biClrImportant = 0;

    // The file layout: file header, info header, palette, indices, tag.
    const DWORD dwPaletteBytes = kPaletteColors * sizeof(RGBQUAD);
    fileHeader.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + dwPaletteBytes;
    fileHeader.bfSize = fileHeader.bfOffBits + kCrestImageBytes;

    // The silk.dat palette is an address of the global data manager, never NULL.
    const BYTE* pabyPalette = g_GlobalDataManager.m_abSilkData;
    RGBQUAD* paQuads = static_cast<RGBQUAD*>(::operator new(dwPaletteBytes));
    for (int nColor = 0; nColor < kPaletteColors; ++nColor)
    {
        paQuads[nColor].rgbBlue = pabyPalette[3 * nColor + 2];
        paQuads[nColor].rgbGreen = pabyPalette[3 * nColor + 1];
        paQuads[nColor].rgbRed = pabyPalette[3 * nColor];
        // Not in the original (fix): the original wrote rgbReserved uninitialized.
        paQuads[nColor].rgbReserved = 0;
    }

    // Not in the original (fix): the original wrote to a failed destination and deleted the source anyway.
    HANDLE hDest = CreateFileA(strDest.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hDest == INVALID_HANDLE_VALUE)
    {
        free(paQuads);
        return 0;
    }
    WriteFile(hDest, &fileHeader, sizeof(fileHeader), &dwRead, NULL);
    WriteFile(hDest, &info, sizeof(info), &dwRead, NULL);
    WriteFile(hDest, paQuads, dwPaletteBytes, &dwRead, NULL);
    WriteFile(hDest, abyIndices, sizeof(abyIndices), &dwRead, NULL);
    WriteFile(hDest, &dwTag, sizeof(dwTag), &dwRead, NULL);
    free(paQuads);                      // ::operator new is malloc in this CRT
    CloseHandle(hDest);
    DeleteFileA(strSource.c_str());
    return 1;
}
