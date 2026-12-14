#pragma once

#include <windows.h>
#include <stddef.h>                  // offsetof
#include "EngineCommon/MemPool.h"    // CMemPool<tag,T,count,flag>
#include "SGFontChar.h"
#include "SGFontGlyphCache.h"
#include "CNGFontCharManager.h"      // SNGFont (the font face), SNGFontVertex

// CGFontCharManager (GFontChar.cpp, RTTI "CGFontCharManager", vftable 0x00DDF15C; slot 0 = the scalar
// deleting destructor 0x8B2AE0): the glyph manager of the older font path (CGFontTexture). It rasterises
// characters through GDI (or, for '0' / 'I' / 'Y' of the plain default font, from fonts\*.dat bitmaps of
// the media pack) into the shared font atlas and hands the glyphs out reference counted through its
// glyph cache. The one instance is the static g_GFontCharManager (0x00EEDD28, built by a static
// initialiser (call at 0xD75BA5), destroyed at exit (0xD7CB60)). Distinct from the newer CNGFontCharManager, whose
// scheme it shares.
class CGFontCharManager
{
public:
    // 0x8B2980: the pool, the cache with this manager's callbacks, and the constant parts of the shared
    // glyph quad g_aGFontQuad_EEDDA8 (z 1, rhw 0.1, corner texture coordinates).
    CGFontCharManager();
    // 0x8B2A80 (scalar deleting destructor 0x8B2AE0): the cache, then the pool (the cached glyphs are not
    // freed one by one: the pool's FreeAll takes their memory, their atlas slots stay taken).
    virtual ~CGFontCharManager();

    // 0x8B2750: the glyph of wChar in the current face of pFont with one more reference; NULL when it
    // cannot be made. The key is the character, the face style (byte 2) and the font index (byte 3).
    SGFontChar* AcquireGlyph(SNGFont* pFont, DWORD dwChar);
    // 0x8B1F60: give back a glyph of AcquireGlyph.
    int ReleaseGlyph(SGFontChar* pGlyph);
    // 0x8B1F50: free every parked glyph (CGame's shut-down).
    void ClearGlyphCache();

    // 0x8B0A00 (the cache's load callback): rasterise the glyph of *pKey into the font atlas and make
    // *ppGlyph of it. false (and *ppGlyph NULL) when it cannot be made.
    bool RenderGlyphToTexture(const DWORD* pKey, SGFontChar** ppGlyph);
    // 0x8B1110 (the cache's free callback): the glyph's atlas slot, then the glyph back to the pool.
    void FreeGlyphEntry(SGFontChar* pGlyph);

public:
    CMemPool<0x47464F4E54310000ui64, SGFontChar, 100, 1> m_poolChar;   // +0x04 tag "GFONT1\0\0"
    SGFontGlyphCache                                     m_cache;      // +0x58

private:
    CGFontCharManager(const CGFontCharManager&);              // not defined
    CGFontCharManager& operator=(const CGFontCharManager&);   // not defined
};
C_ASSERT(sizeof(CGFontCharManager) == (sizeof(void*) == 8 ? 192 : 0x80));
C_ASSERT(offsetof(CGFontCharManager, m_poolChar) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CGFontCharManager, m_cache) == (sizeof(void*) == 8 ? 128 : 0x58));

extern CGFontCharManager g_GFontCharManager;   // 0x00EEDD28

// 0x00EEDDA8 (right after g_GFontCharManager): the screen quad of the older font draws. The manager's
// constructor sets its depth / rhw / default texture coordinates; SGFontChar's draws write the texture
// coordinates and positions, CGFontTexture's background box the positions and the depth.
extern SNGFontVertex g_aGFontQuad_EEDDA8[4];
