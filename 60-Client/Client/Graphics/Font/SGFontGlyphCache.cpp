#include "SGFontGlyphCache.h"
#include "CGFontCharManager.h"   // the owner's load / free callbacks

// 0x8B2860
SGFontGlyphCache::SGFontGlyphCache()
    : m_pOwner(NULL), m_pfnLoad(NULL), m_pfnFree(NULL), m_dwMaxEntries(4096)
{
}

// 0x8B28F0
SGFontGlyphCache::~SGFontGlyphCache()
{
    // m_map, then m_lru, by their own destructors.
}

// 0x8B2620
SGFontChar* SGFontGlyphCache::Acquire(const DWORD* pKey)
{
    LMap<DWORD, SGFontGlyphCacheEntry>::Type::iterator it = m_map.find(*pKey);
    if ( it == m_map.end() )
    {
        SGFontChar* pGlyph = NULL;
        if ( !(m_pOwner->*m_pfnLoad)(pKey, &pGlyph) )
            return NULL;
        SGFontGlyphCacheEntry entry;
        entry.dwRefCount = 1;
        entry.pGlyph = pGlyph;
        entry.itLru = LList<DWORD>::Type::iterator();   // set only while parked
        m_map.insert(LMap<DWORD, SGFontGlyphCacheEntry>::Type::value_type(*pKey, entry));
        return pGlyph;
    }

    SGFontGlyphCacheEntry& entry = it->second;
    if ( entry.dwRefCount == 0 )
        m_lru.erase(entry.itLru);   // a parked glyph taken back
    ++entry.dwRefCount;
    return entry.pGlyph;
}

// 0x8B1CC0
int SGFontGlyphCache::Release(const DWORD* pKey)
{
    LMap<DWORD, SGFontGlyphCacheEntry>::Type::iterator it = m_map.find(*pKey);
    SGFontGlyphCacheEntry& entry = it->second;

    if ( m_dwMaxEntries )
    {
        if ( entry.dwRefCount == 1 )
        {
            entry.itLru = m_lru.insert(m_lru.end(), *pKey);
            while ( m_lru.size() >= m_dwMaxEntries )
            {
                LMap<DWORD, SGFontGlyphCacheEntry>::Type::iterator itOldest = m_map.find(m_lru.front());
                (m_pOwner->*m_pfnFree)(itOldest->second.pGlyph);
                m_map.erase(itOldest);
                m_lru.pop_front();
            }
        }
        // The entry just parked sits at the back of the list, so the loop above does not free it.
        return --entry.dwRefCount;
    }

    if ( entry.dwRefCount == 1 )
    {
        (m_pOwner->*m_pfnFree)(entry.pGlyph);
        m_map.erase(it);
        return 0;
    }
    return --entry.dwRefCount;
}

// 0x8B1E30
void SGFontGlyphCache::DrainParked()
{
    while ( !m_lru.empty() )
    {
        LMap<DWORD, SGFontGlyphCacheEntry>::Type::iterator it = m_map.find(m_lru.front());
        (m_pOwner->*m_pfnFree)(it->second.pGlyph);
        m_map.erase(it);
        m_lru.pop_front();
    }
}
