#pragma once

#include <winsock2.h>
#include <windows.h>
#include <sqltypes.h>

#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSLib/ChunkAllocator.h"
#include "BSLib/DB/Database.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameSingleton.h"
#include "SR_GameServer/Storage/GStorage.h"

class CGItem;

class CGObj;

class CGObjPC;

class CGStorage;

class AQ_OpenMarket;

class CInstanceOpenMarket;

class CDBRecord;

class CMsg;

// The open market (consignment trade) of the game server: the goods of a player
// (COpenMarketAgent, CGObjPC + 0x21DC), the search results of a player (OpenMarketContext) and
// the manager (COpenMarketMgr, 0xCCEE0C) that answers the 0x3510 requests and posts the
// AQ_OpenMarket jobs. Goods and contexts are pool objects.

// ---------------------------------------------------------------------------------------------
// openmarket_goods

// One entry of the open market (vftable 0xAE71EC, 0xE0 bytes); the columns follow _OpenMarket.
struct openmarket_goods
{
public:
    // sub_4772F0 (sub_47D780, the block allocation of the pool): the strings and lists only.
    openmarket_goods() {}
    // openmarket_goods::vf00 (0x477610): back to the pool (0xCCED50); a goods not in use is
    // logged and asserted.
    virtual void Release();                                                 // 0
    // openmarket_goods::dtor (0x4773b0)
    virtual ~openmarket_goods() {}                                          // 1

    // sub_477880 (goods in edi): the slot and the status 0xFF, the values 0, the strings
    // empty; the item, binding option and COS records go back to their tables (4, 0x33, 7).
    void Reset();
    // sub_4776A0 (player in ebx, asserted; record in edi; goods in esi): the columns of the
    // record and the CharID (slot 224) of the player.
    void CopyFromRecord(CGObjPC* pPC, const CInstanceOpenMarket* pRecord);
    // sub_4777A0 (record in edi, goods in esi): the columns of the record, SellFee 0.
    void CopyFromSearchRecord(const CInstanceOpenMarket* pRecord);
    // Obj::SetField_0x34 (0x477a90, goods in eax)
    void SetStatus(BYTE byStatus) { Status = byStatus; }
    // sub_477AA0 (goods in edi): (now - EndDate) <= 1 second.
    BOOL IsBeforeEnd() const;
    // sub_477B30 (goods in eax, time in edi): (time - EndDate) > 1 second.
    BOOL IsExpiredAt(const TIMESTAMP_STRUCT* pTime) const;

    // sub_47E830 (goods in eax, packet in edi): the inventory slot, SellCnt, RefItemID,
    // TidGroupID and Price of one entry of a puton request.
    void ReadPutonRequest(CMsg* pMsg);
    // sub_47E8C0 (goods in ecx, opcode in eax, packet pushed): the fields of the goods the
    // answer with the opcode carries; the end time is EndDate as a time value. An unknown
    // opcode asserts.
    void WriteTo(WORD wOpcode, CMsg* pMsg);

public:
    // +04: padding after the vfptr (the class is 8-byte aligned: __int64 members)
    BYTE                m_byInUse;              // +08 taken from the pool
    BYTE                m_bySlot;               // +09 the inventory slot
    WORD                m_w0A;                  // +0A
    DWORD               m_dwSellerCharID;       // +0C the CharID of the owner / the buyer
    int                 JID;                    // +10
    int                 PersnalID;              // +14
    std::string         CharName16;             // +18
    BYTE                Status;                 // +34 0 on sale, 1 bought, 2 expired, 0xFF none
    int                 RefItemID;              // +38
    int                 TidGroupID;             // +3C
    BYTE                ItemClass;              // +40
    __int64             ItemID;                 // +48
    int                 SellCnt;                // +50
    __int64             Price;                  // +58
    __int64             Deposit;                // +60
    __int64             SellFee;                // +68
    TIMESTAMP_STRUCT    RegDate;                // +70
    TIMESTAMP_STRUCT    EndDate;                // +80
    int                 UseCash;                // +90
    __int64             Serial64;               // +98
    CDBRecordList       m_listItem;             // +A0 CInstanceItem
    CDBRecordList       m_listBindingOption;    // +AC CInstanceBindingOptionWithItem
    CDBRecordList       m_listCOS;              // +B8 CInstanceCOS
    std::string         m_strItemText;          // +C4
};

C_ASSERT(FIELD_OFFSET(openmarket_goods, m_dwSellerCharID) == 0x0C);

C_ASSERT(FIELD_OFFSET(openmarket_goods, CharName16) == 0x18);

C_ASSERT(FIELD_OFFSET(openmarket_goods, Status) == 0x34);

C_ASSERT(FIELD_OFFSET(openmarket_goods, ItemID) == 0x48);

C_ASSERT(FIELD_OFFSET(openmarket_goods, Price) == 0x58);

C_ASSERT(FIELD_OFFSET(openmarket_goods, RegDate) == 0x70);

C_ASSERT(FIELD_OFFSET(openmarket_goods, EndDate) == 0x80);

C_ASSERT(FIELD_OFFSET(openmarket_goods, UseCash) == 0x90);

