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
    // (+08 .. +10) and goes back to the pool, the pointer is cleared.
    static void FreePtr(Caravan*& pCaravan);                // 0x60BC10
    // sub_60BD00 (entry in esi; sub_60BC80, sub_60C5A0): m_dw0C 0, m_dw10 60000 + up to 60000 ms
    // (rand() / 32767 as a float, times 60000). Returns m_dw10.
    int ResetTime();                                        // 0x60BD00
    // sub_60BD40 (COS out in edi, player out in esi, entry pushed; sub_60BC80): the player of the
    // entry's game ID (*ppPC, NULL when gone) is a player in a region whose cart (*ppCOS) is in a
    // region and carries trade goods.
    BOOL GetTrader(CGObjCOS** ppCOS, CGObjPC** ppPC) const; // 0x60BD40
    // sub_60C5A0 (__stdcall game ID; sub_418100): a new entry (a reset time) for the game ID when
    // the map has none.
    static void Add(DWORD dwGameID);                        // 0x60C5A0
    // sub_60BC80 (elapsed ms in eax, entry in ecx; UpdateAll): the time goes on; when it is up
    // (ResetTime) a trader with goods in a battle field gets raiders (CGObjPC::SpawnTradeRaiders); 0
    // when the entry has no trader with goods any more.
    BOOL Update(int nElapsed);                              // 0x60BC80
    // sub_60C610 (CGame::Update): Update of every entry with the elapsed ms of the game update;
    // an entry that returns 0 is released and erased.
    static void UpdateAll();                                // 0x60C610
};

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
// sub_60C460 (count in eax; sub_60BF30): the count (at least 1), one more for rand() / 32767 >=
// 0.5, doubled for rand() % 100 below 2.
int Trade_RollCount(int nCount);
