#pragma once

// CMentorRegDataMgr.h: the training-camp (mentor) match registration store, embedded in
// CCharacterDependentData at +0xDC (the global instance is 0xEEECB4). It keeps the local character's own
// registration and the received list pages (CMentorRegData, from g_poolMentorRegData) by page number.
// No vtable, no RTTI; the name is ours (after CPartyRegDataMgr, its party-match twin). 0x6C bytes.

#include <windows.h>                // C_ASSERT, BYTE, DWORD
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LMap<K,V>::Type
#include "EngineCommon/MemPool.h"   // CMemPool (g_poolMentorRegData)
#include "client/SMentorRegEntry.h"
#include "client/SMentorRegPacket.h"
#include "client/CMentorRegData.h"

class CMentorRegDataMgr
{
public:
    // key = the list page; value = a CMentorRegData* owned by g_poolMentorRegData.
    typedef LMap<BYTE, CMentorRegData*>::Type PageMap;

    // 0x776470: the own entry and the empty page map, then Clear.
    CMentorRegDataMgr();
    // 0x7760B0: Not in the original (fix): the pages still mapped are returned to the pool through Clear; the map
    // frees its nodes, the own entry its strings.
    ~CMentorRegDataMgr();

    // 0x776200: the page numbers and the own entry reset, every page returned to the pool, the map
    // emptied.
    void Clear();
    // 0x7738C0: the page of the list received last and the page count.
    void SetPageInfo(BYTE byPage, BYTE byPageCount) { m_byPage = byPage; m_byPageCount = byPageCount; }
    // 0x7738D0: the own registration.
    SMentorRegEntry* GetEntry() { return &m_entry; }
    // 0x7738E0: the own registration's +0x14 value (the register answer 0xB47A sends it apart).
    void SetEntryValue14(DWORD dwValue) { m_entry.dwValue14 = dwValue; }
    // 0x7747C0: the own registration becomes a copy of *pEntry, or is reset for NULL.
    void SetEntry(const SMentorRegEntry* pEntry);
    // 0x775B00: the registrations of page byPage, or NULL.
    CMentorRegData* FindPageRegistrations(BYTE byPage);
    // The registrations of the page received last (the original's FindPageRegistrations(m_byPage)).
    CMentorRegData* GetCurrentPageRegistrations() { return FindPageRegistrations(m_byPage); }
    // 0x775BC0: the own registration filled from the register / modify answer and the local character
    // (its camp member record, the camp's member counts and honor level); NULL resets it.
    void SetRegistration(const SMentorRegPacket* pPacket);
    // 0x776360: the registrations of page byPage become pRegData (the old page goes back to the pool);
    // NULL removes the page and resets the own entry.
    void SetPageRegistrations(BYTE byPage, CMentorRegData* pRegData);

public:
    BYTE            m_byPage;           // +00 the mentor-match list page received last
    BYTE            m_byPageCount;      // +01 the pages of the list
    BYTE            m_abyReserved02[2]; // +02
    SMentorRegEntry m_entry;            // +04 (0x5C) the local character's own registration
    PageMap         m_mapPages;         // +60 (0x0C) the received pages

private:
    CMentorRegDataMgr(const CMentorRegDataMgr&);            // not defined
    CMentorRegDataMgr& operator=(const CMentorRegDataMgr&); // not defined
};

C_ASSERT(offsetof(CMentorRegDataMgr, m_byPageCount) == 0x01);
C_ASSERT(offsetof(CMentorRegDataMgr, m_entry) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CMentorRegDataMgr, m_mapPages) == (sizeof(void*) == 8 ? 112 : 0x60));
C_ASSERT(sizeof(CMentorRegDataMgr) == (sizeof(void*) == 8 ? 128 : 0x6C));

// 0xEEBF68: the CMentorRegData pool ("MENTOR", 100 per block; static constructor 0xD71030, destructor
// 0xD7C3A0). Defined in CMentorRegDataMgr.cpp.
extern CMemPool<0x4D454E544F520000ui64, CMentorRegData, 100, 1> g_poolMentorRegData;