C_ASSERT(FIELD_OFFSET(openmarket_goods, Serial64) == 0x98);

C_ASSERT(FIELD_OFFSET(openmarket_goods, m_listItem) == 0xA0);

C_ASSERT(FIELD_OFFSET(openmarket_goods, m_listCOS) == 0xB8);

C_ASSERT(FIELD_OFFSET(openmarket_goods, m_strItemText) == 0xC4);

C_ASSERT(sizeof(openmarket_goods) == 0xE0);

// 0xCCED50: the pool of the goods (static initializer sub_47C6E0, atexit sub_47C7A0).
extern CChunkAllocatorST<openmarket_goods> g_OpenMarketGoodsPool;

// sub_4775E0 (pool in ecx): a goods of the pool, marked in use.
openmarket_goods* OpenMarketGoods_Alloc();

// sub_4775F0 (pool in ecx, the pointer in esi): the goods back to the pool (when in use); the
// pointer becomes NULL.
void OpenMarketGoods_Release(openmarket_goods** ppGoods);

// sub_47EC50 (timestamp in edi, time in eax; the GS18 range, also inlined in sub_478050): the
// local time of the time, fraction 0.
class CDateTime;

void OpenMarket_ToTimestamp(TIMESTAMP_STRUCT* pStamp, CDateTime* pTime);

// ---------------------------------------------------------------------------------------------
// OpenMarketContext

// The search results of a player (vftable of OpenMarketContext, 0x18 bytes; the values of the
// manager's map).
struct OpenMarketContext
{
public:
    typedef std::vector<openmarket_goods*> GoodsVector;

    // sub_4774B0 (sub_47DA20, the block allocation of the pool): the vector, then Clear.
    OpenMarketContext();
    // OpenMarketContext::vf00 (0x477670): back to the pool (0xCCEDB0); a context not in use is
    // logged and asserted.
    virtual void Release();                                                 // 0
    // Not virtual: the vftable has the one slot (0xAE71F8).
    ~OpenMarketContext() {}

    // sub_477BC0 (context in eax): +5 cleared, every goods reset and released, the vector
    // emptied.
    void Clear();
    // sub_477C70 (context in edx; name, PersnalID pushed): the goods with the PersnalID whose
    // CharName16 equals the name (CompareStringA, locale 0x400); NULL when there is none.
    openmarket_goods* FindItem(const std::string& strCharName, int nPersnalID);
    // sub_477D40 (PersnalID in edx; context, name pushed): the first goods with the PersnalID
    // is reset, released and erased when the name matches (1). 0 when there is none, when it
    // is NULL or when the name differs (logged).
    BOOL EraseItem(int nPersnalID, const std::string& strCharName);

public:
    BYTE            m_byInUse;      // +04 taken from the pool
    BYTE            m_byPage;       // +05
    GoodsVector     m_vecGoods;     // +08

public:
    // Former free functions (R4b, OpenMarketContext placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own. The static ones
    // take no OpenMarketContext.
    // sub_477640 (pool in ecx): a context of the pool, marked in use.
    static OpenMarketContext* Alloc();                      // 0x477640
    // sub_477650 (pool in ecx, the pointer in esi): the context back to the pool (when in use);
    // the pointer becomes NULL.
    static void ReleaseContext(OpenMarketContext** ppContext); // 0x477650
};

C_ASSERT(FIELD_OFFSET(OpenMarketContext, m_byInUse) == 0x04);

C_ASSERT(FIELD_OFFSET(OpenMarketContext, m_vecGoods) == 0x08);

C_ASSERT(sizeof(OpenMarketContext) == 0x18);

// 0xCCEDB0: the pool of the contexts (static initializer sub_47C960, atexit sub_47CA20).
extern CChunkAllocatorST<OpenMarketContext> g_OpenMarketContextPool;

// ---------------------------------------------------------------------------------------------
// COpenMarketAgent

// The goods of a player (vftable of COpenMarketAgent, 0x10 bytes, CGObjPC + 0x21DC).
class COpenMarketAgent
{
public:
    typedef std::list<openmarket_goods*> GoodsList;

    // sub_477EA0 (__stdcall; CGObjPC::ctor)
    COpenMarketAgent() {}
    // COpenMarketAgent::dtor (0x477f20, deleting vf00 0x477f00): Clear, then the list.
    virtual ~COpenMarketAgent();                                            // 0

