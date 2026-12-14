#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LList / LMap
#include "SPMLTableInfo.h"

struct __PML_TAG_BASIC;

// __PML_DATA_OUTPUT (RTTI name from its pool CMemPool<"PML007",__PML_DATA_OUTPUT,100,1> @0xEE95E0;
// 0x18 bytes, no vptr): a parsed PML markup text - the tags in text order and the layout counters of
// its tables. CIFPML builds one (0x64C0B0), CPMLParser::ParseDocument fills it (parser +0x1C) and
// CPMLLayer lays it out (layer +0x28).
struct __PML_DATA_OUTPUT
{
    // 0x9B6B70: give every tag back to its pool (by its type and command kind), then empty the tag
    // list and the table map.
    void ClearTags();
    // 0x9B65A0: the counters of a table, NULL when there is none under the key.
    SPMLTableInfo* FindTable(DWORD dwKey);
    // 0x9B6540 (the const instance of the same lookup).
    const SPMLTableInfo* FindTable(DWORD dwKey) const;

    LList<__PML_TAG_BASIC*>::Type       m_listTags;    // +0x00 the tags in text order (owned, pooled)
    LMap<DWORD, SPMLTableInfo>::Type    m_mapTables;   // +0x0C the tables by id (Not in the original (fix): char key in the original)
};

C_ASSERT(offsetof(__PML_DATA_OUTPUT, m_mapTables) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(sizeof(__PML_DATA_OUTPUT) == (sizeof(void*) == 8 ? 32 : 0x18));
