#include "client/ItemReuseDelayManager.h"

#include "gfx/gfxmainframe/FrameTime.h"     // g_dwElapsedTime

// 0x9BAAF0: the containers' constructors only.
CItemReuseDelayManager::CItemReuseDelayManager()
{
}

// 0x9BAA20
CItemReuseDelayManager::~CItemReuseDelayManager()
{
    Clear();
}

// 0x9B7D50
void CItemReuseDelayManager::Clear()
{
    m_listDelay.clear();
    ClearItemDelays();
}

void CItemReuseDelayManager::ClearItemDelays()
{
    m_mapGroupDelay.clear();
    m_mapItemDelay.clear();
}

// 0x9B9F60. The elapsed time is read once. The rate is the quotient of the counted-down time and
// the total time (x87: fild / fidiv), compared with 0 before it is stored. Not in the original (fix): a delay with a
// total time of 0 gave an infinite rate (division by zero); its rate is 0 now.
void CItemReuseDelayManager::Update()
{
    int nElapsed = (int)g_dwElapsedTime;

    for (LList<SReuseDelay>::Type::iterator it = m_listDelay.begin(); it != m_listDelay.end(); )
    {
        if (it->nRemainTime > 0)
        {
            int nRemain = it->nRemainTime - nElapsed;
            it->nRemainTime = (nRemain <= 0) ? 0 : nRemain;
            float fRate = it->nTotalTime ? (float)it->nRemainTime / it->nTotalTime : 0.0f;   // Not in the original (fix): no division by a total time of 0
            if (fRate <= 0.0f)
                fRate = 0.0f;
            it->fRemainRate = fRate;
            ++it;
        }
        else if (it->dwKind == REUSE_DELAY_KIND_PERSISTENT)
        {
            it->nRemainTime = 1;
            ++it;
        }
        else
        {
            it = m_listDelay.erase(it);
        }
    }

    LList<BYTE>::Type listExpiredGroup;
    for (LMap<BYTE, SReuseDelay>::Type::iterator it = m_mapGroupDelay.begin(); it != m_mapGroupDelay.end(); ++it)
    {
        if (it->second.nRemainTime > 0)
        {
            int nRemain = it->second.nRemainTime - nElapsed;
            it->second.nRemainTime = (nRemain <= 0) ? 0 : nRemain;
            float fRate = it->second.nTotalTime ? (float)it->second.nRemainTime / it->second.nTotalTime : 0.0f;   // Not in the original (fix): no division by a total time of 0
            if (fRate <= 0.0f)
                fRate = 0.0f;
            it->second.fRemainRate = fRate;
        }
        else
        {
            listExpiredGroup.push_back(it->first);
        }
    }
    for (LList<BYTE>::Type::iterator it = listExpiredGroup.begin(); it != listExpiredGroup.end(); ++it)
    {
        BYTE byGroup = *it;
        m_mapGroupDelay.erase(m_mapGroupDelay.find(byGroup));
    }

    LList<DWORD>::Type listExpiredItem;
    for (LMap<DWORD, SReuseDelay>::Type::iterator it = m_mapItemDelay.begin(); it != m_mapItemDelay.end(); ++it)
    {
        if (it->second.nRemainTime > 0)
        {
            int nRemain = it->second.nRemainTime - nElapsed;
            it->second.nRemainTime = (nRemain <= 0) ? 0 : nRemain;
            float fRate = it->second.nTotalTime ? (float)it->second.nRemainTime / it->second.nTotalTime : 0.0f;   // Not in the original (fix): no division by a total time of 0
            if (fRate <= 0.0f)
                fRate = 0.0f;
            it->second.fRemainRate = fRate;
        }
        else
        {
            listExpiredItem.push_back(it->first);
        }
    }
    for (LList<DWORD>::Type::iterator it = listExpiredItem.begin(); it != listExpiredItem.end(); ++it)
    {
        DWORD dwItemID = *it;
        m_mapItemDelay.erase(m_mapItemDelay.find(dwItemID));
    }
}

// 0x9B93E0. eax: the old last node (the push_back's link), void here.
void CItemReuseDelayManager::AddDelay(DWORD dwKind, int nTime)
{
    SReuseDelay delay = { dwKind, 0, nTime, nTime, 0.0f };
    m_listDelay.push_back(delay);
}

// 0x9B9440.
void CItemReuseDelayManager::SetRemainTime(DWORD dwKind, int nRemainTime)
{
    for (LList<SReuseDelay>::Type::iterator it = m_listDelay.begin(); it != m_listDelay.end(); ++it)
    {
        if (it->dwKind == dwKind)
        {
            it->nRemainTime = nRemainTime;
            return;
        }
    }
}

