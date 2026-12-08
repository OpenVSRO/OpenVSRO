#pragma once
#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <vector>
#include "SR_GameServer/Object/GObjChar.h"

// The collection book of the player (+0x22C0, 0x10 bytes; members in CollectionBook.cpp): the
// owner and the player's themes (sThemeData, CollectionBook.h) by theme ID. Missing reference
// data, NULL themes and bad slots are logged; several of them disconnect the player (reason 4).
struct sThemeData;

typedef std::map<DWORD, sThemeData*> CollectionBookThemeMap;

// CollectionBook.h: leaf helpers of the player's collection book (the theme / item code of
// sub_69E030 "Can't find RefCollectionBook_Theme ID : %u"). The player's book is PC_BLOCK_22C0
// (GObjPC.h; its members are defined here). The rest comes with later chunks.

// Obj::ZeroFirstDword (0x69DFB0, object in eax; sub_69E030): the 4-byte value object handed to
// sub_69F290 is set to 0. Returns the object.
DWORD* CollectionBookValue_Init(DWORD* pValue);

// ---------------------------------------------------------------------------------------------
// sThemeData (vftable 0xB08BD0, pooled through CQue<sThemeData>): one collection book theme of a
// player. Release (slot 0, 0x69DF70) clears the theme (0x69E0A0) and gives the object back to the
// pool; it logs "why do you about to delete already deleted ..." for an object not in use. The
// pool helpers and the rest of the members come with later chunks.
struct sThemeData
{
public:
    // sub_69DFC0 (__thiscall; the pool's object constructor, chunk 111): the vftable, the
    // vector empty, then Clear. The in-use byte is not set.
    sThemeData() { Clear(); }

    // sThemeData::vf00 (0x69DF70, chunk 96): an object in use is cleared (Clear) and goes back
    // to the pool; a second release is logged ("sThemeData") and asserted.
    virtual void Release();                                                 // 0

    // sub_69E0A0 (theme in eax; Release): the theme ID and the item count 0, the slot words
    // emptied.
    void Clear();                                                           // 0x69E0A0
    void ResetForPool() { Clear(); }

    // 0x69ED80 (IDA's j_STL_vector_Xran_198; slot in eax, &m_vecSlotBits in ecx; sub_69E790):
    // sets the bit of the 1-based item slot (checked: a word beyond the vector throws
    // out_of_range). The binary leaves (dwSlot - 1) & 0x1F in eax; the only caller ignores it.
    void SetSlot(DWORD dwSlot);
    // sub_69E030 (theme ID in edi, theme in esi; PC_BLOCK_22C0::Load / RegisterItem): the ID of
    // the reference theme and one zero slot word per 32 items of its CompleteNum (rounded up).
    // FALSE (logged) when the reference data has no theme of the ID.
    BOOL Init(DWORD dwThemeID);

    // The pool (CQue<sThemeData>; PoolObject_Alloc is sub_69DF60). Its initializer comes with a
    // later chunk.
    static CChunkAllocatorST<sThemeData> s_Pool;

public:
    BYTE                m_bInUse;           // +04
    DWORD               m_dwThemeID;        // +08 from the _RefCollectionBook_Theme row (+4)
    DWORD               m_nItemCount;       // +0C items collected
    std::vector<DWORD>  m_vecSlotBits;      // +10 bit n: item slot n + 1 is collected
};

C_ASSERT(FIELD_OFFSET(sThemeData, m_bInUse) == 0x04);

C_ASSERT(FIELD_OFFSET(sThemeData, m_dwThemeID) == 0x08);

C_ASSERT(FIELD_OFFSET(sThemeData, m_nItemCount) == 0x0C);

C_ASSERT(FIELD_OFFSET(sThemeData, m_vecSlotBits) == 0x10);
