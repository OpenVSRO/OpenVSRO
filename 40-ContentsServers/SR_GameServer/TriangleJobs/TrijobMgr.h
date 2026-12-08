#pragma once

#include <winsock2.h>
#include <windows.h>

#include <map>

#include "BSLib/ChunkAllocator.h"

class CGObjCOS;
class CGObjPC;

// Caravan.h: the leaf functions of the caravans of the game (RTTI CQue<Caravan>; the pooled
// entries of the map 0xCC3FC8, std::map<DWORD, Caravan*>, filled by sub_60C5A0). The rest comes
// with later chunks.

// Caravan (vftable 0xB01F68, 1 slot; 0x14 bytes): a trader the raiders may come to.
struct Caravan
{
    // Caravan::vf00 (0x60BC40): back to the pool (cleared); a released entry is logged ("why do
    // you about to delete already deleted !!! [Caravan]") and asserted.
    virtual void Release();                                 // 0

    // +00 vftable 0xB01F68
    BYTE    m_bInUse;       // +04 set by Caravan::Alloc
    BYTE    m_pad05[3];     // +05
    DWORD   m_dwKey;        // +08 the key of the map
    DWORD   m_dw0C;         // +0C
    DWORD   m_dw10;         // +10 a time (sub_60BD00: rand() based + 60000)

    // Former free functions (R4b, Caravan placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own. The static ones
    // take no Caravan.
    // sub_60BC00 (sub_60C5A0): an entry of the pool, marked in use.
    static Caravan* Alloc();                                // 0x60BC00
    // sub_60BC10 (pointer in esi, ecx passed to the pool; sub_60C610): a taken entry is cleared
    // (+08 .. +10) and goes back to the pool, the pointer is cleared. The caller ignores eax.
    static void FreePtr(Caravan*& pCaravan);                // 0x60BC10
    // sub_60BD00 (entry in esi; sub_60BC80, sub_60C5A0): m_dw0C 0, m_dw10 60000 + up to 60000 ms
    // (rand() / 32767 as a float, times 60000). Returns m_dw10.
    int ResetTime();                                        // 0x60BD00
    // sub_60BD40 (COS out in edi, player out in esi, entry pushed; sub_60BC80): the player of the
    // entry's game ID (*ppPC, NULL when gone) is a player in a region whose cart (*ppCOS) is in a
    // region and carries trade goods.
    BOOL GetTrader(CGObjCOS** ppCOS, CGObjPC** ppPC) const; // 0x60BD40
    // sub_60C5A0 (__stdcall game ID; sub_418100): a new entry (a reset time) for the game ID when
    // the map has none. The caller ignores eax.
    static void Add(DWORD dwGameID);                        // 0x60C5A0
    // sub_60BC80 (elapsed ms in eax, entry in ecx; UpdateAll): the time goes on; when it is up
    // (ResetTime) a trader with goods in a battle field gets raiders (Trade_SpawnRaiders); 0
    // when the entry has no trader with goods any more.
    BOOL Update(int nElapsed);                              // 0x60BC80
    // sub_60C610 (CGame::Update): Update of every entry with the elapsed ms of the game update;
    // an entry that returns 0 is released and erased.
    static void UpdateAll();                                // 0x60C610
};

C_ASSERT(sizeof(Caravan) == 0x14);

// 0xD15458: the pool (its dynamic initializer comes with a later chunk).
extern CChunkAllocatorST<Caravan> g_CaravanPool;

// 0xCC3FC8: the caravans by game ID (dynamic initializer sub_60C550, TrijobMgr.cpp).
extern std::map<DWORD, Caravan*> g_mapCaravan;

// The trade scale limits (0xC826C0: 0, then TRADESCALE1 .. 5_AMOUNT_MAX) and TRADE_MON_FACTOR
// (0xC826D8), read by GameInit_60C6C0.
extern int g_anTradeScaleAmountMax[6];
extern DWORD g_dwTradeMonFactor;

// sub_60C6C0 (InitializeGame): the trade scale limits from the configuration (defaults 408,
// 918, 1428, 2142, -1, factor 306). Each read asserts the reference data first.
void GameInit_60C6C0();
// sub_60BDD0 (player in eax; sub_60BF30): the continent of the player's region: 0 for CHINA,
// West_China, Oasis_Kingdom, Roc; 1 for Eu, Am, Ca, DELTA, SD, KingsValley; else 2 (asserted).
int Trade_GetContinentSide(CGObjPC* pPC);
// sub_60C1F0 (cart in eax, player in ecx; sub_60C160, sub_60C330): the trade scale of the
// cart's goods (NULL: the player's cart): the count of speciality goods * 348 / the level
// value of the player's level (20 .. 140), divided by 40 / the cart's size factor; a value
// between 0 and 1 counts as 1. 0 without a cart, for a cart that is no cart or with an empty
// inventory.
int Trade_GetGoodsScale(CGObjCOS* pCOS, CGObjPC* pPC);
// sub_60C160 (player in eax; sub_60BF30): Trade_GetGoodsScale of the player's cart; a cart with
// slot 188: (scale * 1.55 - 1) / TRADE_MON_FACTOR + 1; else above TRADESCALE1_AMOUNT_MAX
// (scale - 1) / TRADE_MON_FACTOR + 1, otherwise 1. 0 when the scale is 0.
int Trade_GetMonsterCount(CGObjPC* pPC);
// sub_60C360 (player in ebx; CGPackageItem::CalcPrice): the highest inventory value the
// player's cart may carry: (int)(the level value of the player's level (slot 74) * 10 * 0.125)
// * (TRADESCALE3_AMOUNT_MAX / 348) * 348, times 40 / the cart's size factor (rarity factor,
// else Speed2). 0 without a cart or for a cart that is no cart.
__int64 Trade_GetCartValueLimit(CGObjPC* pPC);
// sub_60C460 (count in eax; sub_60BF30): the count (at least 1), one more for rand() / 32767 >=
// 0.5, doubled for rand() % 100 below 2.
int Trade_RollCount(int nCount);
// sub_60C4B0 (player in eax, count pushed; sub_60BF30): the count (at least 1, doubled for
// rand() % 100 below 2) plus the higher of the player's level and the highest mastery level,
// minus 4 (at least 16), plus 0 .. 3 (rand() / 32767 as a float, times -4, truncated), minus 1.
int Trade_RollLevel(CGObjPC* pPC, int nCount);
// sub_60C330 (player in ecx; sub_60BF30, PC_TRIJOB_BLOCK::CheckSafeTrade): the step 0 .. 5 of the
// goods scale of the player's cart among the trade scale limits (unsigned).
BYTE Trade_GetScaleLevel(CGObjPC* pPC);
// sub_60BF30 (cart in eax, player in esi; Caravan::Update): the thief / hunter monsters of the
// trade around the cart (see the definition). 1; 0 without a count.
int Trade_SpawnRaiders(CGObjCOS* pCOS, CGObjPC* pPC);

