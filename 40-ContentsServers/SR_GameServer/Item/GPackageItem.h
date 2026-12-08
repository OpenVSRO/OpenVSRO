#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>
#include <map>

#include "ServerCommon/ShardDB.h"            // CPackageItem
#include "ServerCommon/ShopApp.h"            // CShopApp, CShopAppGroup
#include "BSLib/Util/TimeSpan.h"             // CDateTime

// Manager_D6A9B4.h: the manager 0xD6A9B4 (g_pManager_D6A9B4, GetSingleton_D6A9B4; the object
// 0xD155F4, constructed by sub_6156F0): the special spawn table of the AI nests and the monsters
// with a fixed skill damage. Its name is not known.

// An entry of the table (the vector at +0 of 0xD6A9B4, filled by sub_6157E0 ..): the entries of
// a spawn kind (+14, the low nibble) are chosen by weight (+0C).
struct AI_SPAWN_ENTRY
{
    DWORD           dw00;                   // +00
    DWORD           dwEnabled;              // +04 1
    DWORD           dw08;                   // +08 1
    float           fWeight;                // +0C
    DWORD           dwRefObjID;             // +10 the monster
    DWORD           dwKind;                 // +14 the spawn kind it replaces (low nibble)
    BYTE            byKind;                 // +18 the new low nibble of the kind
    BYTE            ab19[3];                // +19
    WORD            wFixedDamage;           // +1C the damage a skill does to the monster
    WORD            w1E;                    // +1E
    DWORD           dw20;                   // +20 1: no notice and no slot 398 (sub_615A60)
};

C_ASSERT(FIELD_OFFSET(AI_SPAWN_ENTRY, wFixedDamage) == 0x1C);

C_ASSERT(FIELD_OFFSET(AI_SPAWN_ENTRY, dw20) == 0x20);

class CManager_D6A9B4
{
public:
    // sub_6156F0 (the static constructor of 0xD155F4): asserts that there is no manager yet and
    // sets g_pManager_D6A9B4; the table is empty.
    CManager_D6A9B4();
    // sub_615760 (registered at exit): Clear, the table's buffer is freed and g_pManager_D6A9B4
    // cleared.
    ~CManager_D6A9B4();

    // sub_615860: every entry is deleted, the table emptied.
    void Clear();
    // sub_6159A0 (__fastcall in, key): an entry has the key (+00).
    BOOL HasKey(DWORD dwKey);
    // sub_6158D0 (in esi, entry pushed): the entry joins the table; FALSE (asserted) for NULL,
    // FALSE when its key is there already (the entry is not freed), else TRUE.
    BOOL AddEntry(AI_SPAWN_ENTRY* pEntry);
    // sub_615910 (in esi, weight pushed; Initialize with 50): a new entry (zeroed, 0x24 bytes)
    // for the winter snowman (InitSnowmanEntry), then AddEntry; its result.
    BOOL AddSnowmanEntry(float fWeight);

    // sub_6159E0 (in ecx, RefObjID in edx; AI::CAIHive::SpawnNests, sub_582750, sub_5830B0,
    // sub_58E5F0): an entry has the RefObjID.
    BOOL HasRefObj(DWORD dwRefObjID);
    // sub_615A20 (in ecx, RefObjID in esi): the fixed damage of the first entry of the
    // RefObjID, 0 without one (ax; the upper half of eax is the entry pointer's or 0).
    WORD GetFixedDamage(DWORD dwRefObjID);

    // sub_6157E0 (in eax; InitializeGame, which ignores eax): the table is emptied (the entries
    // are not freed); with WINTER_EVENT_2009 on the snowman entry (weight 50) is added, else
    // "Failed to InsertNewSpawnData(). Winter event 2009" (asserted, 0).
    void Initialize();
    // sub_615A60 (in ecx, RefObjID in esi; CGObjMob::vf398): the +0x20 value of the first entry
    // of the RefObjID, 0 without one.
    int GetEntryValue20(DWORD dwRefObjID);                      // 0x615A60
    // sub_615AA0 (in ecx; AI::CNest::Spawn): the sum of the weights (+0C, float) of the
    // enabled entries (+04 1); 100 unless the sum is above 100 (or NaN), else the sum cut
    // to an integer (x87 fistp with truncation).
    DWORD GetTotalWeight();                                     // 0x615AA0

public:
    std::vector<AI_SPAWN_ENTRY*>    m_vecEntry;             // +00
};

