#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LList / LMap
#include "SGFontGlyphCacheEntry.h"

struct SGFontChar;
// CGFontCharManager has a single base-less vtable, so its member-function pointers are 4 bytes; the
// keyword makes the forward declaration use that representation.
class __single_inheritance CGFontCharManager;

// SGFontGlyphCache: the reference-counted, key-indexed glyph cache CGFontCharManager embeds at +0x58.
// No RTTI; name ours. Same scheme as SNGGlyphCache / CTextureCache: every loaded glyph sits in m_map;
// a glyph whose reference count drops to 0 is parked in m_lru, and the oldest parked ones are freed
// while m_dwMaxEntries or more are parked. Glyphs are loaded and freed through the owner's member
// functions (CGFontCharManager::RenderGlyphToTexture / FreeGlyphEntry).
struct SGFontGlyphCache
{
    typedef bool (CGFontCharManager::*PFN_LOAD)(const DWORD* pKey, SGFontChar** ppGlyph);
    typedef void (CGFontCharManager::*PFN_FREE)(SGFontChar* pGlyph);

    // 0x8B2860: empty list and map, no owner or callbacks, 4096 parked glyphs at most.
    SGFontGlyphCache();
    // 0x8B28F0: the member destructors (map, then list); the glyphs are not freed here.
    ~SGFontGlyphCache();

    // 0x8B2620 (index ResourceCacheAcquire): the glyph of *pKey with one more reference. A cached glyph
    // leaves the parked list when it had no reference; an unknown key is loaded through the owner's load
    // callback and cached with one reference. NULL when it cannot be loaded.
    SGFontChar* Acquire(const DWORD* pKey);
    // 0x8B1CC0 (index ResourceCacheRelease): drop one reference of the cached *pKey (the key must be
    // cached). With a parking limit the glyph that loses its last reference is parked (the oldest parked
    // ones are freed while m_dwMaxEntries or more are parked); without one it is freed at once and the
    // entry dropped (0 returned). The remaining reference count.
    int Release(const DWORD* pKey);
    // 0x8B1E30 (index ResourceCacheClearLru): free every parked glyph and drop its entry, oldest first.
    void DrainParked();

    LList<DWORD>::Type                         m_lru;            // +0x00 keys of the parked glyphs, oldest first
    LMap<DWORD, SGFontGlyphCacheEntry>::Type   m_map;            // +0x0C key -> entry
    CGFontCharManager*                         m_pOwner;         // +0x18
    PFN_LOAD                                   m_pfnLoad;        // +0x1C 0x8B0A00
    PFN_FREE                                   m_pfnFree;        // +0x20 0x8B1110
    DWORD                                      m_dwMaxEntries;   // +0x24 4096

private:
    SGFontGlyphCache(const SGFontGlyphCache&);              // not defined
    SGFontGlyphCache& operator=(const SGFontGlyphCache&);   // not defined
};
C_ASSERT(sizeof(SGFontGlyphCache::PFN_LOAD) == (sizeof(void*) == 8 ? 8 : 4));
C_ASSERT(sizeof(SGFontGlyphCache) == (sizeof(void*) == 8 ? 64 : 0x28));
C_ASSERT(offsetof(SGFontGlyphCache, m_map) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(SGFontGlyphCache, m_pOwner) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(offsetof(SGFontGlyphCache, m_pfnLoad) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(offsetof(SGFontGlyphCache, m_pfnFree) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(offsetof(SGFontGlyphCache, m_dwMaxEntries) == (sizeof(void*) == 8 ? 56 : 0x24));
