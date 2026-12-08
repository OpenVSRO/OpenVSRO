#include "CLayerEntity.h"
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm::ReadValue (the inlined Refill pattern)
#include <algorithm>                     // std::find

// 0xC72650
CLayerEntity::CLayerEntity()
    : m_dwId(0)
{
    // The id list and the name are default constructed (empty).
}

// 0xC71090
BOOL CLayerEntity::ContainsObject(int nObjectId) const
{
    if (nObjectId < 0)
        return FALSE;
    return std::find(m_objectIds.begin(), m_objectIds.end(), (DWORD)nObjectId) != m_objectIds.end();
}

// 0xC72150
void CLayerEntity::AddObject(int nObjectId)
{
    if (nObjectId >= 0 && !ContainsObject(nObjectId))
        m_objectIds.push_back((DWORD)nObjectId);
}

// 0xC71010
void CLayerEntity::RemoveObject(int nObjectId)
{
    if (nObjectId < 0)
        return;
    LVector<DWORD>::Type::iterator it = std::find(m_objectIds.begin(), m_objectIds.end(), (DWORD)nObjectId);
    if (it != m_objectIds.end())
        m_objectIds.erase(it);
}

// 0xC72180
void CLayerEntity::Load(CJArchiveFm& ar)
{
    ar.ReadValue(m_dwId);
    int nCount;
    ar.ReadValue(nCount);
    if (nCount > 0)
    {
        m_objectIds.reserve(nCount);
        m_objectIds.resize(nCount, 0);
        for (LVector<DWORD>::Type::iterator it = m_objectIds.begin(); it != m_objectIds.end(); ++it)
            ar.ReadValue(*it);
    }
}
