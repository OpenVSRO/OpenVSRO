#pragma once

// CMentorRegData.h: CMentorRegData, one received page of the mentor-match list (the registrations by
// id). Pool-allocated (CMemPool<"MENTOR", CMentorRegData, 100, 1> g_poolMentorRegData, 0xEEBF68) and
// owned by CMentorRegDataMgr. No vtable, no base. The RTTI name comes from the pool template. 0x10 bytes.

#include <windows.h>                // C_ASSERT, DWORD
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LMap<K,V>::Type
#include "client/SMentorRegEntry.h"

class CMentorRegData
{
public:
    typedef LMap<DWORD, SMentorRegEntry>::Type EntryMap;

    // 0x776160 (index MapConstruct): the empty map; the arrival time stays as the pool left it (the
    // list answer sets it at once).
    CMentorRegData();
    // 0x776000: the map's nodes and head freed.
    ~CMentorRegData();

    // 0x7738B0: the registrations of the page.
    EntryMap* GetEntries() { return &m_mapEntries; }
    // 0x7759A0: a copy of *pEntry under its id, unless the id is listed already (then false).
    bool AddEntry(const SMentorRegEntry* pEntry);
    // 0x775A50: the registration dwRegId is removed (if listed).
    void RemoveEntry(DWORD dwRegId);
    // 0x775AA0: the registration dwRegId, or NULL.
    SMentorRegEntry* FindEntry(DWORD dwRegId);

public:
    DWORD    m_dwArrivalTime;   // +00 g_dwFrameTime when the list answer (0xB47D) arrived
    EntryMap m_mapEntries;      // +04 (0x0C)

private:
    CMentorRegData(const CMentorRegData&);            // not defined
    CMentorRegData& operator=(const CMentorRegData&); // not defined
};

C_ASSERT(offsetof(CMentorRegData, m_mapEntries) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CMentorRegData) == (sizeof(void*) == 8 ? 24 : 0x10));
// The RB-tree node is 0x70 (0x0C control block + key + the 0x5C entry + _Color/_Isnil), freed with
// 112 bytes by 0x776000.
C_ASSERT(sizeof(std::pair<const DWORD, SMentorRegEntry>) == (sizeof(void*) == 8 ? 112 : 0x60));
