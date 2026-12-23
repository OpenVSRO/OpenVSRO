// ImageTrans.dll, rebuilt from the original 32-bit DLL (12328960 bytes, sha256 8d723726...; VC++
// 2005, /MT, zlib 1.1.4, IJG libjpeg 6a) so that the Gateway server can load it as a 64-bit
// process; it builds for x86 as well. Addresses are the original's (image base 0x10000000).
//
// The original's own CRT matters for the result: every image starts with srand(_time64(NULL)) on
// the DLL's rand() state (this DLL links the static CRT too, so it has its own state as well),
// and the drawing, distortion and noise use rand() in the original's order, so the same second
// and parameters make the same image as the original. The float steps follow the original's x87
// code (53-bit precision, values stored as float where it stores them), which SSE gives
// bit for bit. memcpy of the original CRT copies overlapping buffers correctly; the overlapping
// copies here are memmove.

#define IMAGETRANS_EXPORTS
#include <windows.h>
#include <math.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <string>

#include "zlib.h"
#include "ImageTrans.h"
#include "resource.h"

// IJG libjpeg (ThirdParty\jpeg-6b; the original has 6a): no extern "C" in jpeglib.h, XMD_H keeps
// jmorecfg.h from redeclaring INT16 / INT32, FAR is re-#defined by it.
#ifndef XMD_H
#define XMD_H
#endif
#undef FAR
extern "C"
{
#include "jpeglib.h"
}