C_ASSERT(sizeof(CManager_D6A9B4) == 0x10);

// sub_615B20 (entry in edi, weight pushed; sub_615910): the entry of the monster
// MOB_EV_WINTER_SNOWMAN: weight, 20000, flags 1, kind 1, fixed damage 1, +20 1; TRUE, or the
// assert's result without the monster.
BOOL AISpawnEntry_InitSnowman(AI_SPAWN_ENTRY* pEntry, float fWeight);

// Manager_D6A9B0.h: the manager 0xD6A9B0 (g_pManager_D6A9B0, GameExtern.h; the object 0xD155E8):
// a std::map whose keys go to every player that enters the world. Its name is not known; the
// constructor / destructor bodies are the map's (sub_614B50 / sub_614E60 through the exit thunk
// sub_614BC0). The values are the BYTEs of the 0x34BA message stored as DWORDs.

class CManager_D6A9B0
{
public:
    // sub_6149E0 (__stdcall; CGObjPC::PrepareEnterWorld): the count of the entries with a value
    // (BYTE, asserted above 255), then the key of each into g_PCDataStream. The caller ignores
    // eax.
    void WriteToPCDataStream();
    // sub_614900 (map in eax, key and value pushed; CGame::OnUnhandledMsg 0x34BA): a new key is
    // inserted with the value, a known key takes a different value; either change goes to every
    // game world as 0x34BA {key, BYTE value} (the game world manager asserted). Nothing for an
    // unchanged value. The caller ignores eax.
    void OnMsg34BA(DWORD dwKey, BYTE byValue);
    // sub_614800 (the dynamic initializer of the static object 0xD155E8): asserted when the
    // singleton is set already; 0xD6A9B0 = this, then the map (sub_614B50).
    CManager_D6A9B0();
    // sub_614870 (the atexit destructor): the map (sub_614E60), then 0xD6A9B0 = NULL.
    ~CManager_D6A9B0();

public:
    std::map<DWORD, DWORD>  m_map;      // +00 key -> value (0: not written to the stream)
};

// ---------------------------------------------------------------------------------------------
// CGPackageItem (vftable 0xB0294C, 4 slots, 0x3C bytes; GPackageItem.cpp): the game server's
// package item: the item objects of the scrap records (CGShop::vf00 0x616F50 allocates it).

class CGItem;
class CGObjNPCNPC;
class CGObjPC;
class CGStorage;
class IGObj;
struct STORAGE_UPDATE;

class CGPackageItem : public CPackageItem
{
public:
    // CGPackageItem::ctor (0x6160A0, __stdcall): the base, an empty item vector.
    CGPackageItem();
    // CGPackageItem::dtor (0x616120; slot 0 0x616100): the vector's buffer is freed (the item
    // objects are not released), then the base.
    virtual ~CGPackageItem();                                               // 0
    // CGPackageItem::vf01 (0x616190): the base, then CreateItems; 1 (CreateItems' result is
    // ignored).
    virtual int Initialize(CShopApp* pOwner, const RefPackageItem* pRef);   // 1
    // CGPackageItem::vf03 (0x6163D0): the cart limit of a single trade good (see the .cpp);
    // otherwise the base.
    virtual WORD CalcPrice(__int64* pnPrice, WORD* pwCount, void* pBuyer);  // 3