// 0x9B9480
bool CItemReuseDelayManager::HasDelay(DWORD dwKind)
{
    for (LList<SReuseDelay>::Type::iterator it = m_listDelay.begin(); it != m_listDelay.end(); ++it)
    {
        if (it->dwKind == dwKind)
            return true;
    }
    return false;
}

// 0x9B94D0
float CItemReuseDelayManager::GetRemainRate(DWORD dwKind)
{
    for (LList<SReuseDelay>::Type::iterator it = m_listDelay.begin(); it != m_listDelay.end(); ++it)
    {
        if (it->dwKind == dwKind)
            return it->fRemainRate;
    }
    return 0.0f;
}

// 0x9B9520
int CItemReuseDelayManager::GetRemainTime(DWORD dwKind)
{
    for (LList<SReuseDelay>::Type::iterator it = m_listDelay.begin(); it != m_listDelay.end(); ++it)
    {
        if (it->dwKind == dwKind)
            return it->nRemainTime;
    }
    return 0;
}

// 0x9BA400
void CItemReuseDelayManager::RemoveDelay(DWORD dwKind)
{
    for (LList<SReuseDelay>::Type::iterator it = m_listDelay.begin(); it != m_listDelay.end(); ++it)
    {
        if (it->dwKind == dwKind)
        {
            m_listDelay.erase(it);
            return;
        }
    }
}

// 0x9BA390
void CItemReuseDelayManager::RemovePersistentDelays()
{
    for (LList<SReuseDelay>::Type::iterator it = m_listDelay.begin(); it != m_listDelay.end(); )
    {
        if (it->dwKind != REUSE_DELAY_KIND_PERSISTENT)
            ++it;
        else
            it = m_listDelay.erase(it);
    }
}

// 0x9BA460. eax: the address of the insert's result pair on the stack, void here.
void CItemReuseDelayManager::AddGroupDelay(BYTE byGroup, int nRemainTime, int nTotalTime)
{
    SReuseDelay delay = { REUSE_DELAY_KIND_ITEM, byGroup, nTotalTime, nRemainTime, 0.0f };
    m_mapGroupDelay.insert(LMap<BYTE, SReuseDelay>::Type::value_type(byGroup, delay));
}

// 0x9BA4C0
void CItemReuseDelayManager::SetGroupRemainTime(BYTE byGroup, int nRemainTime)
{
    LMap<BYTE, SReuseDelay>::Type::iterator it = m_mapGroupDelay.find(byGroup);
    if (it != m_mapGroupDelay.end())
        it->second.nRemainTime = nRemainTime;
}

// 0x9BA510
void CItemReuseDelayManager::RemoveGroupDelay(BYTE byGroup)
{
    LMap<BYTE, SReuseDelay>::Type::iterator it = m_mapGroupDelay.find(byGroup);
    if (it != m_mapGroupDelay.end())
        m_mapGroupDelay.erase(it);
}

// 0x9BA560
float CItemReuseDelayManager::GetGroupRemainRate(BYTE byGroup)
{
    LMap<BYTE, SReuseDelay>::Type::iterator it = m_mapGroupDelay.find(byGroup);
    if (it == m_mapGroupDelay.end())
        return 0.0f;
    return it->second.fRemainRate;
}

// 0x9BA5C0
int CItemReuseDelayManager::GetGroupRemainTime(BYTE byGroup)
{
    LMap<BYTE, SReuseDelay>::Type::iterator it = m_mapGroupDelay.find(byGroup);
    if (it == m_mapGroupDelay.end())
        return 0;
    return it->second.nRemainTime;
}

// 0x9BA620. eax: as AddGroupDelay, void here.
void CItemReuseDelayManager::AddItemDelay(DWORD dwItemID, int nRemainTime, int nTotalTime)
{
    SReuseDelay delay = { REUSE_DELAY_KIND_ITEM, 0, nTotalTime, nRemainTime, 0.0f };
    m_mapItemDelay.insert(LMap<DWORD, SReuseDelay>::Type::value_type(dwItemID, delay));
}

// 0x9BA680
float CItemReuseDelayManager::GetItemRemainRate(DWORD dwItemID)
{
    LMap<DWORD, SReuseDelay>::Type::iterator it = m_mapItemDelay.find(dwItemID);
    if (it == m_mapItemDelay.end())
        return 0.0f;
    return it->second.fRemainRate;
}

// 0x9BA6E0
int CItemReuseDelayManager::GetItemRemainTime(DWORD dwItemID)
{
    LMap<DWORD, SReuseDelay>::Type::iterator it = m_mapItemDelay.find(dwItemID);
    if (it == m_mapItemDelay.end())
        return 0;
    return it->second.nRemainTime;
}
