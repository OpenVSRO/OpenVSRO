#include "CPartyRegDataMgr.h"

#include <string.h>                 // memcpy

#include "EngineCommon/MemPool.h"   // CMemPool
#include "client/StringConvert.h"   // MultiToWide (0x4FC700, already ported)
#include "CCharacterDependentData.h"   // g_charDependentData (the local party)
#include "CICPlayer.h"               // g_pLocalPlayer (the local character)
#include "Data/SObjectDefinition.h" // SObjectDefinition::byCountry
#include "client/MsgStreamBuffer.h"   // CMsgStreamBuffer

// --- Foreign dependencies (owners not yet ported; typed views / externs, address in a comment) ---

// 0xEEEB80: the global CPartyRegData object pool (its static constructor / destructor 0x97BFE0 /
// 0x97C000 are the pool's). The party-match list answer allocates the pages from it; ClearRegistrations
// and SetPageRegistrations return them.
CMemPool<0x5245474441540000ui64, CPartyRegData, 100, 1> g_poolPartyRegData;

// The local character is the real CICPlayer (g_pLocalPlayer, CICPlayer.h): its name and the country of
// its effective reference record (slot 36, CICharactor::GetEffectiveReferenceData).

// CCharacterDependentData global instance (sro_client 0xEEEBD8); the CPartyRegDataMgr is its embedded
// member at +0x80. Owner not yet ported; the two tiny getters SetRegistration calls are typed externs
// at their addresses (each reads from this+0x20).


// 0x97E3B0
CPartyRegDataMgr::CPartyRegDataMgr()
{
    // m_entry (SPartyRegEntry) and m_mapRegistrations are built by their implicit member initializers:
    // the original's placement-new of the entry ctor (0x740A40) and the map ctor. Each LWString of the
    // entry starts empty and the map allocates its tree head node (size 0). The entry ctor also zeroes
    // raw10; ClearRegistrations() does that here immediately, so the member's uninitialised raw10 is
    // reset before anything reads it (behaviour-equivalent).
    ClearRegistrations();   // 0x97D160
}

// 0x97E2C0. The original destructor left the pooled registration values in the map to leak;
// return them to the pool here (ClearRegistrations also resets the entry, which the implicit
// member destructors then tidy).
CPartyRegDataMgr::~CPartyRegDataMgr()
{
    ClearRegistrations();
}

// 0x97C530
void CPartyRegDataMgr::SetRegistration(const SPartyRegPacket* pPacket)
{
    if (!pPacket)
    {
        m_entry.Reset();                  // 0x97C3B0: clear the fields + both strings, keep the map
        return;
    }

    m_entry.dwRegId = pPacket->dwId;
    m_entry.dwReserved04 = 0;

    m_entry.byCountry = g_pLocalPlayer->GetEffectiveReferenceData()->byCountry;

    if (g_charDependentData.IsPartyActive())
        m_entry.byMemberCount = (BYTE)g_charDependentData.GetParty()->nMemberCount;
    else
        m_entry.byMemberCount = 1;

    m_entry.byPurpose = pPacket->byte09;   // note the +8/+9 swap into +0x0B / +0x0A
    m_entry.byPartyMode = pPacket->byte08;
    m_entry.byMinLevel = pPacket->byte0A;
    m_entry.byMaxLevel = pPacket->byte0B;

    // First string = the local character's name (singleton +0x110); second = the party title text.
    // Field names (strTitle/strLeader) stay as declared in CPartyRegData.h; only the semantics differ.
    m_entry.strTitle.assign(g_pLocalPlayer->m_strName, 0, LWString::npos);   // 0x46ED50 wstring::assign
    MultiToWide(pPacket->strName.c_str(), &m_entry.strLeader);                // 0x4FC700
}

// 0x883780
void SPartyRegPacket::Read(CMsgStreamBuffer* pMsg)
{
    *pMsg >> dwId;
    *pMsg >> dwUnused04;
    *pMsg >> byte08;
    *pMsg >> byte09;
    *pMsg >> byte0A;
    *pMsg >> byte0B;
    // (0x873560 reads straight into the std::string.)
    LString strTitle;
    *pMsg >> strTitle;
    strName.assign(strTitle.c_str(), strTitle.size());
}

// 0x97C960
void CPartyRegDataMgr::SetEntry(const SPartyRegEntry* pEntry)
{
    if (pEntry)
        m_entry = *pEntry;
    else
        m_entry.Reset();
}

// 0x97D160
void CPartyRegDataMgr::ClearRegistrations()
{
    m_byPage = 0;
    m_byPageCount = 0;
    m_entry.Reset();                  // 0x97C3B0

    for (RegistrationMap::iterator it = m_mapRegistrations.begin();
         it != m_mapRegistrations.end(); ++it)
    {
        // Delete runs the value's virtual destructor and returns the item to the pool; the map node
        // itself stays valid (only the pointee is freed), so the walk continues safely.
        g_poolPartyRegData.Delete(it->second);
    }
    m_mapRegistrations.clear();
}

// 0x97DDF0
void CPartyRegDataMgr::SetPageRegistrations(BYTE byPage, CPartyRegData* pRegData)
{
    RegistrationMap::iterator it = m_mapRegistrations.find(byPage);
    if ( it != m_mapRegistrations.end() )
    {
        g_poolPartyRegData.Delete(it->second);   // 0x97C050
        m_mapRegistrations.erase(it);
    }
    if ( !pRegData )
    {
        m_entry.Reset();                      // 0x97C3B0
        return;
    }
    m_mapRegistrations.insert(RegistrationMap::value_type(byPage, pRegData));
}

// 0x97DF00
CPartyRegData* CPartyRegDataMgr::FindPageRegistrations(BYTE byPage)
{
    RegistrationMap::iterator it = m_mapRegistrations.find(byPage);
    if ( it == m_mapRegistrations.end() )
        return NULL;
    return it->second;
}
