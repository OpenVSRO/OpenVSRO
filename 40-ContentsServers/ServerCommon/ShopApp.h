#pragma once

#include <windows.h>
#include <map>
#include <vector>
#include "BSLib/SingletonT.h"

class CPackageItem;
class CShopApp;
struct RefPrice;
struct RefShop;
struct RefShopGroup;

// ShopApp.h: the shop application of an NPC shop (ServerCommon\ShopApp.cpp of the original,
// 0x866770 .. 0x869410 of SR_GameServer): CShopApp, the shop group base CShopAppGroup and the
// goods cache CShopDataModel. The game server derives CGShop / CGShopAppGroup
// (SR_GameServer\Item\GPackageItem.h).
//
// The goods of a shop: one vector per tab of the _RefShop row, each with the package item of
// every goods slot (MAX_ITEM_PER_SHOP_TAB slots at most, NULL for an empty slot).
typedef std::vector<CPackageItem*>      ShopTabGoods;
typedef std::vector<ShopTabGoods*>      ShopGoods;

// ---------------------------------------------------------------------------------------------
// CShopAppGroup (vftable 0xB029FC, 2 slots, 0x30 bytes; ctor sub_616800, dtor 0x616880 and
// slot 0 0x5ECF80): the shops of a _RefShopGroup row (one NPC). The game
// server derives CGShopAppGroup (+0x30 the NPC). The plan puts the class in GPackageItem.h; it
// is declared here because ShopApp.cpp (ServerCommon) uses its maps.

class CShopAppGroup
{
public:
    // sub_616800 (__stdcall): the vftable, the vector and the maps empty, no reference.
    CShopAppGroup();
    // Slot 0 (0x5ECF80 in the base, a folded body): the new shop application.
    virtual CShopApp* CreateShopApp();                                      // 0
    // CShopAppGroup::dtor (0x616880; deleting slot 1 0x616930): the maps, then the vector's
    // buffer (the shops are not freed).
    virtual ~CShopAppGroup();                                               // 1

    // sub_867540 (package item in edi, group pushed; CShopApp::LoadStockQuantity): asserts the
    // package item (and goes on) and its reference; the package item joins m_mapStockQuantity
    // by its _RefPackageItem ID unless the ID is there. eax: an iterator address (no caller
    // reads it).
    void AddStockQuantityItem(CPackageItem* pPackageItem);                 // 0x867540
    // sub_8675D0 (package item in edi, group pushed; CShopApp::LoadStockPeriod): the same for
    // m_mapStockPeriod, but a NULL package item only asserts and returns.
    void AddStockPeriodItem(CPackageItem* pPackageItem);                   // 0x8675D0

    // Chunk 79 (former item mall placeholders SilkmallItem_*; the game server defines them
    // where their addresses lie):
    // sub_4119E0 (row in eax, group pushed; SR_GameServer\Game.cpp): the row, then per _RefShop
    // of the row a new shop application (slot 0, asserted when NULL and still pushed)
    // initialised with the group and the row (its slot 2).
    void Build(const RefShopGroup* pRef);                                   // 0x4119E0
    // sub_411A80 (group in eax; Game.cpp): slot 3 (LoadGoods) of every shop application.
    void LoadShopGoods();                                                   // 0x411A80
    // sub_5236F0 (__fastcall, group in edx, index pushed; GObjPC_StorageManipulator.cpp): the
    // shop application at the index, NULL beyond the vector.
    CShopApp* GetShopApp(BYTE byIndex);                                     // 0x5236F0
    // sub_867850 (group in eax, key pushed; CGObjNPCNPC::InitShop with 0x46C): a scrap item of
    // a package item of the shops matches the TypeID mask (the WORD at the key; a 0 field
    // matches all). A NULL tab vector asserts in the dialog and is read.
    BOOL HasGoodsOfKey(const DWORD* pdwKey);
    // sub_867660 (group in eax, RefItemID in ebx; CGObjNPCNPC::IsShopItem / LoadQuotations): the
    // item is in the goods of the shop applications (1 makes the sell price the normal one). A NULL
    // tab vector asserts in the dialog and is read.
    BOOL HasRefItem(DWORD dwRefItemID);

public:
    const RefShopGroup*                 m_pRef;                 // +04 the _RefShopGroup row
    std::vector<CShopApp*>              m_vecShopApp;           // +08
    // The package items with a stock quantity record (_ShopItemStockQuantity) / a stock
    // period row (_RefShopItemStockPeriod), by _RefPackageItem ID.
    std::map<DWORD, CPackageItem*>      m_mapStockQuantity;     // +18
    std::map<DWORD, CPackageItem*>      m_mapStockPeriod;       // +24
};

C_ASSERT(sizeof(CShopAppGroup) == 0x30);

// ---------------------------------------------------------------------------------------------
// CShopApp (vftable 0xB12C50, 6 slots, 0x10 bytes: CGShop adds no data, operator new(0x10) in
// CGShopAppGroup::CreateShopApp 0x616BE0). Constructor sub_866F80 (object in eax).