    // sub_477FA0 (agent in eax; CGObjPC::vf214, sub_4DF050): every goods reset and released
    // (sub_47E7B0), the list emptied.
    void Clear();
    // sub_477FE0 (pool in ecx; agent, player, record pushed): a goods of the pool with the
    // record (CopyFromRecord) at the end of the list; NULL when the pool has none.
    openmarket_goods* AddGoods(CGObjPC* pPC, const CInstanceOpenMarket* pRecord);
    // sub_478050 (player in eax; agent, goods pushed): UseCash (slot 27 of the player's
    // service of kind 11), the sell fee, RegDate now, EndDate now + 3 days + slot 30 of the
    // service (seconds), status 0; the goods at the end of the list. Always 1.
    BOOL RegisterGoods(CGObjPC* pPC, openmarket_goods* pGoods);
    // sub_4781C0 (__stdcall; agent, goods, player): every goods of the request takes its item
    // out of the inventory: JID, CharID, RegisterGoods, the item's ID64, serial, degree (and
    // for an equipment its text); the item is popped and removed from the game. FALSE when a
    // slot is empty (the goods before it stay registered).
    BOOL PutonGoods(GoodsList* pGoods, CGObjPC* pPC);
    // sub_478380 (player in eax; agent, PersnalID, list pushed): the goods with the PersnalID
    // (on sale or expired) gets the first free inventory slot and moves to pOut. 1, 0x700E
    // without a free slot, 3 when there is none or its ID64 / serial is invalid, 0x7020 for
    // another status, 2 for a NULL entry.
    WORD PutoutItemWithDBIDX(CGObjPC* pPC, DWORD dwPersnalID, GoodsList* pOut);
    // sub_478590 (__stdcall; agent, player, list): every expired goods (status 2) gets the
    // next free inventory slot and moves to pOut, until the inventory is full. 1, 2 for a NULL
    // entry or an invalid ID64 / serial.
    WORD PutoutItemOverTime(CGObjPC* pPC, GoodsList* pOut);
    // sub_4787F0 (__stdcall; agent, list, service RefItemID; COpenMarketMgr::
    // UpdateOpenMarketGoods sub_47A2E0): the service of the player ended. The goods on sale
    // and the goods registered with the service lose its period (Params[1] of the service's
    // reference item, seconds); the ones that are over then get 28 more days with status 2.
    // All of them go to pOut. FALSE for an unknown service or a NULL entry.
    BOOL OnServiceEnded(GoodsList* pOut, DWORD dwServiceRefID);
    // sub_4789D0 (__stdcall; agent, list; sub_47A2E0): the goods on sale that are over get 28
    // more days with status 2; sold and expired goods (status 1 / 2) that are over get status
    // 0xFF and leave the list. Both go to pOut. FALSE for a NULL entry.
    BOOL CheckExpired(GoodsList* pOut);
    // sub_478C00 (agent in eax, player in ecx): the goods the player can still register on
    // the current page of 10 (the limit is 10 plus slot 29 of his service of kind 11); 0 at the
    // limit.
    BYTE CalcFreeSlots(CGObjPC* pPC);
    // sub_478D50 (agent in eax, PersnalID in edi): the goods with the PersnalID, NULL when there
    // is none.
    openmarket_goods* FindGoods(int nPersnalID);
    // sub_478DB0 (agent in eax, PersnalID in edx): the goods is released (not reset) and its
    // entry erased; 1, 0 when there is none.
    BOOL RemoveGoods(int nPersnalID);
    // sub_478C60 (agent in eax, gold in ecx, PersnalID in edi, list pushed): a sold goods
    // (status 1) gets status 0xFF, its price and deposit less the sell fee go to *pnGold and
    // it goes to pOut (it stays in the list). 1, 0x701E when there is none or it has status
    // 0xFF, 2 otherwise.
    WORD ReceiptGoods(DWORD dwPersnalID, __int64* pnGold, GoodsList* pOut);
    // Obj::FieldPtr_0x4 (0x478d40, agent in eax)
    GoodsList* GetGoodsList() { return &m_listGoods; }

public:
    GoodsList       m_listGoods;    // +04
};

C_ASSERT(FIELD_OFFSET(COpenMarketAgent, m_listGoods) == 0x04);

C_ASSERT(sizeof(COpenMarketAgent) == 0x10);

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS36 (the services of the player)

// The service set of a player is its timed job manager (slot 374 (+0x5D8), CGObjPC::vf374;
// CTimedJobManager, TJ_CharParamKeeper.h): the jobs (CTimedJob) of m_setJobs, each with its
// record (+8, ITimedJobCommonData: slot 26 the category, 27 the job ID, 29 .. 32 Data1 ..
// Data4; Data3 of the open market service is the sell fee rate). LINKGAP pass: the former
// stand-ins CTimedJobManager / CTimedJob / ITimedJobCommonData and their slot wrappers are
// gone.
class CTimedJobManager;

class CTimedJob;

// sub_477520 (set in eax, kind in bl; CGObjPC::vf175 / vf176, CGItemExpendable::vf309, the
// open market ...): the first entry whose service has the kind, NULL when there is none.
CTimedJob* GObjServiceSet_FindByKind(CTimedJobManager* pSet, BYTE byKind);

// ---------------------------------------------------------------------------------------------
// Provided by GS19 / GS27 (CGame, CGStorage)

// sub_4B7F10 / sub_4B7E90 (CGStorage::PopItem / SetItem): CGStorage::PopItem / CGStorage::PutItem,
// GStorage.h.

// GItem_Slot326: CGItemCOSSummoner::SetEngagedCOS (slot 326, 0x493440; LINKGAP pass 3).

// GItem_Slot327: CGItemCOSSummoner::SetEngagedCOSforOpenMarket (slot 327, 0x493590; LINKGAP pass 3).