    // sub_6161C0 (__stdcall): every record of the list becomes an item object (CreateNPC at
    // the place of the owner's NPC, else 0x00010001) that is appended to m_vecItems; the
    // record leaves the list. FALSE when an object cannot be created (the rest stay), else
    // TRUE. A stackable item above its MaxStack is logged, cut to MaxStack and asserted.
    BOOL CreateItems();
    // 0x616E50 (IDA's j_STL_vector_Xran_74_2, package item in eax; CGShop::CheckBuy): the
    // first item object, NULL when the vector is empty (the binary repeats the empty check of
    // a checked [0]; it never throws). Former placeholder ShopGoods_GetFirstItem (GObjPC.h).
    CGItem* GetFirstItem() const;                                           // 0x616E50
    // sub_616D70 / sub_616DE0 (package item in eax, out in ebx; CGShop::CheckBuy): the begin
    // (ts44) / end (ts54) of the stock period row as a local date-time; CDateTime(0) without a
    // row.
    CDateTime GetStockPeriodBegin() const;                                  // 0x616D70
    CDateTime GetStockPeriodEnd() const;                                    // 0x616DE0

public:
    std::vector<CGItem*>    m_vecItems;     // +2C
};

C_ASSERT(FIELD_OFFSET(CGPackageItem, m_vecItems) == 0x2C);
C_ASSERT(sizeof(CGPackageItem) == 0x3C);

// ---------------------------------------------------------------------------------------------
// CGShopAppGroup (vftable 0xB02A34, 2 slots, 0x34 bytes; ctor 0x616C40 __stdcall, dtor
// 0x616CA0, deleting slot 1 0x616CF0 and slot 0 0x616BE0 of chunks 78 / 108): the game
// server's shop group with the NPC of the shops (GObjNPCNPC::m_pShop; former item mall
// placeholder CSilkmallItem, converted by chunk 79).

class CGShopAppGroup : public CShopAppGroup
{
public:
    // CGShopAppGroup::ctor (0x616C40): the base, no NPC.
    CGShopAppGroup();
    // CGShopAppGroup::vf00 (0x616BE0): a new CGShop, NULL when operator new fails.
    virtual CShopApp* CreateShopApp();                                      // 0
    // sub_616CA0 (deleting slot 1 0x616CF0): the base.
    virtual ~CGShopAppGroup();                                              // 1

    // sub_6199A0 (group in eax, player pushed; CGShop::PayAndUpdateStock, the 0x7046 / 0x7045
    // handlers of the player): the stock quantities of the group to the player (0xB121: 1,
    // WORD group ID, BYTE count, then DWORD package item ID and WORD stock quantity, 0 without
    // a record, per package item of m_mapStockQuantity). Asserts without a player (and goes
    // on); 0 without stock package items (the count is the low byte of the map size), else 1.
    // Former placeholder SilkmallShop_SendTo.
    int SendStockInfo(CGObjPC* pPC);                                        // 0x6199A0
    // sub_619AF0 (group in eax; CShopAppFactory::FindGroupByNPC; ShopAppFactory.cpp): the
    // RefObjID of the NPC (its slot 1), 0 without an NPC. Former placeholder
    // SilkmallShop_GetNPCRefObjID.
    DWORD GetNPCRefObjID() const;                                           // 0x619AF0

public:
    CGObjNPCNPC*    m_pNPC;         // +30 the shop NPC (CGObjNPCNPC::InitShop)
};

C_ASSERT(FIELD_OFFSET(CGShopAppGroup, m_pNPC) == 0x30);
C_ASSERT(sizeof(CGShopAppGroup) == 0x34);

// ---------------------------------------------------------------------------------------------
// CGShop (vftable 0xB02A18, 6 slots, 0x10 bytes; ctor 0x616E80 __stdcall and destructor
// 0x616F00 are the implicit ones, scalar deleting destructor vf01 0x616EE0; created by
// CGShopAppGroup::CreateShopApp 0x616BE0): the game server's shop application. Slots 4 / 5 are
// CShopApp's. The members of 0x616780 .. 0x6194E0 are the buy and sell checks and operations
// (former item mall placeholder CSilkmallChild, converted by chunk 79).
// The WORD results are 1 for success, else the error code of the storage operation (2 for a
// generic failure).

