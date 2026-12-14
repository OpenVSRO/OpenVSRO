#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LList

struct SGFontChar;

// SGFontGlyphCacheEntry: the mapped value of SGFontGlyphCache's key map (map node 0x24 = 0x0C links +
// the DWORD key + this 0x10 value + colour/nil bytes). No RTTI; name ours (same scheme as
// SNGGlyphCacheValue of the newer font path).
struct SGFontGlyphCacheEntry
{
    DWORD                         dwRefCount;   // +0x00 0: parked in the LRU list
    SGFontChar*                   pGlyph;       // +0x04 the rasterised glyph
    LList<DWORD>::Type::iterator  itLru;        // +0x08 position in the LRU list (8 B, checked iterator)
};
C_ASSERT(sizeof(SGFontGlyphCacheEntry) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(SGFontGlyphCacheEntry, pGlyph) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SGFontGlyphCacheEntry, itLru) == (sizeof(void*) == 8 ? 16 : 0x08));
