#include "client/renderer/GfxTypes.h"
#include "CNGFontCharManager.h"
#include "client/renderer/GfxBuffer.h"
#include "client/renderer/GfxTexture.h"
#include "CRStateMgr.h"   // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include <d3d9.h>           // IDirect3DDevice9/Texture9/VertexBuffer9, D3DRS_*/D3DTSS_*/D3DFVF_*
#include "ISNGDynVB.h"      // the dynamic vertex-buffer ring g_pFontDynVB_EECD74
#include <string.h>         // memset, memcpy
#include <stdlib.h>         // free (::operator new maps to malloc)
#include <math.h>           // fabs
#include "CD3DApplication.h" // g_fBackBufferWidth / g_fBackBufferHeight (the screen clip)
#include "CTextureMgr.h"     // AllocTexDescRegion / ReleaseTexDescRegion (the glyph atlas strips)

// ===========================================================================
// Foreign sub-objects and shared render externs (typed, driven at their binary
// addresses; owners not yet ported -> NOT reinvented, per the porting rules).
// ===========================================================================


// ---- device DCs ------------------------------------------------------------
HDC g_hFontDC_1119FFC = NULL;           // 0x1119FFC  CreateCompatibleDC(engine DC); font rasterisation
HDC g_hEngineDC_110FAB0 = NULL;         // 0x110FAB0  engine memory DC (CreateEngineDC / ReleaseEngineDC)


// ---- dynamic vertex-buffer wrapper used by the font draws (@0xEECD74): ISNGDynVB.h ----

namespace
{
    const DWORD FONT_FVF = D3DFVF_XYZRHW | D3DFVF_TEX1;   // 0x104 (260) used by SetFVF/SetFVF-cache

    // Cache callbacks route to the owning manager (binary: raw thiscall to 0x492BC0/0x4930D0).
    int NGCacheLoadThunk(CNGFontCharManager* owner, const DWORD* key, SNGFontChar** out)
    {
        return owner->LoadGlyph(key, out);
    }
    void NGCacheFreeThunk(CNGFontCharManager* owner, SNGFontChar* glyph)
    {
        owner->FreeGlyph(glyph);
    }
}

// ===========================================================================
// SNGFontChar  (pool New()/Delete() drive the atlas-slot sub-object)
// ===========================================================================

// 0x493A30 (pool New() inlined): CAllocPool::Alloc then the STexDescEG constructor (0xBBDC20, by the
// member's own constructor).
SNGFontChar::SNGFontChar()
{
}

// 0x493AA0 (pool Delete() inlined): the STexDescEG destructor (0xBBDC30, by the member's own
// destructor) before the free-list push.
SNGFontChar::~SNGFontChar()
{
}

// ===========================================================================
// SNGGlyphCache  (0x493B30 / 0x493BB0 / 0x493C20 / 0x493C30 / 0x493D20 / 0x493E90)
// ===========================================================================

// 0x493B30: list + map default-construct (sentinel / head node); callbacks null; cap 4096.
SNGGlyphCache::SNGGlyphCache()
{
    pOwner = NULL;
    pfnLoad = NULL;
    pfnFree = NULL;
    maxEntries = 4096;
}

// 0x493C20
void SNGGlyphCache::SetCallbacks(CNGFontCharManager* owner, NGCacheLoadFn load, NGCacheFreeFn free)
{
    pOwner = owner;
    pfnLoad = load;
    pfnFree = free;
}

// 0x493C30: find-or-load; on hit of a parked glyph, take it back out of the LRU.
SNGFontChar* SNGGlyphCache::Acquire(const DWORD* key)
{
    LMap<DWORD, SNGGlyphCacheValue>::Type::iterator it = map.find(*key);
    if (it == map.end())
    {
        SNGFontChar* pChar = NULL;
        if (pfnLoad(pOwner, key, &pChar))
        {
            SNGGlyphCacheValue nv;
            nv.refCount = 1;
            nv.pChar = pChar;
            nv.lruPos = LList<DWORD>::Type::iterator();   // null; set only when parked
            map[*key] = nv;
            return pChar;
        }
        return NULL;   // load failed: nothing inserted (callers null-check)
    }

    SNGGlyphCacheValue& v = it->second;
    if (v.refCount == 0)
        lru.erase(v.lruPos);   // reacquiring a parked glyph: unlink it from the LRU
    ++v.refCount;
    return v.pChar;
}

