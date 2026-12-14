#include "SCOSInfo.h"

#include <stdlib.h>                 // free (the SCosCooldown entries are ::operator new / free)
#include <new>                      // operator new

#include "CCOSDataMgr.h"            // CCOSDataMgr (the hunger notification)
#include "CICPlayer.h"              // g_pLocalPlayer, GetCosDataMgr

// --- unported callees ---

namespace
{
    const WORD HUNGER_HUNGRY_BELOW = 3000;
}

// 0x9A14C0
SCOSInfo::SCOSInfo()
{
    dwRefId = 0;
    dwCosId = 0;
    dwField08 = 0;
    dwField0C = 0;
    wHunger = 0;
    byField12 = 0;
    byField13 = 0;
    byType = 0;
    dwItemCount = 0;
    dwField38 = 0;
    dwField3C = 0;
    dwField40 = 0;
    dwField44 = 0;
    wStat48 = 0;
    wStat4A = 0;
    wStat4C = 0;
    wStat4E = 0;
    dwField50 = 0;
    dwField54 = 0;
    dwField58 = 0;
    dwField5C = 0;
    dwField60 = PAGE_COUNT;
    dwField163A8 = 0;
    fHungerRate = 0.0f;
    fHungerAccum = 0.0f;
    dwField163B4 = 0;
    dwField163C8 = 0;
    dwField163CC = 0;
    dwField163D0 = (DWORD)-1;
    byField163D4 = 0;
    dwField163F0 = 0;
}

// 0x9A1330
SCOSInfo::~SCOSInfo()
{
    for ( LMap<BYTE, SCosCooldown*>::Type::iterator it = m_mapCooldown.begin(); it != m_mapCooldown.end(); ++it )
        free(it->second);   // ::operator new maps to malloc in this CRT
}

// 0x99DB50
void SCOSInfo::ClearInventory()
{
    for ( int nPage = 0; nPage < (int)dwField60; ++nPage )
    {
        for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
        {
            CSOItem& item = m_items[nPage * SLOTS_PER_PAGE + i];
            item.m_bValid = 0;
            item.SetState24(0);
        }
    }
    byField163D4 = 0;
}

// 0x99DBA0
CSOItem* SCOSInfo::GetInventorySlot(int nPage, int nIndex)
{
    return &m_items[nPage * SLOTS_PER_PAGE + nIndex];
}

// 0x99DBD0
CSOItem* SCOSInfo::GetInventorySlotByIndex(int nSlot)
{
    return GetInventorySlot(nSlot / SLOTS_PER_PAGE, nSlot % SLOTS_PER_PAGE);
}

// 0x99DC10
int SCOSInfo::FindEmptySlotInPage(int nPage)
{
    if ( nPage >= (int)dwField60 )
        return -1;
    int i = 0;
    while ( m_items[nPage * SLOTS_PER_PAGE + i].m_bValid )
    {
        if ( ++i >= SLOTS_PER_PAGE )
            return -1;
    }
    const unsigned int nSlot = i + SLOTS_PER_PAGE * nPage;
    if ( nSlot >= dwItemCount )
        return -1;
    return (int)nSlot;
}

// 0x99DC70
int SCOSInfo::FindEmptySlotNear(int nSlot)
{
    const int nPage = nSlot / SLOTS_PER_PAGE;
    if ( !m_items[nSlot].m_bValid && nSlot < (int)dwItemCount )
        return nSlot;
    int i = 0;
    while ( m_items[nPage * SLOTS_PER_PAGE + i].m_bValid )
    {
        if ( ++i >= SLOTS_PER_PAGE )
            return -1;
    }
    const unsigned int nFound = i + SLOTS_PER_PAGE * nPage;
    if ( nFound >= dwItemCount )
        return -1;
    return (int)nFound;
}

// 0x99DD00
bool SCOSInfo::IsInventoryEmpty() const
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        if ( m_items[i].m_bValid )
            return false;
    }
    return true;
}

// 0x99DD50
bool SCOSInfo::IsStateTwoOrThree() const
{
    return byType == 3 || byType == 2;
}

// 0x9A2050
CSOItem* SCOSInfo::SetInventorySlot(int nPage, int nIndex, CSOItem* pItem)
{
    CSOItem* pSlot = &m_items[nPage * SLOTS_PER_PAGE + nIndex];
    *pSlot = *pItem;
    if ( pSlot->m_bValid )
        pSlot->SetRefItemId(pItem->GetRefItemId());
    return pSlot;
}

// 0x9A20A0
CSOItem* SCOSInfo::SetInventorySlotByIndex(int nSlot, CSOItem* pItem)
{
    return SetInventorySlot(nSlot / SLOTS_PER_PAGE, nSlot % SLOTS_PER_PAGE, pItem);
}