class CGShop : public CShopApp
{
public:
    // CGShop::vf00 (0x616F50): a new CGPackageItem, NULL when operator new fails.
    virtual CPackageItem* CreatePackageItem();                              // 0
    // CGShop::vf02 / vf03 (0x616FB0 / 0x616FD0): the base's; 1.
    virtual int Initialize(CShopAppGroup* pGroup, const RefShop* pRefShop); // 2
    virtual int LoadGoods();                                                // 3

    // sub_616FE0 (shop in esi): the NPC of the group (the group asserted, then read).
    CGObjNPCNPC* GetNPC() const;                                            // 0x616FE0
    // sub_616780 (shop in eax, tab in cx, slot pushed): the package item of the tab's goods
    // slot, NULL for a tab or a slot outside the lists (the tab compared as a WORD) and for an
    // empty tab.
    CGPackageItem* GetPackageItem(WORD wTab, BYTE bySlot);                  // 0x616780
    // sub_617000 (price in edi; shop, package item, count, player, bWithTax pushed): the price
    // of wCount through slot 5 into *pPrice. A package of one trade good with the shard flag
    // m_ShardInfo.bTeenage: the cart limit as CGPackageItem::CalcPrice (the count is cut to
    // what fits, *pPrice gets the gold of the cut count); 2 without an item or a cart, 0x1893
    // when nothing fits. Otherwise slot 5's result; with bWithTax 1 and a gold price the
    // fortress tax of the NPC for the player's guild is added (at least 1 gold).
    WORD CalcBuyPrice(RefPrice* pPrice, CGPackageItem* pPackageItem, WORD wCount, CGObjPC* pPC,
                      BOOL bWithTax);                                       // 0x617000
    // sub_617360 (package item in edx; shop, player, update, price pushed): CalcBuyPrice with
    // the tax into *pPrice (its mask cleared on failure), then the player's means of every
    // currency of the price: gold (0x180F), the token kinds 6 .. 9 (0x184A) and 10 (0x184D;
    // the tokens only for operation 0x2B, else 2 / an assert), the honor points (0x18D4), the
    // silk kinds 1 / 2 with the currency 4 part of the update (0x1880) and the guild points
    // (0x18C4 without a guild session, 0x18C5). Operation 0x2B needs a token currency.
    WORD CheckPayment(CGPackageItem* pPackageItem, CGObjPC* pPC, STORAGE_UPDATE* pUpdate,
                      RefPrice* pPrice);                                    // 0x617360
    // sub_617950 (shop in edx, package item in ebx; player, update pushed): CheckPayment into a
    // local price (the tokens are released on failure), then the ExpandTerm of the package
    // item: EXPAND_TERM_ONE (asserted) needs one currency, EXPAND_TERM_ALL all currencies of
    // the _RefPackageItem price; 2 otherwise (another term is asserted).
    WORD CheckPrice(CGPackageItem* pPackageItem, CGObjPC* pPC, STORAGE_UPDATE* pUpdate); // 0x617950
    // sub_617A30 (player in eax, shop in ecx; CGObjPC storage operations 0x08 / 0x18): the
    // access permissions of the _RefShop row. Former placeholder SilkmallChild_CheckBuyer.
    WORD CheckAccess(CGObjPC* pPC);                                         // 0x617A30
    // sub_617A50 (__stdcall shop, player, storage, first slot, update): the checks of a
    // purchase (tab, count, package item, the item mall name of operation 0x18, the cart limit
    // of a trade good, the empty slots, the stock quantity and period, the price and the
    // conditions to sell the package item). See BUG(GS-2731).
    WORD CheckBuy(CGObjPC* pPC, CGStorage* pStorage, int nFirst, STORAGE_UPDATE* pUpdate); // 0x617A50
    // sub_617EC0 (shop in eax, item in ecx, player pushed): the treat item conditions of the
    // _RefShop row for the item.
    WORD CheckTreatItem(CGObjPC* pPC, CGItem* pItem);                       // 0x617EC0
    // sub_617EE0 (storage in eax, player in edi; shop, update pushed): the item of the
    // update's source slot (0x1809 without) against the treat items and the two scrap item
    // rule maps +0x1A0 / +0x1C4 of the reference data; 2 without a player or a storage.
    WORD CheckSell(CGStorage* pStorage, CGObjPC* pPC, STORAGE_UPDATE* pUpdate); // 0x617EE0
    // sub_617F70 (player in ecx, shop in ebx; item, update pushed): the item checks of a sale
    // (database item, COS summoner state, trade good conditions with the NPC and the cart
    // distance, the NPC's interactions, the counts, a bag with items).
    WORD CheckSellItem(CGObjPC* pPC, CGItem* pItem, STORAGE_UPDATE* pUpdate); // 0x617F70
    // sub_6182A0 (storage in edx, shop in ecx, item in edi; player, count pushed): the item
    // checks of a purchase (room, the item mall gacha card with the teenage flag, trade good
    // conditions with the cart, the contain limit, the max stack and the scrap item rule map
    // +0x1B8 of the reference data).
    WORD CheckBuyItem(CGStorage* pStorage, CGItem* pItem, CGObjPC* pPC, WORD wCount); // 0x6182A0
    // sub_618580 (item in ebx, storage in esi; player, slot, update, count pushed): the stack
    // count of an expendable, the item into the slot (the slot joins the update's slot list),
    // then OnItemBought.
    static WORD PutBoughtItem(CGItem* pItem, CGStorage* pStorage, CGObjPC* pPC, BYTE bySlot,
                              STORAGE_UPDATE* pUpdate, WORD wCount);        // 0x618580
    // sub_6185F0 (item in edi; player, trader flag pushed): the creator name of a trade good,
    // the trader state, the timed job 7 of a type 2 trade good the player does not have yet
    // (asserted when it cannot be registered), then the scrap item rule map +0x1AC of the
    // reference data.
    static WORD OnItemBought(CGItem* pItem, CGObjPC* pPC, BYTE byTraderFlag); // 0x6185F0
    // sub_6186D0 (update in ebx; shop, player, package item pushed): CalcBuyPrice with the tax
    // (the tax part goes to the NPC's fortress), PayPrice, the update's NPC and guild, the
    // stock quantity less the count (the group's stock to the player; without an NPC the
    // 0x3167 notice to the shard manager); 1.
    WORD PayAndUpdateStock(STORAGE_UPDATE* pUpdate, CGObjPC* pPC, CGPackageItem* pPackageItem); // 0x6186D0
    // sub_618930 (price in eax; player, update, reason pushed): every currency of the price is
    // paid (gold through slot 91 with the reason, tokens, silk) and recorded in the update's
    // price list (STORAGE_UPDATE_LIST, the RefPrice layout). eax: leftovers (void here).
    static void PayPrice(const RefPrice* pPrice, CGObjPC* pPC, STORAGE_UPDATE* pUpdate,
                         int nReason);                                      // 0x618930
    // sub_618FE0 (__stdcall shop, player, storage, first slot, update): CheckBuy, then a copy
    // of every item object of the package item per count into free slots (rent rows: the
    // period must not have ended, the copy gets its rent info), then PayAndUpdateStock. On
    // failure the slots of the update are emptied again. Former placeholder
    // SilkmallChild_BuyItem. See BUG(GS-2732).
    WORD BuyItem(CGObjPC* pPC, CGStorage* pStorage, int nFirst, STORAGE_UPDATE* pUpdate); // 0x618FE0
    // sub_6194E0 (storage in edx, player in ecx; shop, update pushed): CheckSell and
    // CheckSellItem, then the sale price of the NPC (fortress tax, trade profit and job
    // experience, the weekly trijob reward), the buy back list and the update; the item leaves
    // the storage or its stack shrinks. Former placeholder SilkmallChild_SellItem.
    WORD SellItem(CGStorage* pStorage, CGObjPC* pPC, STORAGE_UPDATE* pUpdate); // 0x6194E0
};

C_ASSERT(sizeof(CGShop) == 0x10);