// 0x493D20: drop one reference; when it reaches zero park in the LRU and evict the
// oldest while at/over capacity.
int SNGGlyphCache::Release(const DWORD* key)
{
    LMap<DWORD, SNGGlyphCacheValue>::Type::iterator it = map.find(*key);
    SNGGlyphCacheValue& v = it->second;

    if (maxEntries != 0)
    {
        if (v.refCount == 1)
        {
            // park at the back of the LRU, remember the position in the entry
            v.lruPos = lru.insert(lru.end(), *key);
            while (lru.size() >= maxEntries)
            {
                DWORD oldestKey = lru.front();
                LMap<DWORD, SNGGlyphCacheValue>::Type::iterator oit = map.find(oldestKey);
                pfnFree(pOwner, oit->second.pChar);
                map.erase(oit);
                lru.pop_front();
            }
        }
        // quirk: refcount is dropped on the original entry after the evict loop; that
        // entry sits at the back of the LRU so it is not the one evicted here.
        return --v.refCount;
    }

    if (v.refCount == 1)
    {
        pfnFree(pOwner, v.pChar);
        map.erase(it);
        return 0;
    }
    return --v.refCount;
}

// 0x493E90: free every parked glyph (refcount 0) and clear the LRU + its map entries.
void SNGGlyphCache::DrainAll()
{
    while (!lru.empty())
    {
        DWORD oldestKey = lru.front();
        LMap<DWORD, SNGGlyphCacheValue>::Type::iterator it = map.find(oldestKey);
        pfnFree(pOwner, it->second.pChar);
        map.erase(it);
        lru.pop_front();
    }
}

// ===========================================================================
// CNGFontCharManager
// ===========================================================================

CNGFontCharManager g_NGFontCharManager;   // 0x115E170 (static-init ctor 0x492980, atexit dtor 0x492B00)

// 0x492980
CNGFontCharManager::CNGFontCharManager()
{
    // m_poolChar / m_cache / m_fonts default-construct (pool ctor, cache ctor, vector ctor).
    g_hFontDC_1119FFC = CreateCompatibleDC(g_hEngineDC_110FAB0);

    m_cache.pOwner = this;                 // 0x115E1E0
    m_cache.pfnLoad = &NGCacheLoadThunk;   // 0x115E1E4 -> 0x492BC0
    m_cache.pfnFree = &NGCacheFreeThunk;   // 0x115E1E8 -> 0x4930D0

    // glyph quad constants: z = 1, rhw = 0.1, initial corner UVs (overwritten per draw).
    for (int i = 0; i < 4; ++i)
    {
        m_quad[i].z = 1.0f;
        m_quad[i].rhw = 0.1f;
    }
    m_quad[0].u = 0.0f; m_quad[0].v = 0.0f;
    m_quad[1].u = 1.0f; m_quad[1].v = 0.0f;
    m_quad[2].u = 1.0f; m_quad[2].v = 1.0f;
    m_quad[3].u = 0.0f; m_quad[3].v = 1.0f;
}

// 0x492B00
CNGFontCharManager::~CNGFontCharManager()
{
    DestroyFonts();
    // m_fonts, m_cache, m_poolChar destruct in reverse order (vector storage freed,
    // cache map/list nodes freed, pool FreeAll). The cache is NOT drained here, so live
    // glyphs' atlas slots are reclaimed only by the pool's FreeAll (see BUG note).
}

