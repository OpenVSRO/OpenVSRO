#include "CMentorRegData.h"

// 0x776160
CMentorRegData::CMentorRegData()
    : m_mapEntries()
{
    // The map's own constructor allocates the tree head; 0x776160 then zeroes m_dwArrivalTime.
    m_dwArrivalTime = 0;
}

// 0x776000
CMentorRegData::~CMentorRegData()
{
    // ~EntryMap erases every node (each entry's two wide strings) and frees the head.
}

// 0x7759A0
bool CMentorRegData::AddEntry(const SMentorRegEntry* pEntry)
{
    if ( m_mapEntries.find(pEntry->dwRegId) != m_mapEntries.end() )
        return false;
    m_mapEntries.insert(EntryMap::value_type(pEntry->dwRegId, *pEntry));
    return true;
}

// 0x775A50
void CMentorRegData::RemoveEntry(DWORD dwRegId)
{
    EntryMap::iterator it = m_mapEntries.find(dwRegId);
    if ( it != m_mapEntries.end() )
        m_mapEntries.erase(it);
}

// 0x775AA0
SMentorRegEntry* CMentorRegData::FindEntry(DWORD dwRegId)
{
    EntryMap::iterator it = m_mapEntries.find(dwRegId);
    if ( it == m_mapEntries.end() )
        return NULL;
    return &it->second;
}
