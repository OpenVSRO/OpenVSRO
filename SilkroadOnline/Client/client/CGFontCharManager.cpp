#include "client/renderer/GfxTypes.h"
#include "CGFontCharManager.h"
#include "client/renderer/GfxTexture.h"
#include "GFXFileManager/FileManager.h"  // IFileManager (the media pack reader)
#include "CGame.h"                // g_Game: the media pack (m_pMediaFM) and the client settings
#include "CGFXMainFrame.h"        // g_pMainFrame->GetFontHandle
#include "BSLib/BSDebug.h"        // BSAssertDialog (0x49E490)
#include <d3d9.h>
#include <string.h>               // memset, memcpy
#include "CTextureMgr.h"          // AllocTexDescRegion / ReleaseTexDescRegion (the glyph atlas strips)

// The memory DC the glyphs are rasterised in (0x0110FAB0; CNGFontCharManager.cpp).
extern HDC g_hEngineDC_110FAB0;

CGFontCharManager g_GFontCharManager;   // 0x00EEDD28 (static initialiser call 0xD75BA5, exit 0xD7CB60)
SNGFontVertex g_aGFontQuad_EEDDA8[4];   // 0x00EEDDA8

namespace
{
    const char kCGFontCharManagerSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\GFontChar.cpp";

    // The pitch of the 16-bit alpha scratch rows, in WORDs.
    const int kScratchPitch = 128;

    // The metrics of a glyph GDI cannot outline: a 7 x 9 cell.
    void SetFallbackMetrics(GLYPHMETRICS* pMetrics)
    {
        pMetrics->gmBlackBoxX = 7;
        pMetrics->gmBlackBoxY = 9;
        pMetrics->gmptGlyphOrigin.x = 0;
        pMetrics->gmptGlyphOrigin.y = 9;
        pMetrics->gmCellIncX = 7;
        pMetrics->gmCellIncY = 0;
    }
}

// 0x8B2980
CGFontCharManager::CGFontCharManager()
{
    // m_poolChar and m_cache by their constructors (0x8B2860 for the cache).
    m_cache.m_pfnLoad = &CGFontCharManager::RenderGlyphToTexture;
    m_cache.m_pfnFree = &CGFontCharManager::FreeGlyphEntry;
    m_cache.m_pOwner = this;

    for ( int i = 0; i < 4; ++i )
    {
        g_aGFontQuad_EEDDA8[i].z = 1.0f;
        g_aGFontQuad_EEDDA8[i].rhw = 0.1f;
    }
    g_aGFontQuad_EEDDA8[0].u = 0.0f; g_aGFontQuad_EEDDA8[0].v = 0.0f;
    g_aGFontQuad_EEDDA8[1].u = 1.0f; g_aGFontQuad_EEDDA8[1].v = 0.0f;
    g_aGFontQuad_EEDDA8[2].u = 1.0f; g_aGFontQuad_EEDDA8[2].v = 1.0f;
    g_aGFontQuad_EEDDA8[3].u = 0.0f; g_aGFontQuad_EEDDA8[3].v = 1.0f;
}

// 0x8B2A80
CGFontCharManager::~CGFontCharManager()
{
    // m_cache (0x8B28F0), then m_poolChar (CMemPool::Destroy 0x8B0840), by their destructors.
}

// 0x8B2750
SGFontChar* CGFontCharManager::AcquireGlyph(SNGFont* pFont, DWORD dwChar)
{
    // The face record's first word is the font's index in the main frame's font list (CreateFaces stores
    // the registration index there).
    const DWORD dwKey = (WORD)dwChar | ((((DWORD)pFont->height << 8) | pFont->curStyle) << 16);
    return m_cache.Acquire(&dwKey);
}

// 0x8B1F60
int CGFontCharManager::ReleaseGlyph(SGFontChar* pGlyph)
{
    const DWORD dwKey = pGlyph->dwKey;
    return m_cache.Release(&dwKey);
}

// 0x8B1F50
void CGFontCharManager::ClearGlyphCache()
{
    m_cache.DrainParked();
}

// 0x8B1110
void CGFontCharManager::FreeGlyphEntry(SGFontChar* pGlyph)
{
    ReleaseTexDescRegion(&pGlyph->tex);
    m_poolChar.Delete(pGlyph);
}