// 0x4927B0
int CNGFontCharManager::CreateAndRegisterFont(const char* name, int height, short pointSize)
{
    // operator new(0x118) + the implicit constructor 0x468A50 (only the name string is constructed);
    // NULL when the allocation fails.
    SNGFont* font = new SNGFont;

    // quirk: CreateFaces runs even when allocation failed (font == NULL).
    if (font->CreateFaces(height, pointSize, name, 0, 1, 0))
    {
        m_fonts.push_back(font);
        return 1;
    }

    // original: BSAssertDialog(GNFontChar.cpp:40, "CreateFont(%s)", name).
    // quirk: on failure `font` is not freed (leaked) by the original.
    return 0;
}

// 0xBA9F40 (called by CGame's start-up)
bool CreateEngineDC()
{
    g_hEngineDC_110FAB0 = CreateCompatibleDC(NULL);
    return g_hEngineDC_110FAB0 != NULL;
}

// 0xBA9F60 (called by CGame::Shutdown). TRUE.
BOOL ReleaseEngineDC()
{
    if (g_hEngineDC_110FAB0)
        DeleteDC(g_hEngineDC_110FAB0);
    g_hEngineDC_110FAB0 = NULL;
    return TRUE;
}

// 0xBAA110
BOOL SNGFont::CreateFaces(int nHeight, int nPointSize, const char* pszName, BYTE bItalic, BYTE bBold,
                          BYTE bUnderline)
{
    height = nHeight;
    pointSize = nPointSize;
    curStyle = 0;
    name.assign(pszName, strlen(pszName));
    const BYTE abWanted[STYLE_COUNT] = { 1, bItalic, bBold, bUnderline };
    for (int i = 0; i < STYLE_COUNT; ++i)
    {
        if (!abWanted[i])
        {
            hFont[i] = NULL;
            continue;
        }
        LOGFONTA lf;
        lf.lfHeight = -MulDiv(pointSize, 96, 72);    // points at 96 dpi
        lf.lfWidth = 0;
        lf.lfEscapement = 0;
        lf.lfOrientation = 0;
        lf.lfWeight = (i == STYLE_BOLD) ? 600 : 0;
        lf.lfItalic = (i == STYLE_ITALIC) ? 1 : 0;
        lf.lfUnderline = (i == STYLE_UNDERLINE) ? 1 : 0;
        lf.lfStrikeOut = 0;
        lf.lfCharSet = DEFAULT_CHARSET;
        lf.lfOutPrecision = 0;
        lf.lfClipPrecision = 0;
        lf.lfQuality = 0;
        lf.lfPitchAndFamily = 0;
        strncpy_s(lf.lfFaceName, LF_FACESIZE, name.c_str(), _TRUNCATE);   // at most 31 characters
        hFont[i] = CreateFontIndirectA(&lf);
        if (hFont[i])
        {
            SelectObject(g_hEngineDC_110FAB0, hFont[i]);
            GetTextMetricsA(g_hEngineDC_110FAB0, &tm[i]);
        }
    }
    return TRUE;
}

// 0xBAA0C0
SIZE* SNGFont::MeasureWideString(SIZE* pOut, const LWString* pText, int nStyle)
{
    SelectObject(g_hEngineDC_110FAB0, hFont[nStyle]);
    GetTextExtentPoint32W(g_hEngineDC_110FAB0, pText->c_str(), (int)pText->size(), pOut);
    return pOut;
}

// 0xBA9F80
BOOL SNGFont::ReleaseFonts()

{
    for (int i = 0; i < 4; ++i)
    {
        if (hFont[i])
        {
            DeleteObject(hFont[i]);
            hFont[i] = NULL;
        }
    }
    return TRUE;
}

// 0x4928B0 (index name "ClearGlyphResources" is misleading: it destroys fonts, not glyphs)
void CNGFontCharManager::DestroyFonts()
{
    for (LVector<SNGFont*>::Type::iterator it = m_fonts.begin(); it != m_fonts.end(); ++it)
    {
        SNGFont* p = *it;
        if (p)
        {
            p->ReleaseFonts();         // DeleteObject of the 4 HFONTs
            p->name.~LString();        // 0x468AA0 (the name string, then raw free below)
            free(p);                   // ::operator new maps to malloc; paired with free
        }
    }
    m_fonts.clear();
}

