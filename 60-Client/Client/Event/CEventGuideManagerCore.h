#pragma once

#include <windows.h>                 // BOOL, DWORD
#include <stddef.h>                  // offsetof

#include "BSLib/PoolStl.h"           // LMap<K,V>::Type (the client's pooled std::map)
#include "__SEventGuideEnumValue.h"  // POD base at +8
#include "SEventGuideCondition.h"    // owned condition record (map value)

class CStringProcessW;               // 10-Library/gfxmainframe/String/StringProcessW.h
struct STRING_SEPARATORS_W;          // 10-Library/gfxmainframe/String/StringSeparatorsW.h

// CEventGuideManagerCore (RTTI .?AVCEventGuideManagerCore@@, vftable 0xDE10F4). Loads gameguidedata.txt
// rows into a two-level condition map and, for a (category, sub) query, picks the first condition whose
// context and already-shown mask allow it, returning the guide id to display. Source:
// D:\vss-od\Silkroad\Client\client\GameGuideData.cpp. sizeof 0x28.
//
// Layout: vptr(+0), pad(+4), __SEventGuideEnumValue base(+8..+0x17), m_mapConditions(+0x18), pad(+0x24).
// The derived CEventGuideManager (vftable 0xDE1108) adds no data and overrides only slot 3; it is a
// separate class (not ported here).
class CEventGuideManagerCore : public __SEventGuideEnumValue
{
public:
    // Outer: category -> (condition id -> owned SEventGuideCondition*). Both keys unsigned DWORD.
    typedef LMap<DWORD, SEventGuideCondition*>::Type InnerConditionMap;
    typedef LMap<DWORD, InnerConditionMap>::Type     ConditionMap;

    // 0x97A9F0: nState = 0, qwMask = 0, empty map.
    CEventGuideManagerCore();
    // 0x97A870 (vtable slot 0 is the compiler-emitted deleting dtor 0x97AA30): frees every owned
    // condition, then clears the map.
    virtual ~CEventGuideManagerCore();

    // slot 1 (0x9770B0): resolve the guide for a query, run the selection hook, return the guide id.
    virtual int GetGuide(DWORD dwCategory, DWORD dwSubArg);
    // slot 2 (0x979910): pick the matching condition and return its guide id (0 when none).
    virtual int GetGuideForCondition(DWORD dwCategory, DWORD dwSubArg, int* pOutRepeatable);
    // slot 3 (0x9770F0): no-op in Core (the derived class sends the "guide shown" request here).
    virtual void OnGuideSelected(int nGuideId, int nRepeatable);

    // 0x977100: a null entry, a non-overlapping mask, or a repeatable entry all pass.
    BOOL CheckConditionMask(const SEventGuideCondition* pEntry) const;
    // 0x979000: look a (category, condition) pair up in the two-level map (NULL on a miss).
    SEventGuideCondition* FindCondition(DWORD dwCategory, DWORD dwConditionId);
    // 0x979600: the condition exists, its context matches, and its mask check passes.
    BOOL CheckCondition(DWORD dwCategory, DWORD dwConditionId);
    // 0x979720: collect candidate conditions for the query and return the first that passes (-1 = none).
    DWORD SelectCondition(DWORD dwCategory, DWORD dwSubArg);
    // 0x97A330: insert an owned condition under map[category][condition] (always returns TRUE).
    BOOL AddCondition(SEventGuideCondition* pEntry);
    // 0x97A5C0: parse one gameguidedata.txt row, allocate a condition, and add it (always returns TRUE).
    BOOL ReadCondition(CStringProcessW* pStr, STRING_SEPARATORS_W* pSeparators);

public:
    ConditionMap m_mapConditions;   // +0x18
};

C_ASSERT(offsetof(CEventGuideManagerCore, nState)         == 0x08);  // inherited base at +8
C_ASSERT(offsetof(CEventGuideManagerCore, qwMask)         == 0x10);
C_ASSERT(offsetof(CEventGuideManagerCore, m_mapConditions) == 0x18);
C_ASSERT(sizeof(CEventGuideManagerCore) == 0x28);
