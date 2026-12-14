#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"          // LMap, LString
#include "client/sDataStream.h"

// SItemExtraData (heap 0x24; no RTTI; name ours): the data streams of a 3/3/13/14 or 3/3/13/15 item
// (the client twin of the server RefObjItemLinkTables). Three name -> stream maps: the streams of
// target A, of target P, and all of them (the only owner). CItemData::Parse builds it, the item's
// "[TAG:...],[TAG:...]" parameters fill it, ~CItemData deletes it. Tree nodes 0x30 (key at +0x0C,
// value at +0x28).
struct SItemExtraData
{
    typedef LMap<LString, sDataStream*>::Type DataStreamMap;

    // 0x975850
    SItemExtraData();
    // 0x975910: ClearOwnedData, then the three maps destruct.
    ~SItemExtraData();

    // 0x82F020: empty the A / P maps, delete every stream of mapAll, empty it.
    void ClearOwnedData();
    // 0x82F2B0 (index LookupBufStatusByName): the stream named strName (NULL when none); dwTag, the
    // stream tag the callers pass (UIU1, BCS1, ...), is not read.
    sDataStream* FindStream(DWORD dwTag, const LString& strName);
    // 0x82F310: parse a "[TAG:...],[TAG:...]" parameter into stream objects and file them.
    void ParseExpressionObjects(const LString& strDesc);

    DataStreamMap   m_mapA;     // +0x00 the streams of TARGET_A
    DataStreamMap   m_mapP;     // +0x0C the streams of TARGET_P
    DataStreamMap   m_mapAll;   // +0x18 every stream (owned); inlined accessor 0x82D4C0
};
C_ASSERT(offsetof(SItemExtraData, m_mapP) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(SItemExtraData, m_mapAll) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(sizeof(SItemExtraData) == (sizeof(void*) == 8 ? 48 : 0x24));