namespace
{

// ---------------------------------------------------------------------------------------------
// The bitmap font (0x10034000): one glyph per UTF-16 code unit.

struct SGlyph
{
    int  nCode;         // +0   the code unit itself
    int  nWidth;        // +4   pixels per row
    int  nAdvance;      // +8
    int  nHeight;       // +C   rows
    BYTE abBits[168];   // +10  33 rows of 5 bytes, bit x % 8 of byte x / 8
};
C_ASSERT(sizeof(SGlyph) == 184);

enum
{
    GLYPH_ROW_BYTES = 5,
    LINE_HEIGHT     = 33,       // sub_10004120
};

SGlyph g_aGlyph[0x10000];
UINT   g_uCodePage;             // 0x10BB61B0, 0 until fnImageTransSetCodePage

// The RCDATA glyph table (zlib) into g_aGlyph; FALSE if it is not there whole.
BOOL LoadGlyphs(HMODULE hModule)
{
    HRSRC hRes = FindResourceA(hModule, MAKEINTRESOURCEA(IDR_GLYPHS), (LPCSTR)RT_RCDATA);
    if (!hRes)
        return FALSE;
    HGLOBAL hData = LoadResource(hModule, hRes);
    const Bytef* pData = hData ? (const Bytef*)LockResource(hData) : NULL;
    if (!pData)
        return FALSE;
    uLongf cbGlyphs = sizeof(g_aGlyph);
    if (uncompress((Bytef*)g_aGlyph, &cbGlyphs, pData, SizeofResource(hModule, hRes)) != Z_OK
        || cbGlyphs != sizeof(g_aGlyph))
        return FALSE;
    for (int i = 0; i < 0x10000; ++i)
        if (g_aGlyph[i].nCode != i)
            return FALSE;
    return TRUE;
}

// sub_10003A90: the width of the text with the middle spacing; returns the spacing.
int MeasureText(const wchar_t* pszText, int nMinGap, int nMaxGap, int* pnWidth)
{
    int nMin = nMinGap < 1 ? 1 : nMinGap;
    int nMax = nMaxGap < nMin ? nMin : nMaxGap;
    int nGap = (nMax + nMin) / 2;
    *pnWidth = 0;
    for (; *pszText; ++pszText)
        *pnWidth += nGap + g_aGlyph[(WORD)*pszText].nAdvance;
    return nGap;
}

// sub_10003AF0: the glyphs as 0 / 1 bytes into pDest (nPitch bytes per row) from x, y; a glyph
// whose pen position passes nMaxX ends the text. Returns that character, or NULL.
const wchar_t* DrawText(int x, int y, const wchar_t* pszText, BYTE* pDest, int nPitch, int nMaxX,
                        int nMaxY, int nMinGap, int nMaxGap)
{
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (nMinGap < 1)
        nMinGap = 1;
    if (nMaxGap < nMinGap)
        nMaxGap = nMinGap;
    for (; *pszText; ++pszText)
    {
        const SGlyph& glyph = g_aGlyph[(WORD)*pszText];
        BYTE* pRow = pDest + x + nPitch * y;
        x += nMaxGap + rand() % nMinGap - nMinGap + glyph.nAdvance;
        if (x > nMaxX)
            return pszText;
        for (int nRow = 0; nRow < glyph.nHeight && nRow + y < nMaxY; ++nRow, pRow += nPitch)
        {
            const BYTE* pBits = glyph.abBits + nRow * GLYPH_ROW_BYTES;
            for (int nCol = 0; nCol < glyph.nWidth; ++nCol)
                pRow[nCol] = ((pBits[nCol / 8] >> (nCol % 8)) & 1) != 0;
        }
    }
    return NULL;
}

// The noise pixel of the shear fill: 1 with the odds 1 / nOdds.
BYTE NoisePixel(int nOdds)
{
    return nOdds > 0 && rand() % nOdds == 0;
}

// sub_10003C60: pSrc (0 / 1 bytes, nWidth x nHeight) rotated by nAngle degrees and scaled by
// nScale percent around the centre into pDest, with noise pixels; then each row shifted right by
// 0-2 pixels, the rows sheared by nShear (16.16 per row) and nLines edge-to-edge lines drawn.
void Distort(BYTE* pDest, const BYTE* pSrc, int nWidth, int nHeight, int nAngle, int nScale,
             int nNoise, int nShear, int nLines)
{
    float fRadian = (float)((double)nAngle / 180.0 * 3.141592025756836);
    int nOdds = 100 - (nNoise >= 100 ? 99 : nNoise);
    if (nOdds < 0)
        nOdds = 0;
    float fZoom = (float)(100.0 / (double)nScale);
    float fCos = (float)cos((double)fRadian);
    float fCosZ = fCos * fZoom;
    float fSin = (float)sin((double)fRadian);
    float fSinZ = fSin * fZoom;
    float fSinZNeg = -fSinZ;
    int nHalfW = nWidth / 2;
    int nHalfH = nHeight / 2;
    BYTE* p = pDest;
    for (int y = nHeight / -2; y < nHeight / -2 + nHeight; ++y)
    {
        for (int x = nWidth / -2; x < nWidth / -2 + nWidth; ++x, ++p)
        {
            if (nOdds > 0 && rand() % nOdds == 0)
            {
                *p = 1;
                continue;
            }
            float fx = (float)x;
            float fy = (float)y;
            int sx = (int)((double)fx * fCosZ + (double)fy * fSinZNeg + (double)nHalfW);
            int sy = (int)((double)fx * fSinZ + (double)fy * fCosZ + (double)nHalfH);
            if (sx < 0 || sy < 0 || sx >= nWidth || sy >= nHeight)
                *p = 0;
            else
                *p = pSrc[sx + nWidth * sy];
        }
    }

    p = pDest;
    for (int nRow = nHeight; nRow > 0; --nRow, p += nWidth)
    {
        int nShift = 0;
        while (rand() % 3 != 1)
        {
            if (nShift++ >= 2)
                break;
            memmove(p + 1, p, nWidth - 1);
        }
    }

    if (nShear)
    {
        int nOffset = nShear * nHeight / -2;
        p = pDest;
        for (int nRow = nHeight; nRow > 0; --nRow, nOffset += nShear, p += nWidth)
        {
            int d = nOffset >> 16;
            if (d > 0)
            {
                memmove(p + d, p, nWidth - d);
                for (int i = 0; i < d; ++i)
                    p[i] = NoisePixel(nOdds);
            }
            else if (d < 0)
            {
                memmove(p, p - d, d + nWidth);
                BYTE* pFill = p + d + nWidth;
                for (int i = 0; i < -d; ++i)
                    pFill[i] = NoisePixel(nOdds);
            }
        }
    }

    for (int n = nLines; n > 0; --n)
    {
        int x1 = 0, y1 = 0, x2 = 0, y2 = 0;
        int nEdge1 = rand() % 4;
        switch (nEdge1)
        {
        case 0: y1 = 0;            x1 = rand() % nWidth;  break;
        case 1: x1 = nWidth - 1;   y1 = rand() % nHeight; break;
        case 2: y1 = nHeight - 1;  x1 = rand() % nWidth;  break;
        case 3: x1 = 0;            y1 = rand() % nHeight; break;
        }
        int nEdge2;
        do
            nEdge2 = rand() % 4;
        while (nEdge2 == nEdge1);
        switch (nEdge2)
        {
        case 0: y2 = 0;            x2 = rand() % nWidth;  break;
        case 1: x2 = nWidth - 1;   y2 = rand() % nHeight; break;
        case 2: y2 = nHeight - 1;  x2 = rand() % nWidth;  break;
        case 3: x2 = 0;            y2 = rand() % nHeight; break;
        }

        // 16.16 steps along the longer axis; the sign test is bit 15 of the difference.
        int dx = (x2 - x1) << 16;
        int dy = (y2 - y1) << 16;
        int nAbsX = ((x2 - x1) & 0x8000) ? -65536 * (x2 - x1) : dx;
        int nAbsY = ((y2 - y1) & 0x8000) ? -65536 * (y2 - y1) : dy;
        if (nAbsX < nAbsY)
        {
            if (y1 > y2)
            {
                int t = x1; x1 = x2; x2 = t;
                t = y1; y1 = y2; y2 = t;
                dx = -dx;
            }
            int nCount = y2 - y1 + 1;
            int nStep = dx / nCount;
            int fxp = x1 << 16;
            BYTE* pRow = pDest + nWidth * y1;
            for (; nCount; --nCount, pRow += nWidth)
            {
                pRow[fxp >> 16] = 1;
                fxp += nStep;
            }
        }
        else
        {
            if (x1 > x2)
            {
                int t = x1; x1 = x2; x2 = t;
                t = y1; y1 = y2; y2 = t;
                dy = -dy;
            }
            int nStep = dy / (x2 - x1 + 1);
            int fyp = y1 << 16;
            for (int x = x1; x <= x2; ++x)
            {
                pDest[x + nWidth * (fyp >> 16)] = 1;
                fyp += nStep;
            }
        }
    }
}

// The text image of every export (0x100079F0 / 0x100077A0 up to the output): the glyphs centred
// into pText, the distorted image into pImage, both nPitch x nHeight; nPitch is the width
// rounded up to 8.
void MakeImage(BYTE* pText, BYTE* pImage, int nPitch, int nHeight, const wchar_t* pszText,
               int nMinGap, int nMaxGap, int nAngle, int nScale, int nNoise, int nShear,
               int nLines)
{
    int nTextWidth;
    memset(pText, 0, nPitch * nHeight);
    memset(pImage, 0, nPitch * nHeight);
    MeasureText(pszText, nMinGap, nMaxGap, &nTextWidth);
    DrawText((nPitch - nTextWidth) / 2, (nHeight - LINE_HEIGHT) / 2, pszText, pText, nPitch,
             nPitch, nHeight, nMinGap, nMaxGap);
    Distort(pImage, pText, nPitch, nHeight, nAngle, nScale, nNoise, nShear, nLines);
}

// ---------------------------------------------------------------------------------------------
// The JPEG file (sub_1000CBF0).

struct SJpegError
{
    jpeg_error_mgr  pub;
    jmp_buf         jb;
};

// 0x1000C080: the message is formatted (and not shown), then back to the setjmp.
void JpegErrorExit(j_common_ptr pInfo)
{
    char szMessage[JMSG_LENGTH_MAX];
    (*pInfo->err->format_message)(pInfo, szMessage);
    longjmp(((SJpegError*)pInfo->err)->jb, 1);
}

// The libjpeg part, no C++ objects (the setjmp).
int WriteJpeg(FILE* pFile, const BYTE* pPixels, unsigned nWidth, unsigned nHeight, int bColor,
              int nQuality)
{
    jpeg_compress_struct cinfo;
    SJpegError err;
    cinfo.err = jpeg_std_error(&err.pub);
    err.pub.error_exit = JpegErrorExit;
    if (setjmp(err.jb))
    {
        jpeg_destroy_compress(&cinfo);
        return 0;
    }
    jpeg_create_compress(&cinfo);
    jpeg_stdio_dest(&cinfo, pFile);
    cinfo.image_width = nWidth;
    cinfo.image_height = nHeight;
    cinfo.input_components = bColor ? 3 : 1;
    cinfo.in_color_space = bColor ? JCS_RGB : JCS_GRAYSCALE;
    jpeg_set_defaults(&cinfo);
    jpeg_set_quality(&cinfo, nQuality, TRUE);
    jpeg_start_compress(&cinfo, TRUE);
    while (cinfo.next_scanline < cinfo.image_height)
    {
        JSAMPROW pRow = (JSAMPROW)pPixels + (bColor ? 3 : 1) * nWidth * cinfo.next_scanline;
        jpeg_write_scanlines(&cinfo, &pRow, 1);
    }
    jpeg_finish_compress(&cinfo);
    jpeg_destroy_compress(&cinfo);
    return 1;
}

// pRGB (3 bytes per pixel) as the JPEG file pszDirectory + pszFileName: in colour, or (bColor 0)
// as gray = byte1 * 0.587 + byte0 * 0.299 + byte2 * 0.114. Returns 1 when written.
// Not as the original: the gray buffer, the file and the libjpeg object are also released when
// the file cannot be opened or libjpeg fails (the original kept them).
int WriteJpegFile(const char* pszDirectory, const char* pszFileName, const BYTE* pRGB,
                  unsigned nWidth, unsigned nHeight, int bColor, int nQuality)
{
    if (!pRGB || !nWidth || !nHeight)
        return 0;
    BYTE* pGray = NULL;
    if (!bColor)
    {
        pGray = new BYTE[nHeight * nWidth];
        const BYTE* pSrc = pRGB;
        BYTE* pDest = pGray;
        for (unsigned y = 0; y < nHeight; ++y)
            for (unsigned x = 0; x < nWidth; ++x, pSrc += 3)
                *pDest++ = (BYTE)(int)((double)pSrc[1] * 0.587 + (double)pSrc[0] * 0.299
                                       + (double)pSrc[2] * 0.114);
    }
    std::string strPath(pszDirectory);
    strPath.append(pszFileName, strlen(pszFileName));
    FILE* pFile = NULL;
    int nResult = 0;
    if (fopen_s(&pFile, strPath.c_str(), "wb") != 0)
    {
        char szMessage[250];
        sprintf_s(szMessage, sizeof(szMessage), "JpegFile :\nCan't open %s\n", pszFileName);
    }
    else
    {
        nResult = WriteJpeg(pFile, bColor ? pRGB : pGray, nWidth, nHeight, bColor, nQuality);
        fclose(pFile);
    }
    delete[] pGray;
    return nResult;
}

// The char text in the code page as UTF-16 (0x10007BB0 / 0x10007910). Not as the original: one
// more character in the buffer, for the terminator of a 512-character text (the original wrote
// it past the end).
void ToWide(const char* pszText, wchar_t (&szWide)[513])
{
    szWide[MultiByteToWideChar(g_uCodePage, 0, pszText, (int)strlen(pszText), szWide, 512)] = 0;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The exports.

int fnImageTransGetModuleVersion()
{
    return 1000;
}

int fnImageTransSetCodePage(unsigned long dwCodePage)
{
    g_uCodePage = dwCodePage;
    return 0;
}

// 0x100079F0. The bits are ORed into the text buffer, which still holds the glyphs: bit 0 of
// output byte k also takes the undistorted glyph pixel k (the first height / 8 rows; empty with
// the Gateway's 200 x 64 and its 33-row text from row 15). Not as the original: the buffers are
// also released when the compression fails.
int fnImageTransToMemW(unsigned char* pBuffer, long cbBuffer, long nWidth, long nHeight,
                       wchar_t* pszText, long nMinGap, long nMaxGap, long nAngle, long nScale,
                       long nNoise, long nShear, long nLines)
{
    srand((unsigned)_time64(NULL));
    int nPitch = (int)(((unsigned)nWidth + 7) & 0xFFFFFFF8);
    BYTE* pText = new BYTE[nHeight * nPitch];
    BYTE* pImage = new BYTE[nHeight * nPitch];
    MakeImage(pText, pImage, nPitch, nHeight, pszText, nMinGap, nMaxGap, nAngle, nScale, nNoise,
              nShear, nLines);
    for (int y = 0, i = 0; y < nHeight; ++y)
        for (int x = 0; x < nPitch; ++x, ++i)
            if (pImage[i])
                pText[i / 8] |= (BYTE)(1 << (x & 7));
    uLongf cbPacked = (uLongf)cbBuffer;
    int nResult = 0;
    if (compress2(pBuffer + 8, &cbPacked, pText, nHeight * (nPitch / 8), 9) == Z_OK)
    {
        WORD* pHeader = (WORD*)pBuffer;
        pHeader[0] = (WORD)cbPacked;
        pHeader[1] = (WORD)(nPitch * (nHeight + 1));
        pHeader[2] = (WORD)nPitch;
        pHeader[3] = (WORD)nHeight;
        nResult = (int)cbPacked + 8;
    }
    delete[] pText;
    delete[] pImage;
    return nResult;
}

int fnImageTransToMem(unsigned char* pBuffer, long cbBuffer, long nWidth, long nHeight,
                      char* pszText, long nMinGap, long nMaxGap, long nAngle, long nScale,
                      long nNoise, long nShear, long nLines)
{
    wchar_t szText[513];
    ToWide(pszText, szText);
    return fnImageTransToMemW(pBuffer, cbBuffer, nWidth, nHeight, szText, nMinGap, nMaxGap,
                              nAngle, nScale, nNoise, nShear, nLines);
}

// 0x100077A0: the image as RGB (255 for a set pixel), written as grayscale.
int fnImageTransToJpegW(char* pszDirectory, char* pszFileName, long nWidth, long nHeight,
                        long nQuality, wchar_t* pszText, long nMinGap, long nMaxGap, long nAngle,
                        long nScale, long nNoise, long nShear, long nLines)
{
    srand((unsigned)_time64(NULL));
    int nPitch = (int)(((unsigned)nWidth + 7) & 0xFFFFFFF8);
    BYTE* pText = new BYTE[nHeight * nPitch];
    BYTE* pImage = new BYTE[nHeight * nPitch];
    MakeImage(pText, pImage, nPitch, nHeight, pszText, nMinGap, nMaxGap, nAngle, nScale, nNoise,
              nShear, nLines);
    BYTE* pRGB = new BYTE[3 * nHeight * nPitch];
    BYTE* p = pRGB;
    for (int i = 0; i < nHeight * nPitch; ++i, p += 3)
        p[0] = p[1] = p[2] = pImage[i] ? 0xFF : 0;
    int bResult = WriteJpegFile(pszDirectory, pszFileName, pRGB, nPitch, nHeight, 0, nQuality)
                  != 0;
    delete[] pRGB;
    delete[] pText;
    delete[] pImage;
    return bResult;
}

int fnImageTransToJpeg(char* pszDirectory, char* pszFileName, long nWidth, long nHeight,
                       long nQuality, char* pszText, long nMinGap, long nMaxGap, long nAngle,
                       long nScale, long nNoise, long nShear, long nLines)
{
    wchar_t szText[513];
    ToWide(pszText, szText);
    return fnImageTransToJpegW(pszDirectory, pszFileName, nWidth, nHeight, nQuality, szText,
                               nMinGap, nMaxGap, nAngle, nScale, nNoise, nShear, nLines);
}

// The glyph table is uncompressed when the DLL is loaded; without it the load fails
// (LoadLibrary returns NULL and the Gateway logs "Failed To Load ImageTrans.dll").
BOOL APIENTRY DllMain(HMODULE hModule, DWORD dwReason, LPVOID)
{
    if (dwReason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(hModule);
        return LoadGlyphs(hModule);
    }
    return TRUE;
}