class CShopApp
{
public:
    // sub_866F80: the vftable, +08 and +04 cleared; +0C stays uninitialised.
    CShopApp();
    // Slot 0 is pure (__purecall): the package item of the shop (CGShop: a CGPackageItem).
    virtual CPackageItem* CreatePackageItem() = 0;                          // 0
    // CShopApp::dtor (0x866FB0; scalar deleting slot 1 0x866F90): the vftable, then the body
    // of slot 4 (folded tail): the goods list is emptied.
    virtual ~CShopApp();                                                    // 1
    // CShopApp::vf02 (0x866FC0): the group and the _RefShop row (each asserted when already
    // set, then overwritten); 1.
    virtual int Initialize(CShopAppGroup* pGroup, const RefShop* pRefShop); // 2
    // CShopApp::vf03 (0x867450): asserts without the _RefShop row, then BuildGoods; 1.
    virtual int LoadGoods();                                                // 3
    // CShopApp::vf04 (0x867470): the goods list is emptied (sub_867CE0: erase of the whole
    // range; the list object and its tab vectors stay). 1. See BUG(GS-2730).
    virtual int ReleaseGoods();                                             // 4
    // CShopApp::vf05 (0x867480, chunk 119; four arguments): the price of *pwCount of the
    // package item for every currency of its _RefPackageItem price into *pPrice
    // (CPackageItem::CalcPrice for gold, 0 for currency 4, sub_865DF0 otherwise); 1.
    virtual WORD CalcPrice(CPackageItem* pPackageItem, RefPrice* pPrice, WORD* pwCount,
                           void* pBuyer);                                   // 5

    // sub_867420 (shop in esi): asserts without the _RefShop row and without the data model,
    // then the goods list of the data model (CShopDataModel::GetGoods); 1.
    int BuildGoods();                                                       // 0x867420
    // sub_867000 (package item in ebx, shop pushed; CShopDataModel::GetGoods): asserts the
    // package item; the _ShopItemStockQuantity record of the group and the package item
    // (instance table 0x23, "WHERE RefShopGroupCodeName='%s' AND RefPackageItemCodeName='%s'
    // AND Service = 1", connection 1; the results of the format and of the select are not
    // tested). More than one record is asserted; the first becomes the package item's record
    // and the package item joins the group's stock quantity map.
    void LoadStockQuantity(CPackageItem* pPackageItem);                     // 0x867000
    // sub_867190 (__stdcall shop, package item; CShopDataModel::GetGoods): asserts (and
    // returns) without a package item; the first _RefShopItemStockPeriod row of the reference
    // data (+0x194) whose two code names are the group's and the package item's becomes the
    // package item's stock period, and the package item joins the group's stock period map.
    void LoadStockPeriod(CPackageItem* pPackageItem);                       // 0x867190

    // sub_616760 (shop in eax; SR_GameServerGPackageItem.cpp by the address): the number of
    // tabs of the goods list (ax).
    WORD GetTabCount() const;                                               // 0x616760
    // Obj::GetField_0x4_2 (0x866FF0, eax in and out).
    CShopAppGroup* GetGroup() const { return m_pGroup; }

public:
    CShopAppGroup*      m_pGroup;       // +04 set by Initialize
    const RefShop*      m_pRefShop;     // +08 set by Initialize
    // +0C: the goods list; the data model owns it (one list per _RefShop ID, shared by every
    // shop of the row).
    ShopGoods*          m_pGoods;       // +0C
};

C_ASSERT(sizeof(CShopApp) == 0x10);

// ---------------------------------------------------------------------------------------------
// CShopDataModel (RTTI CShopDataModel / CSingletonT<CShopDataModel>, vftable 0xB12C6C with the
// deleting destructor only, 0x10 bytes; the object 0xD23708, created by sub_8668C0 and
// destroyed by sub_8669B0 of chunks 82 / 119): the goods lists by _RefShop ID.

class CShopDataModel : public CSingletonT<CShopDataModel>
{
public:
    // Inlined in sub_8668C0: asserts that there is no model yet, then the vftable and the map.
    CShopDataModel();
    // sub_8669B0 (deleting vf00 0x866940): every package item (deleting slot 0 with 1), every
    // tab vector and every list are freed, then the map; g_pShopDataModel is cleared.
    virtual ~CShopDataModel();                                              // 0

    // sub_866BE0 (__stdcall model, shop): asserts the shop and its _RefShop row. The list of
    // the row's ID when there is one; otherwise a new list: per tab of the row (asserted
    // without tabs) a tab vector of the tab's goods slot count (asserted above 240, all NULL),
    // and per goods of the tab a new package item of the shop (slot 0) initialised with the
    // shop and the goods' _RefPackageItem row (asserted), then its stock quantity record and
    // its stock period; the goods' slot must be inside the vector and empty (both asserted;
    // the vector index throws outside). The list joins the map and is returned.
    // See BUG(GS-2730).
    ShopGoods* GetGoods(CShopApp* pShop);                                   // 0x866BE0

public:
    std::map<DWORD, ShopGoods*>     m_mapGoods;     // +04 by _RefShop ID
};

C_ASSERT(sizeof(CShopDataModel) == 0x10);

// 0xD6AA20 (the object 0xD23708).
#define g_pShopDataModel (CSingletonT<CShopDataModel>::ms_pInstance)
// 0xD23708: the static object (dynamic initializer sub_8668C0, chunk 119).
extern CShopDataModel g_ShopDataModel;