// 0x8B0A00
bool CGFontCharManager::RenderGlyphToTexture(const DWORD* pKey, SGFontChar** ppGlyph)
{
    SGFontChar* pGlyph = m_poolChar.New();
    *ppGlyph = pGlyph;
    pGlyph->dwState = 1;

    const WORD wChar = LOWORD(*pKey);
    MAT2 mat2;
    memset(&mat2, 0, sizeof(mat2));
    mat2.eM11.value = 1;
    mat2.eM22.value = 1;

    // The font of the key's index, in its current face (not the face style of the key).
    SNGFont* pFont = reinterpret_cast<SNGFont*>(g_pMainFrame->GetFontHandle(HIBYTE(HIWORD(*pKey))));
    SelectObject(g_hEngineDC_110FAB0, pFont->hFont[pFont->curStyle]);

    GLYPHMETRICS gm;
    DWORD dwSize = GetGlyphOutlineW(g_hEngineDC_110FAB0, wChar, GGO_BITMAP, &gm, 0, NULL, &mat2);
    if ( dwSize == GDI_ERROR )
    {
        dwSize = 36;
        SetFallbackMetrics(&gm);
    }
    BYTE abBitmap[5000];
    if ( GetGlyphOutlineW(g_hEngineDC_110FAB0, wChar, GGO_BITMAP, &gm, dwSize, abBitmap, &mat2) == GDI_ERROR )
    {
        // A character GDI cannot outline gets an empty 7 x 9 cell.
        memset(abBitmap, 0, sizeof(abBitmap));
        SetFallbackMetrics(&gm);
    }

    UINT nRowBytes = (gm.gmBlackBoxX + 7) >> 3;
    if ( nRowBytes <= 1 )
        nRowBytes = 1;
    const UINT nSourcePitch = (nRowBytes + 3) & ~3u;   // GGO_BITMAP rows are DWORD aligned
    int nRows = gm.gmBlackBoxY + pFont->tm[pFont->curStyle].tmAscent - gm.gmptGlyphOrigin.y;
    int nWidth = (int)gm.gmBlackBoxX;

    // 16-bit alpha scratch, kScratchPitch WORDs per row and 128 rows. A glyph that does not fit
    // fails like an oversized one below (the original writes past the scratch).
    if ( (int)gm.gmBlackBoxX > kScratchPitch || nRows > 128 )
    {
        m_poolChar.Delete(*ppGlyph);
        *ppGlyph = NULL;
        return false;
    }
    WORD awScratch[kScratchPitch * 128];
    for ( int nRow = 0; nRow < nRows; ++nRow )
        memset(&awScratch[nRow * kScratchPitch], 0, 2 * nWidth);

    if ( wChar != L' ' && (int)gm.gmBlackBoxY > 0 )
    {
        int nDestRow = nRows - 1;
        const BYTE* pSource = &abBitmap[nSourcePitch * (gm.gmBlackBoxY - 1)];
        for ( UINT nLine = gm.gmBlackBoxY; nLine; --nLine )
        {
            for ( int x = 0; x < (int)gm.gmBlackBoxX; ++x )
            {
                if ( ((pSource[x / 8] >> (7 - x % 8)) & 1) != 0 && x >= 0 && nDestRow >= 0 )
                    awScratch[nDestRow * kScratchPitch + x] = 0xFFFF;
            }
            pSource -= nSourcePitch;
            --nDestRow;
        }
    }

    // '0', 'I' and 'Y' of font 0 in face 0 come from bitmaps of the media pack when the client language
    // is 0: a 12-byte header, the width and height words, then one byte per pixel.
    if ( g_Game.m_settings.dwLanguage == 0 && HIWORD(*pKey) == 0 )
    {
        const char* pszBitmap = NULL;
        switch ( wChar )
        {
        case L'0': pszBitmap = "fonts\\0.dat"; break;
        case L'I': pszBitmap = "fonts\\i.dat"; break;
        case L'Y': pszBitmap = "fonts\\y.dat"; break;
        }
        HANDLE hFile = pszBitmap ? g_Game.m_pMediaFM->Open(pszBitmap, GENERIC_READ, 0) : INVALID_HANDLE_VALUE;
        if ( hFile != INVALID_HANDLE_VALUE )
        {
            DWORD dwRead;
            DWORD adwHeader[3] = { 0x56584D4A, 0, 0 };   // "JMXV" (overwritten by the read)
            WORD wBitmapWidth = 0;
            WORD wBitmapHeight = 0;
            g_Game.m_pMediaFM->Read(hFile, adwHeader, sizeof(adwHeader), &dwRead);
            g_Game.m_pMediaFM->Read(hFile, &wBitmapWidth, sizeof(wBitmapWidth), &dwRead);
            g_Game.m_pMediaFM->Read(hFile, &wBitmapHeight, sizeof(wBitmapHeight), &dwRead);
            for ( int nRow = 0; nRow < wBitmapHeight; ++nRow )
            {
                for ( int x = 0; x < wBitmapWidth; ++x )
                {
                    char cPixel;
                    g_Game.m_pMediaFM->Read(hFile, &cPixel, 1, &dwRead);
                    awScratch[nRow * kScratchPitch + x] = cPixel ? 0xFFFF : 0;
                }
            }
            nWidth = wBitmapWidth;
            nRows = wBitmapHeight;
            gm.gmCellIncX = 0;
            gm.gmBlackBoxX = 0;
            gm.gmptGlyphOrigin.x = 0;
            g_Game.m_pMediaFM->Close(hFile);
        }
    }

    if ( nWidth < 0 || nRows < 0 || nWidth > 2048 || nRows > 2048 )
    {
        m_poolChar.Delete(*ppGlyph);
        *ppGlyph = NULL;
        return false;
    }

    if ( AllocTexDescRegion(nWidth, nRows, &pGlyph->tex) < 0 )
    {
        ReleaseTexDescRegion(&pGlyph->tex);
        m_poolChar.Delete(*ppGlyph);
        *ppGlyph = NULL;
        return false;
    }

    RECT rcSlot;
    rcSlot.left = pGlyph->tex.GetSlotX();
    rcSlot.top = pGlyph->tex.GetSlotY();
    rcSlot.right = pGlyph->tex.GetSlotWidth();   // as in the original (a width, not a right)
    rcSlot.bottom = pGlyph->tex.GetSlotY() + pGlyph->tex.GetSlotHeight();
    if ( !pGlyph->tex.GetTexture()
         && !BSAssertDialog(235, kCGFontCharManagerSourceFile, "CGFontCharManager Error - GetTexture() == NULL : %d", wChar) )
        __debugbreak();

    GfxTexture* pTexture = static_cast<GfxTexture*>(pGlyph->tex.GetTexture());
    D3DLOCKED_RECT locked;
    if ( gfx::LockTexture(pTexture, &locked, &rcSlot, 0) )
    {
        if ( !BSAssertDialog(241, kCGFontCharManagerSourceFile, "CGFontCharManager Error - LockRect : %d, (%d,%d)-(%d,%d)", wChar,
                             rcSlot.left, rcSlot.top, rcSlot.right, rcSlot.bottom) )
            __debugbreak();
        ReleaseTexDescRegion(&pGlyph->tex);
        m_poolChar.Delete(*ppGlyph);
        *ppGlyph = NULL;
        return false;
    }
    for ( int nRow = 0; nRow < nRows; ++nRow )
        memcpy(static_cast<BYTE*>(locked.pBits) + nRow * locked.Pitch, &awScratch[nRow * kScratchPitch], 2 * nWidth);
    gfx::UnlockTexture(static_cast<GfxTexture*>(pGlyph->tex.GetTexture()));

    pGlyph->uMin = (float)((double)rcSlot.left / (double)pGlyph->tex.GetTexWidth());
    pGlyph->vMin = (float)((double)rcSlot.top / (double)pGlyph->tex.GetTexHeight());
    pGlyph->uMax = (float)((double)rcSlot.right / (double)pGlyph->tex.GetTexWidth());
    pGlyph->vMax = (float)((double)rcSlot.bottom / (double)pGlyph->tex.GetTexHeight());
    pGlyph->nWidth = (short)pGlyph->tex.GetSlotWidth();
    pGlyph->nWidth += (short)(gm.gmCellIncX - (WORD)gm.gmBlackBoxX - (WORD)gm.gmptGlyphOrigin.x);
    pGlyph->nOriginX = (short)gm.gmptGlyphOrigin.x;
    pGlyph->dwKey = *pKey;
    return true;
}