// 0x492BC0: rasterise the glyph for `key` (wide char in the low word, font index in byte 3)
// into the atlas and fill *out. Returns 1 on success, 0 on failure (and frees *out).
int CNGFontCharManager::LoadGlyph(const DWORD* key, SNGFontChar** out)
{
    SNGFontChar* glyph = m_poolChar.New();
    *out = glyph;
    glyph->dwState = 1;

    MAT2 mat2;
    memset(&mat2, 0, sizeof(mat2));
    mat2.eM11.value = 1;
    mat2.eM22.value = 1;

    WORD uChar = static_cast<WORD>(*key);
    BYTE fontIdx = reinterpret_cast<const BYTE*>(key)[3];
    SNGFont* font = m_fonts.at(fontIdx);   // checked subscript (original throws on OOB)

    SelectObject(g_hFontDC_1119FFC, font->hFont[font->curStyle]);

    GLYPHMETRICS gm;
    DWORD size = GetGlyphOutlineW(g_hFontDC_1119FFC, uChar, GGO_BITMAP, &gm, 0, NULL, &mat2);
    if (size == static_cast<DWORD>(-1))
    {
        // GNFontChar.cpp:111 "CNGFontCharManager Error - GetGlyphOutlineW"
        m_poolChar.Delete(*out);
        *out = NULL;
        return 0;
    }

    BYTE pvBuffer[5000];
    if (GetGlyphOutlineW(g_hFontDC_1119FFC, uChar, GGO_BITMAP, &gm, size, pvBuffer, &mat2)
        == static_cast<DWORD>(-1))
    {
        // GNFontChar.cpp:122
        m_poolChar.Delete(*out);
        *out = NULL;
        return 0;
    }

    int blackBoxX = static_cast<int>(gm.gmBlackBoxX);
    int blackBoxY = static_cast<int>(gm.gmBlackBoxY);
    UINT srcRowBytes = (gm.gmBlackBoxX + 7) >> 3;
    if (srcRowBytes <= 1)
        srcRowBytes = 1;
    UINT srcPitch = (srcRowBytes + 3) & ~3u;   // GGO_BITMAP rows are DWORD-aligned
    int destRows = blackBoxY + font->tm[font->curStyle].tmAscent - gm.gmptGlyphOrigin.y;

    // 16-bit alpha scratch, fixed pitch of 128 WORDs per row. A glyph wider than 128 pixels or
    // taller than 128 rows fails like an oversized one below (the original writes past the
    // scratch).
    if (blackBoxX > 128 || destRows > 128)
    {
        m_poolChar.Delete(*out);
        *out = NULL;
        return 0;
    }
    WORD scratch[16386];

    if (destRows > 0)
    {
        WORD* row = scratch;
        for (int r = destRows; r; --r)
        {
            memset(row, 0, 2 * blackBoxX);
            row += 128;
        }
    }

    if (uChar != 32 && blackBoxY > 0)
    {
        int destRow = destRows - 1;
        const BYTE* src = &pvBuffer[srcPitch * (blackBoxY - 1)];   // GGO_BITMAP is bottom-up
        for (int y = blackBoxY; y; --y)
        {
            for (int x = 0; x < static_cast<int>(gm.gmBlackBoxX); ++x)
            {
                if (((src[x / 8] >> (7 - x % 8)) & 1) != 0 && x >= 0 && destRow >= 0)
                    scratch[x + destRow * 128] = 0xFFFF;
            }
            src -= srcPitch;
            --destRow;
        }
    }

    if (blackBoxX < 0 || destRows < 0 || blackBoxX > 2048 || destRows > 2048)
    {
        m_poolChar.Delete(*out);
        *out = NULL;
        return 0;
    }

    if (AllocTexDescRegion(blackBoxX, destRows, &glyph->tex) < 0)
    {
        ReleaseTexDescRegion(&glyph->tex);   // quirk: releases an unallocated slot
        m_poolChar.Delete(*out);
        *out = NULL;
        return 0;
    }

    int slotX = glyph->tex.GetSlotX();
    int slotY = glyph->tex.GetSlotY();
    int slotW = glyph->tex.GetSlotWidth();
    int slotBottom = glyph->tex.GetSlotY() + glyph->tex.GetSlotHeight();

    if (!glyph->tex.GetTexture())
    {
        // GNFontChar.cpp:252 "GetTexture() == NULL" (non-fatal assert in release)
    }

    GfxTexture* pTex = static_cast<GfxTexture*>(glyph->tex.GetTexture());
    D3DLOCKED_RECT lr;
    RECT rect;
    rect.left = slotX;
    rect.top = slotY;
    rect.right = slotW;          // reproduced literally (slot origin is 0 for this allocator)
    rect.bottom = slotBottom;
    if (gfx::LockTexture(pTex, &lr, &rect, 0))   // nonzero HRESULT = failure
    {
        // GNFontChar.cpp:257 "LockRect"
        ReleaseTexDescRegion(&glyph->tex);
        m_poolChar.Delete(*out);
        *out = NULL;
        return 0;
    }

    for (int i = 0; i < destRows; ++i)
        memcpy(static_cast<BYTE*>(lr.pBits) + i * lr.Pitch, &scratch[i * 128], 2 * blackBoxX);

    gfx::UnlockTexture(pTex);

    glyph->uMin = static_cast<float>(static_cast<double>(slotX)
                 / static_cast<double>(glyph->tex.GetTexWidth()));
    glyph->vMin = static_cast<float>(static_cast<double>(slotY)
                 / static_cast<double>(glyph->tex.GetTexHeight()));
    glyph->uMax = static_cast<float>(static_cast<double>(slotW)
                 / static_cast<double>(glyph->tex.GetTexWidth()));
    glyph->vMax = static_cast<float>(static_cast<double>(slotBottom)
                 / static_cast<double>(glyph->tex.GetTexHeight()));

    glyph->wAdvance = static_cast<WORD>(glyph->tex.GetSlotWidth());
    glyph->wAdvance += static_cast<WORD>(gm.gmCellIncX
                       - static_cast<WORD>(gm.gmBlackBoxX)
                       - static_cast<WORD>(gm.gmptGlyphOrigin.x));
    glyph->wOriginX = static_cast<WORD>(gm.gmptGlyphOrigin.x);
    glyph->dwChar = *key;   // quirk: whole key dword stored (high word carries flags)
    return 1;
}

