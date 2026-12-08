#include "CPFileManager.h"
#include "CPageCache.h"

// CPageCache.cpp: the 4 KB page cache of a pack container. m_lru keeps the page numbers in load
// order (a hit does not move a page), the oldest page is the one recycled; dirty pages are written
// back through the owner (CPFileManager::WriteCachePage) when recycled, flushed or cleared.

// 0x1000ACFD
CPageCache::CPageCache()
{
    // m_nLimit and m_pOwner are set by the owner (CPFileManager ctor 0x1000BAF0).
}

// 0x10002E82
void CPageCache::Clear()
{
    while (!m_lru.empty())
    {
        const int nIndex = m_lru.front();
        m_lru.pop_front();
        stdext::hash_map<int, SCachePage*>::iterator it = m_pages.find(nIndex);
        SCachePage* pPage = it->second;
        if (pPage->bDirty)
            m_pOwner->WriteCachePage(pPage);
        delete pPage;
        m_pages.erase(it);
    }
}

// 0x10002F10
void CPageCache::SetLimit(int nPages)
{
    m_nLimit = nPages;
    if (nPages < 1)
        m_nLimit = 1;
    while (m_lru.size() > (size_t)m_nLimit)
    {
        const int nIndex = m_lru.front();
        m_lru.pop_front();
        stdext::hash_map<int, SCachePage*>::iterator it = m_pages.find(nIndex);
        SCachePage* pPage = it->second;
        if (pPage->bDirty)
            m_pOwner->WriteCachePage(pPage);
        delete pPage;
        m_pages.erase(it);
    }
}

// 0x10002FB0
SCachePage* CPageCache::FindPage(int nIndex)
{
    stdext::hash_map<int, SCachePage*>::iterator it = m_pages.find(nIndex);
    if (it == m_pages.end())
        return NULL;
    return it->second;
}

// 0x10002FFC
BOOL CPageCache::FlushDirty()
{
    for (std::list<int>::iterator it = m_lru.begin(); it != m_lru.end(); ++it)
    {
        SCachePage* pPage = m_pages.find(*it)->second;
        if (pPage->bDirty)
        {
            m_pOwner->WriteCachePage(pPage);
            pPage->bDirty = 0;
        }
    }
    return TRUE;
}

// 0x100039E2
SCachePage* CPageCache::AcquirePage(int nIndex)
{
    SCachePage* pPage;
    // BUG(GFX-007): "<=" as the original: the cache holds up to m_nLimit + 1 pages.
    if (m_lru.size() <= (size_t)m_nLimit)
    {
        pPage = new SCachePage;
        pPage->nIndex = -1;
        pPage->bDirty = 0;
    }
    else
    {
        // The oldest page is recycled.
        const int nOldest = m_lru.front();
        m_lru.pop_front();
        stdext::hash_map<int, SCachePage*>::iterator it = m_pages.find(nOldest);
        pPage = it->second;
        if (pPage->bDirty)
            m_pOwner->WriteCachePage(pPage);
        m_pages.erase(it);
    }
    pPage->nIndex = nIndex;
    pPage->bDirty = 0;
    m_pages[nIndex] = pPage;
    m_lru.push_back(nIndex);
    return pPage;
}