// 0x99F800
void SCOSInfo::UpdateCooldowns(DWORD dwElapsedMs)
{
    if ( m_mapSkillCooldown.empty() )
        return;
    for ( LMap<DWORD, int>::Type::iterator it = m_mapSkillCooldown.begin(); it != m_mapSkillCooldown.end(); ++it )
    {
        it->second -= dwElapsedMs / 1000;
        if ( it->second < 0 )
            it->second = 0;
    }
}

// 0x9A07C0
void SCOSInfo::SetCooldown(DWORD dwId, int nMs)
{
    LMap<DWORD, int>::Type::iterator it = m_mapSkillCooldown.find(dwId);
    if ( it == m_mapSkillCooldown.end() )
    {
        const int nSeconds = nMs > 0 ? nMs / 1000 : 0;
        m_mapSkillCooldown.insert(LMap<DWORD, int>::Type::value_type(dwId, nSeconds));
    }
    else if ( nMs >= 0 )
    {
        it->second = nMs / 1000;
    }
}

// 0x9A0870
void SCOSInfo::RemoveCooldown(int bByKey, DWORD dwKey)
{
    if ( m_mapSkillCooldown.empty() )
        return;
    if ( bByKey )
    {
        LMap<DWORD, int>::Type::iterator it = m_mapSkillCooldown.find(dwKey);
        if ( it != m_mapSkillCooldown.end() )
            m_mapSkillCooldown.erase(it);
    }
    else
    {
        m_mapSkillCooldown.erase(m_mapSkillCooldown.begin());
    }
}

// 0x9A08F0
int SCOSInfo::GetCooldown(int bByKey, DWORD dwKey)
{
    if ( m_mapSkillCooldown.empty() )
        return 0;
    if ( !bByKey )
        return m_mapSkillCooldown.begin()->second;
    LMap<DWORD, int>::Type::iterator it = m_mapSkillCooldown.find(dwKey);
    if ( it == m_mapSkillCooldown.end() )
        return 0;
    return it->second;
}

// 0x9A0970
void SCOSInfo::AddTimedEntry(DWORD dwId, BYTE bySlot, int nSeconds)
{
    SCosCooldown* pEntry = static_cast<SCosCooldown*>(::operator new(sizeof(SCosCooldown)));
    pEntry->dwField0 = dwId;
    pEntry->byField4 = bySlot;
    pEntry->nRemaining = nSeconds;
    // The insert keeps the entry out when bySlot is already taken; it is freed then.
    if ( !m_mapCooldown.insert(LMap<BYTE, SCosCooldown*>::Type::value_type(bySlot, pEntry)).second )
        free(pEntry);
}

// 0x9A09D0
void SCOSInfo::SetTimedEntryDuration(BYTE bySlot, int nSeconds)
{
    LMap<BYTE, SCosCooldown*>::Type::iterator it = m_mapCooldown.find(bySlot);
    if ( it != m_mapCooldown.end() )
        it->second->nRemaining = nSeconds;
}

// 0x9A0A30
void SCOSInfo::RemoveTimedEntry(BYTE bySlot)
{
    LMap<BYTE, SCosCooldown*>::Type::iterator it = m_mapCooldown.find(bySlot);
    if ( it == m_mapCooldown.end() )
        return;
    free(it->second);   // ::operator new maps to malloc in this CRT
    m_mapCooldown.erase(it);
}

// 0x9A0AA0
void SCOSInfo::UpdateTimedEntry(BYTE bySlot, DWORD dwElapsedMs)
{
    LMap<BYTE, SCosCooldown*>::Type::iterator it = m_mapCooldown.find(bySlot);
    if ( it == m_mapCooldown.end() )
        return;
    SCosCooldown* pEntry = it->second;
    pEntry->nRemaining -= dwElapsedMs / 1000;
    if ( pEntry->nRemaining < 0 )
        pEntry->nRemaining = 0;
}

// 0x9A0B20
int SCOSInfo::GetTimedEntryDuration(BYTE bySlot)
{
    LMap<BYTE, SCosCooldown*>::Type::iterator it = m_mapCooldown.find(bySlot);
    if ( it == m_mapCooldown.end() )
        return 0;
    return it->second->nRemaining;
}

// 0x9A0F30
BOOL SCOSInfo::UpdateResourceDecay(float fElapsed, int /*nUnused*/)
{
    if ( fHungerRate <= 0.000001 )
        return FALSE;
    const float fAccum = fElapsed * fHungerRate + fHungerAccum;
    fHungerAccum = fAccum;
    if ( fAccum < 1.0f )
        return FALSE;
    const WORD wOldHunger = wHunger;
    const __int64 n64Drain = (__int64)fAccum;
    fHungerAccum = fAccum - (float)(unsigned int)n64Drain;
    wHunger = (WORD)(wOldHunger - n64Drain);
    if ( wOldHunger >= HUNGER_HUNGRY_BELOW && wHunger < HUNGER_HUNGRY_BELOW )
        g_pLocalPlayer->GetCosDataMgr()->OnCosHungerChanged(dwCosId, 1);
    return TRUE;
}
