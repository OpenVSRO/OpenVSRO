#include "CPartyRegData.h"

// 0x97E350
CPartyRegData::CPartyRegData()
    : m_dwReserved04(0)
    , m_mapEntries()
{
    // m_mapEntries is built by its implicit member initializer (allocates the tree head node,
    // _Isnil = 1, head->Left/Parent/Right = head, size 0) -- the inlined std::map() the original
    // shows. m_dwReserved04 = 0 is the only explicit store. Nothing else runs.
}

// 0x97E210
CPartyRegData::~CPartyRegData()
{
    // Empty: ~EntryMap runs implicitly after this and does the whole teardown the original inlines
    // (erase-all via TreeEraseSubtree 0x97C620, which frees each node's two wide SSO strings and the
    // 0x5C node, then frees the tree head node). Nothing is borrowed, so there is nothing to spare.
}

// 0x97DCA0
bool CPartyRegData::AddEntry(const SPartyRegEntry* pEntry)
{
    if ( m_mapEntries.find(pEntry->dwRegId) != m_mapEntries.end() )
        return false;
    m_mapEntries.insert(EntryMap::value_type(pEntry->dwRegId, *pEntry));
    return true;
}

// 0x97DD40
void CPartyRegData::RemoveEntry(DWORD dwRegId)
{
    EntryMap::iterator it = m_mapEntries.find(dwRegId);
    if ( it != m_mapEntries.end() )
        m_mapEntries.erase(it);
}

// 0x97DD90
SPartyRegEntry* CPartyRegData::FindEntry(DWORD dwRegId)
{
    EntryMap::iterator it = m_mapEntries.find(dwRegId);
    if ( it == m_mapEntries.end() )
        return NULL;
    return &it->second;
}
