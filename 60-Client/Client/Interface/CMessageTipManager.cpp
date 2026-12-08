#include "CMessageTipManager.h"
#include "Client/Data/RefShopLookups.h"                // g_GlobalDataManager.GetCharacterData (0x93F630)
#include "Client/Data/CCharacterData.h"                // SCharacterRecord

#include <stdlib.h>   // rand
#include <utility>    // std::make_pair

#include "Client/Object/Character/CICPlayer.h"   // g_pLocalPlayer (the local character)
#include "Client/CGlobalDataManager.h"   // g_GlobalDataManager: the message-tip records

// --- Foreign dependencies (owners not yet ported; typed views / externs, address in a comment) ---

// The client's global message-tip record map is CGlobalDataManager::m_mapMessageTip (+0x44C, reached
// through the accessor 0x8CB910). Records are owned there; this manager only borrows the pointers, so
// it never deletes a value.

// The local player is the real CICPlayer (g_pLocalPlayer, CICPlayer.h): its level and its ref object
// id (slot 31, CICharactor::GetRefObjId).


CMessageTipManager::CMessageTipManager()
    : m_bFilterBuilt(0)
{
    // m_strTip and m_mapEligible default-construct empty; m_byPlayerLevel / m_byPlayerType stay
    // uninitialised, matching the original ctor (0x814390).
}

CMessageTipManager::~CMessageTipManager()
{
    // m_mapEligible clears (its nodes only, values are borrowed) and m_strTip frees its buffer,
    // both inline in the original dtor (0x8142F0).
}

const LWString& CMessageTipManager::GetRandomText()
{
    if (!m_bFilterBuilt)
    {
        if (!g_pLocalPlayer)
        {
            m_strTip.clear();
            return m_strTip;
        }
        InitializePlayerFilter();
    }

    DWORD nCount = static_cast<DWORD>(m_mapEligible.size());
    if (nCount == 0)
    {
        m_strTip.clear();
        return m_strTip;
    }

    DWORD key = static_cast<DWORD>(rand()) % nCount;
    EligibleMap::iterator it = m_mapEligible.find(key);   // the key is always present (0..n-1)
    m_strTip.assign(it->second->GetData()->strTextStrID, 0, LWString::npos);
    return m_strTip;
}

void CMessageTipManager::InitializePlayerFilter()
{
    m_bFilterBuilt = 1;
    m_byPlayerLevel = g_pLocalPlayer->m_byLevel;
    m_byPlayerType = g_GlobalDataManager.GetCharacterData(g_pLocalPlayer->GetRefObjId())->byCountry;

    BuildEligibleEntries();
}

void CMessageTipManager::BuildEligibleEntries()
{
    DWORD ordinal = 0;
    EligibleMap& mapTips = g_GlobalDataManager.m_mapMessageTip;
    for (EligibleMap::iterator it = mapTips.begin();
         it != mapTips.end(); ++it)
    {
        CMessageTipData* pData = it->second;
        SMessageTipRecord* pRecord = pData->GetData();

        if ((pRecord->byColumn3 == 3 || pRecord->byColumn3 == m_byPlayerType)
            && m_byPlayerLevel >= pRecord->byColumn4
            && m_byPlayerLevel <= pRecord->byColumn5)
        {
            m_mapEligible.insert(std::make_pair(ordinal, pData));
            ++ordinal;
        }
    }
    // The original never clears m_mapEligible first; it only runs once, guarded by m_bFilterBuilt.
}
