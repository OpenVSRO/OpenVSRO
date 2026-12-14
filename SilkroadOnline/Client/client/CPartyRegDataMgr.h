#pragma once

#include <windows.h>                // DWORD, BYTE, C_ASSERT, FIELD_OFFSET
#include <string>                   // std::string (the inbound packet's narrow name field)

#include "BSLib/PoolStl.h"          // LMap<K,V>::Type
class CMsgStreamBuffer;
#include "EngineCommon/MemPool.h"   // CMemPool (g_poolPartyRegData)
#include "client/CPartyRegData.h"   // SPartyRegEntry (the +0x08 entry), CPartyRegData (the map value)

// SPartyRegPacket (0x28): the party-registration request the packet handlers build on their own stack
// (sub_883780) and hand to SetRegistration by pointer. The manager reads it and never owns it; the
// caller frees the narrow name string itself (a plain CRT std::string, so this is std::string, not
// LString). Field names past the id are ours.
struct SPartyRegPacket
{
    // 0x883780 (the registration answers 0xB069 / 0xB06A): the id, the reserved dword, the four bytes
    // and the title.
    void Read(CMsgStreamBuffer* pMsg);

    DWORD       dwId;        // +00  registration / party id
    DWORD       dwUnused04;  // +04  present but never read by SetRegistration
    BYTE        byte08;      // +08
    BYTE        byte09;      // +09
    BYTE        byte0A;      // +0A
    BYTE        byte0B;      // +0B
    std::string strName;     // +0C  party title text (plain std::string, SSO cap 0x10; 0x1C bytes)
};

C_ASSERT(FIELD_OFFSET(SPartyRegPacket, strName) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(sizeof(SPartyRegPacket) == (sizeof(void*) == 8 ? 48 : 0x28));

// CPartyRegDataMgr (vftable 0xDE1170, 1 vslot = the scalar deleting destructor), object extent 0x5C.
// No base. The party-recruit registration manager: it keeps the local character's own registration
// entry plus a map of other players' CPartyRegData registrations keyed by id. It is an embedded member
// of CCharacterDependentData (+0x80); the global instance lives at 0xEEEC58. One class per file.
class CPartyRegDataMgr
{
public:
    // key = registration / party id; value = a CPartyRegData* owned by the global pool at 0xEEEB80.
    typedef LMap<DWORD, CPartyRegData*>::Type RegistrationMap;

    // 0x97E3B0: constructs the entry and the map, then ClearRegistrations() to reset them.
    CPartyRegDataMgr();
    // 0x97E2C0 (scalar deleting dtor 0x97E440, vtable slot 0).
    virtual ~CPartyRegDataMgr();                                            // slot 0

    // 0x97B930 (inlined): the page of the party-match list received last and the page count.
    void SetPageInfo(BYTE byPage, BYTE byPageCount) { m_byPage = byPage; m_byPageCount = byPageCount; }
    // 0x97B950 (inlined): the local character's own registration entry.
    SPartyRegEntry* GetEntry() { return &m_entry; }
    // 0x97C530: fills m_entry from the request packet and the local character (a NULL packet just
    // resets the entry and keeps the map). The return value is unused by the callers.
    void SetRegistration(const SPartyRegPacket* pPacket);
    // 0x97C960: m_entry becomes a copy of *pEntry (0x740C30), or is reset (0x97C3B0) for NULL.
    void SetEntry(const SPartyRegEntry* pEntry);
    // 0x97D160: clears the two flag bytes and the entry, pool-deletes every mapped CPartyRegData and
    // empties the map.
    void ClearRegistrations();
    // 0x97DDF0: the registrations of page byPage become pRegData (the old ones are returned to the
    // pool); NULL removes the page and resets the own entry.
    void SetPageRegistrations(BYTE byPage, CPartyRegData* pRegData);
    // 0x97DF00: the registrations of page byPage, or NULL.
    CPartyRegData* FindPageRegistrations(BYTE byPage);
    // The registrations of the page received last (the original's FindPageRegistrations(m_byPage)).
    CPartyRegData* GetCurrentPageRegistrations() { return FindPageRegistrations(m_byPage); }

public:
    BYTE            m_byPage;            // +04  the party-match list page received last (SetPageInfo)
    BYTE            m_byPageCount;       // +05  the pages of the list
    // +06..+07 padding
    SPartyRegEntry  m_entry;             // +08  (0x48) the local character's own registration entry
    RegistrationMap m_mapRegistrations;  // +50  (0x0C) the registrations of each received list page
};

C_ASSERT(FIELD_OFFSET(CPartyRegDataMgr, m_byPage) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(CPartyRegDataMgr, m_byPageCount) == (sizeof(void*) == 8 ? 9 : 0x05));
C_ASSERT(FIELD_OFFSET(CPartyRegDataMgr, m_entry) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(FIELD_OFFSET(CPartyRegDataMgr, m_mapRegistrations) == (sizeof(void*) == 8 ? 96 : 0x50));
C_ASSERT(sizeof(CPartyRegDataMgr) == (sizeof(void*) == 8 ? 112 : 0x5C));

// 0xEEEB80: the CPartyRegData pool (defined in CPartyRegDataMgr.cpp).
extern CMemPool<0x5245474441540000ui64, CPartyRegData, 100, 1> g_poolPartyRegData;