// 0x4930D0
void CNGFontCharManager::FreeGlyph(SNGFontChar* glyph)
{
    ReleaseTexDescRegion(&glyph->tex);
    m_poolChar.Delete(glyph);
}

// 0x493150: draw the glyph quad [x .. x+width] x [y .. y+slotHeight] through the device.
void CNGFontCharManager::DrawGlyphQuad(SNGFontChar* glyph, float x, float y, float width)
{
    float right = width + x;
    float bottom = static_cast<float>(glyph->tex.GetSlotHeight()) + y;

    // quad UVs (TL, TR, BR, BL)
    m_quad[0].u = glyph->uMin; m_quad[0].v = glyph->vMin;
    m_quad[1].u = glyph->uMax; m_quad[1].v = glyph->vMin;
    m_quad[2].u = glyph->uMax; m_quad[2].v = glyph->vMax;
    m_quad[3].u = glyph->uMin; m_quad[3].v = glyph->vMax;

    GfxDevice* dev = g_RStateMgr.m_pDevice;

    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetFVF(FONT_FVF);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, 3);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, 2);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, 3);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, 2);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, 2);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, 1);   // disable stage 1
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, 1);

    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, 10);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, 1);
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, -1);

    // quad positions
    m_quad[0].x = x;     m_quad[0].y = y;
    m_quad[1].x = right; m_quad[1].y = y;
    m_quad[2].x = right; m_quad[2].y = bottom;
    m_quad[3].x = x;     m_quad[3].y = bottom;

    int baseVertex;
    if (g_pFontDynVB_EECD74->vtbl->AppendVertices(g_pFontDynVB_EECD74, &m_quad[0].x, 96, &baseVertex))
    {
        GfxVertexBuffer* vb = g_pFontDynVB_EECD74->vtbl->GetVertexBuffer(g_pFontDynVB_EECD74);
        g_RStateMgr.SetStreamSource(0, vb, 0, sizeof(SNGFontVertex));
        g_RStateMgr.DrawPrimitive(D3DPT_TRIANGLEFAN, baseVertex, 2);
    }

    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, 2);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, 5);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, 6);
}

