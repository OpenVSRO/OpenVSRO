#pragma once
#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"               // LWString, LMap<K,V>::Type
#include "client/Data/MessageTipData.h"  // CMessageTipData, SMessageTipRecord

// CMessageTipManager (vftable 0xDD1B68, 1 slot; object extent 0x30) — the "random tip" picker the
// in-game interface shows on a timer. It filters the client's global message-tip records down to the
// ones that match the local character (race/type and level range), keeping a borrowed pointer to each
// match keyed by a running ordinal, then hands back the text-table key of a random match.
//
// The records live in, and are owned by, the global message-tip map (CGlobalDataManager +0x44C). This
// manager only borrows CMessageTipData pointers, so clearing m_mapEligible frees its own nodes but
// never the records themselves. Owned by CGInterface (stored at CGInterface +0x774).
class CMessageTipManager
{
public:
    // 0x814390: vftable + empty m_strTip + empty m_mapEligible + m_bFilterBuilt = 0.
    // m_byPlayerLevel / m_byPlayerType are intentionally left uninitialised (as in the original).
    CMessageTipManager();
    // 0x8142F0 (scalar deleting dtor 0x814420): clears m_mapEligible (nodes only) and frees m_strTip.
    virtual ~CMessageTipManager();                                                  // slot 0

    // 0x814120: builds the player filter on first use, then returns the text-table key of a random
    // eligible tip (empty when there is no local player or no match). The caller resolves the key to
    // the displayed text.
    const LWString& GetRandomText();

    // 0x8140B0: snapshots the local character's level and race/type, then builds the eligible set.
    void InitializePlayerFilter();
    // 0x813F90: walks the global record map and inserts every record that matches the snapshot,
    // keyed by a running ordinal.
    void BuildEligibleEntries();

public:
    // key = running ordinal 0..n-1; value = borrowed record pointer from the global map.
    typedef LMap<DWORD, CMessageTipData*>::Type EligibleMap;

    BYTE        m_bFilterBuilt;     // +04  0 until InitializePlayerFilter has run
    BYTE        m_byPlayerLevel;    // +05  local character level (player +0x868)
    BYTE        m_byPlayerType;     // +06  local character race/type (char-info record +0x9C)
    // +07 pad
    LWString    m_strTip;           // +08  last returned text-table key (0x1C)
    EligibleMap m_mapEligible;      // +24  matches for the current character (0x0C)
};

C_ASSERT(FIELD_OFFSET(CMessageTipManager, m_bFilterBuilt) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(CMessageTipManager, m_byPlayerLevel) == (sizeof(void*) == 8 ? 9 : 0x05));
C_ASSERT(FIELD_OFFSET(CMessageTipManager, m_byPlayerType) == (sizeof(void*) == 8 ? 10 : 0x06));
C_ASSERT(FIELD_OFFSET(CMessageTipManager, m_strTip) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(FIELD_OFFSET(CMessageTipManager, m_mapEligible) == (sizeof(void*) == 8 ? 48 : 0x24));
C_ASSERT(sizeof(CMessageTipManager) == (sizeof(void*) == 8 ? 64 : 0x30));
