#pragma once

#include <windows.h>
#include <stddef.h>                  // offsetof
#include <d3d9.h>                    // IDirect3DDevice9
#include "BSLib/PoolStl.h"           // LMultiMap
#include "EngineCommon/MemPool.h"    // CMemPool
#include "STexData.h"
#include "STexDescEG.h"

// CTextureMgr (objengine\TextureMgr.cpp; no RTTI, the name follows the source file and its asserts
// "m_pD3DDevice" / "pTexData"): the texture page manager. It hands out horizontal strips (STexDescEG) of
// 512-row A1R5G5B5 page textures (STexData), one page list per power-of-two width; the font glyph
// atlases of CNGFontCharManager / CGFontCharManager live in it. The one instance is the static
// g_TextureMgr (0x011131F4, built by a static initialiser (call at 0xD79165), destroyed at exit
// 0xD7E610 -> 0xBC47B0).
class CTextureMgr
{
public:
    // 0xBC4910: no device, no page.
    CTextureMgr();
    // 0xBC47B0: the page map by its destructor (the pages themselves are not released here).
    ~CTextureMgr();

    // 0xBC2280: the device the page textures are made on (CGlobalObj::InitDeviceCaps).
    void SetDevice(IDirect3DDevice9* pDevice) { m_pD3DDevice = pDevice; }

    // 0xBC4890: (re)size the strip of pDesc to nWidth x nHeight: a released descriptor gets a new strip;
    // the same height within the page width only changes the width; otherwise the strip is given back
    // and a new one taken (none when nWidth or nHeight is 0). 0.
    int ResizeRegion(int nWidth, int nHeight, STexDescEG* pDesc);
    // 0xBC47F0 (index AllocRegion_TexDesc): take a strip nWidth x nHeight (nHeight <= 512) for the
    // released pDesc from a page of the power-of-two width with room for it. 0, or -1 without a page
    // or a free run (pDesc stays released).
    int AllocRegion(int nWidth, int nHeight, STexDescEG* pDesc);
    // 0xBC4400: give back the strip of pDesc; a page with no strip left is dropped and freed.
    void ReleaseRegion(STexDescEG* pDesc);
    // 0xBC4580: the first page of width dwWidth with a free run of nHeight rows, or a new page.
    STexData* FindOrCreatePage(DWORD dwWidth, int nHeight);
    // 0xBC3580: free every page (texture and all) and empty the map (CGame's shut-down).
    void DestroyAllPages();

    IDirect3DDevice9*                      m_pD3DDevice;   // +0x00
    LMultiMap<DWORD, STexData*>::Type      m_pages;        // +0x04 page width -> page

private:
    CTextureMgr(const CTextureMgr&);              // not defined
    CTextureMgr& operator=(const CTextureMgr&);   // not defined
};
C_ASSERT(sizeof(CTextureMgr) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CTextureMgr, m_pages) == (sizeof(void*) == 8 ? 8 : 0x04));

// 0x011131A0 ("S00077"): the pool of the texture pages.
extern CMemPool<0x5330303037370000ui64, STexData, 1000, 1> g_texDataPool;
// 0x011131F4
extern CTextureMgr g_TextureMgr;

// The texture entry points of the object engine (objengine\ObjEngine.cpp). In the original they are
// thiscall members of a stateless engine object at 0x011123CD that forward to g_TextureMgr (their own
// `this` is not used); the rewrite makes them free functions.
// 0xBBDCE0: g_TextureMgr.ResizeRegion.
int AllocTexDescRegion(int nWidth, int nHeight, STexDescEG* pDesc);
// 0xBBDCF0: g_TextureMgr.ReleaseRegion.
void ReleaseTexDescRegion(STexDescEG* pDesc);
// 0xBBDD00: g_TextureMgr.DestroyAllPages.
void DestroyAllTexturePages();