// 0x493460: draw a scaled (and optionally shadowed) glyph, clipped to the screen.
void CNGFontCharManager::DrawScaledGlyph(DWORD color, SNGFontChar* glyph, float x, float y,
                                         int shadow, float scale)
{
    float right = static_cast<float>(glyph->tex.GetSlotWidth()) * scale + x;
    float bottom = static_cast<float>(glyph->tex.GetSlotHeight()) * scale + y;

    if (!(right >= 0.0f && g_fBackBufferWidth >= x && bottom >= 0.0f && g_fBackBufferHeight >= y))
        return;

    // quad UVs (TL, TR, BR, BL) — shared by both passes
    m_quad[0].u = glyph->uMin; m_quad[0].v = glyph->vMin;
    m_quad[1].u = glyph->uMax; m_quad[1].v = glyph->vMin;
    m_quad[2].u = glyph->uMax; m_quad[2].v = glyph->vMax;
    m_quad[3].u = glyph->uMin; m_quad[3].v = glyph->vMax;

    GfxDevice* dev = g_RStateMgr.m_pDevice;
    void* pTex = glyph->tex.GetTexture();

    g_RStateMgr.SetTexture(0, static_cast<GfxBaseTexture*>(pTex));
    g_RStateMgr.SetFVF(FONT_FVF);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, 4);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, 2);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, 3);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, 4);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, 2);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, 3);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, 1);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, 1);

    // near unit scale -> point sampling, otherwise linear (min/mag filter)
    if (fabs(scale - 1.0f) <= 0.10000000149011612)
    {
        g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, 1);
        g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, 1);
    }
    else
    {
        g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, 2);
        g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, 2);
    }

    if (shadow)
    {
        // shadow pass: black (alpha-only) factor, quad offset by (+1, +1)
        g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR,
                             static_cast<int>(color & 0xFF000000));
        m_quad[0].x = x + 1.0f;     m_quad[0].y = y + 1.0f;
        m_quad[1].x = right + 1.0f; m_quad[1].y = y + 1.0f;
        m_quad[2].x = right + 1.0f; m_quad[2].y = bottom + 1.0f;
        m_quad[3].x = x + 1.0f;     m_quad[3].y = bottom + 1.0f;

        int baseVertex;
        if (g_pFontDynVB_EECD74->vtbl->AppendVertices(g_pFontDynVB_EECD74, &m_quad[0].x, 96, &baseVertex))
        {
            GfxVertexBuffer* vb = g_pFontDynVB_EECD74->vtbl->GetVertexBuffer(g_pFontDynVB_EECD74);
            g_RStateMgr.SetStreamSource(0, vb, 0, sizeof(SNGFontVertex));
            g_RStateMgr.DrawPrimitive(D3DPT_TRIANGLEFAN, baseVertex, 2);
        }
    }

    // main pass: full colour factor
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, static_cast<int>(color));
    m_quad[0].x = x;     m_quad[0].y = y;
    m_quad[1].x = right; m_quad[1].y = y;
    m_quad[2].x = right; m_quad[2].y = bottom;
    m_quad[3].x = x;     m_quad[3].y = bottom;

    int baseVertex2;
    if (g_pFontDynVB_EECD74->vtbl->AppendVertices(g_pFontDynVB_EECD74, &m_quad[0].x, 96, &baseVertex2))
    {
        GfxVertexBuffer* vb = g_pFontDynVB_EECD74->vtbl->GetVertexBuffer(g_pFontDynVB_EECD74);
        g_RStateMgr.SetStreamSource(0, vb, 0, sizeof(SNGFontVertex));
        g_RStateMgr.DrawPrimitive(D3DPT_TRIANGLEFAN, baseVertex2, 2);
    }
}
