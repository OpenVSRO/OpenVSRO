#pragma once

// CPartyRegData.h: CPartyRegData, one party-recruit registration record. Pool-allocated
// (CMemPool<...,CPartyRegData,100,1>, pool vftable 0xDE115C) and managed by CPartyRegDataMgr.
// Holds a map of sub-entries keyed by DWORD. No base class. This file holds only the lifetime
// methods (ctor 0x97E350, dtor 0x97E210, scalar deleting dtor 0x97E390); the inserter/reader that
// pins the entry field names lives on CPartyRegDataMgr (another obj). One class per file.

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, DWORD, BYTE
#include <string.h>                 // memset

#include "BSLib/PoolStl.h"          // LWString, LMap<K,V>::Type

// SPartyRegEntry (0x48): the map value_type's value part. No RTTI; struct name and member names are
// ours. The teardown TreeEraseSubtree 0x97C620 destroys exactly two wide SSO strings at value-rel
// 0x10 and 0x2C; CPartyRegDataMgr::SetRegistration (0x97C530) fills the plain fields, the copy
// assignment is 0x740C30 (the compiler-generated one; constructor 0x740A40, destructor 0x737320).
struct SPartyRegEntry
{
    // 0x97C3B0: zero the plain fields up to +0x0D (the last two bytes stay) and clear both strings.
    void Reset()
    {
        dwRegId = 0;
        dwReserved04 = 0;
        byCountry = 0;
        byMemberCount = 0;
        byPurpose = 0;
        byPartyMode = 0;
        byMinLevel = 0;
        byMaxLevel = 0;
        strTitle.clear();
        strLeader.clear();
    }

    DWORD    dwRegId;           // +00  the registration / party id (0: none)
    DWORD    dwReserved04;      // +04  always 0
    BYTE     byCountry;         // +08  the local character's country
    BYTE     byMemberCount;     // +09  the party members (1 without a party)
    BYTE     byPurpose;         // +0A  0 hunting, 1 quest, 2 trader, 3 thief (2 / 3 hide the names)
    BYTE     byPartyMode;       // +0B  bit 0: experience shared (8 members), bit 1: items shared
    BYTE     byMinLevel;        // +0C  the level range of the wanted members
    BYTE     byMaxLevel;        // +0D
    WORD     wReserved0E;       // +0E  not cleared by Reset
    LWString strTitle;          // +10  wide SSO string (node-rel 0x20): the local character's name
    LWString strLeader;         // +2C  wide SSO string (node-rel 0x3C): the party title text
};

C_ASSERT(sizeof(SPartyRegEntry) == (sizeof(void*) == 8 ? 80 : 0x48));
C_ASSERT(FIELD_OFFSET(SPartyRegEntry, byCountry) == 0x08);
C_ASSERT(FIELD_OFFSET(SPartyRegEntry, byMaxLevel) == 0x0D);
C_ASSERT(FIELD_OFFSET(SPartyRegEntry, strTitle) == 0x10);
C_ASSERT(FIELD_OFFSET(SPartyRegEntry, strLeader) == (sizeof(void*) == 8 ? 48 : 0x2C));
// The RB-tree node is 0x5C: 0x0C control block + value_type pair + _Color/_Isnil at 0x58/0x59. The
// pair is const DWORD key @0 + SPartyRegEntry @4, so the two strings land at node 0x20 and 0x3C.
C_ASSERT(sizeof(std::pair<const DWORD, SPartyRegEntry>) == (sizeof(void*) == 8 ? 88 : 0x4C));

// CPartyRegData (vftable 0xDE1168, 1 slot: scalar deleting dtor 0x97E390), size 0x14. No base class.
class CPartyRegData
{
public:
    // Sub-entries of this registration keyed by DWORD. The tree head node and all data nodes are
    // pool-allocated through the container allocator; the map's own ctor/dtor handle them.
    typedef LMap<DWORD, SPartyRegEntry>::Type EntryMap;

    // 0x97E350
    CPartyRegData();
    // 0x97E210 (scalar deleting dtor 0x97E390, vtable slot 0)
    virtual ~CPartyRegData();                                           // slot 0

    // 0x97B920: the registrations of the page.
    EntryMap* GetEntries() { return &m_mapEntries; }
    // 0x97DCA0: a copy of *pEntry under its id, unless the id is listed already (then false).
    bool AddEntry(const SPartyRegEntry* pEntry);
    // 0x97DD40: the registration dwRegId is removed (if listed).
    void RemoveEntry(DWORD dwRegId);
    // 0x97DD90: the registration dwRegId, or NULL.
    SPartyRegEntry* FindEntry(DWORD dwRegId);

public:
    // +04: written 0 by the ctor; the party-match list answer stores the frame time it arrived.
    DWORD    m_dwReserved04;    // +04
    EntryMap m_mapEntries;      // +08 (0x0C)
};

C_ASSERT(FIELD_OFFSET(CPartyRegData, m_dwReserved04) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(CPartyRegData, m_mapEntries) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(sizeof(CPartyRegData) == (sizeof(void*) == 8 ? 32 : 0x14));
