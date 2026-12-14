#pragma once

#include <string>
#include <map>
#include <vector>

#include "BSLib/DB/Database.h"
#include "ServerCommon/TableKeeper.h"
#include "BSLib/SingletonT.h"

// The shard database object of SR_ShardManager (ServerCommon\ShardDB.cpp of the original; the
// static object 0x89BCB0, g_pShardDB = dword_8A8948, 0x64 bytes).
//
// CShardManager::vf11 connects it with the shard and the log database connection strings of the
// shard record (from the configuration at run time), registers the reference tables (read once
// into the reference data and dropped again) and the instance and log tables, which stay open:
// the code indexes the instance table vector at +0x18 by slot (GetTable) and the log table vector
// at +0x30 (GetLogTable). The names of the slots are the record classes of RegisterInstanceTables
// in ShardDB.cpp.
class CShardDB : public CSingletonT<CShardDB>
{
public:
    // The dynamic initializer of the static object (CShardDB::StaticInit 0x5261c0): asserts that
    // there is no other object, sets g_pShardDB and fills the SQL keyword list.
    CShardDB();
    // 0x5272c0 (slot 0, 0x5272a0): clears g_pShardDB.
    virtual ~CShardDB();                                                    // 0

    // 0x5275e0: the ODBC environment (default connection: the shard database), then a pool of
    // 8 connections to the shard database and one of 7 to the log database. Empty strings assert
    // (dialog). The mode becomes SHARDDB_CONNECT_MODE (1; 2 in the game server, SR_GameServer
    // 0x731540); TRUE when both pools are open, FALSE without environment.
    BOOL Connect(const char* pszConString, const char* pszLogConString);
    // 0x527690: destroys both pools and every other one.
    void Disconnect();

    // 0x5276d0: registers the _Ref tables in a local keeper (124 slots; the table list depends
    // on the mode, other modes assert), reads them and builds the reference data from the rows.
    // The rows and tables are dropped afterwards. FALSE when the keeper cannot be set up, a
    // selected table cannot be registered or read, or the build fails.
    BOOL RegisterRefTables();
    // 0x52ea90: the instance tables (57 slots) and, in mode 1, the log tables (7 slots). FALSE
    // on keeper setup or table registration failure.
    BOOL RegisterInstanceTables();

    // 0x527390: 1 when the lower-cased text contains a quote ("quotation"), a double quote ("dbl
    // quotation") or one of the keywords (the keyword) - written to strFound - otherwise 0.
    // See SM-083.
    int CheckSqlInjection(const std::string& str, std::string& strFound);

    // +0x08 / +0x0C (CShardDB::GetLogSession: the character log of DB_AddLogChar).
    CDBSessionMgr* GetSession()
    {
        return m_pSession;
    }
    CDBSessionMgr* GetLogSession()
    {
        return m_pLogSession;
    }

    // +0x18: the instance tables by slot (the callers check the size themselves).
    std::vector<CDBTable*>& GetInstanceTables()
    {
        return m_InstanceTables.m_vecTables;
    }
    // CDBConnPool_GetConnAt (0x4013d0, often inlined): instance table nIndex; asserts and
    // returns NULL when the vector is shorter.
    CDBTable* GetTable(unsigned int nIndex)
    {
        return m_InstanceTables.GetTable(nIndex);
    }
    // CDBManager_GetSessionByIndex (0x46fd00): log table nIndex, the same way.
    CDBTable* GetLogTable(unsigned int nIndex)
    {
        return m_LogTables.GetTable(nIndex);
    }

public:
    // 0 until Connect sets SHARDDB_CONNECT_MODE (nothing else writes it): 1 in the shard
    // manager, 2 in the game server. RegisterRefTables also knows mode 2 (all _Ref tables),
    // RegisterInstanceTables modes 2 and 3; see ShardDB.cpp.
    int                         m_nMode;            // +04
    CDBSessionMgr*              m_pSession;         // +08 shard database
    CDBSessionMgr*              m_pLogSession;      // +0C log database
    CTableKeeper                m_InstanceTables;   // +10
    CTableKeeper                m_LogTables;        // +28
    std::vector<std::string>    m_vecSqlKeywords;   // +40 CheckSqlInjection
    std::vector<std::string>    m_vec50;            // +50 not used
    DWORD                       m_dw60;             // +60 not used

public:
    // Former free functions (R4b, CShardDB placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
};

C_ASSERT(sizeof(std::vector<std::string>) == (sizeof(void*) == 8 ? 24 : 16));
C_ASSERT(FIELD_OFFSET(CShardDB, m_InstanceTables) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(FIELD_OFFSET(CShardDB, m_LogTables) == (sizeof(void*) == 8 ? 72 : 0x28));
C_ASSERT(FIELD_OFFSET(CShardDB, m_vecSqlKeywords) == (sizeof(void*) == 8 ? 112 : 0x40));
C_ASSERT(FIELD_OFFSET(CShardDB, m_dw60) == (sizeof(void*) == 8 ? 160 : 0x60));
C_ASSERT(sizeof(CShardDB) == (sizeof(void*) == 8 ? 168 : 0x64));

// dword_8A8948.
#define g_pShardDB (CSingletonT<CShardDB>::ms_pInstance)

// GetSingleton_CShardDB (0x401c10): asserts when there is no object.
CShardDB* GetSingleton_CShardDB();

// CDBManager_GetSessionByIndex (0x46fd00, called by AQ_LogSelector and inlined in AQ_ScheduleLog,
// AQ_ServerEventLog and AQ_SiegeLogSelector): g_pShardDB->GetLogTable(nIndex), the log table
// keeper at +0x28 (vector at +0x30). The callers assert g_pShardDB first.
CDBTable* ShardDB_GetLogTable(int nIndex);

// ---------------------------------------------------------------------------------------------
// CPackageItem (vftable 0xB12B90, 4 slots, 0x2C bytes; ServerCommon\ShardDB.cpp range): a
// package item of a shop: its _RefPackageItem row, the shop that owns it, and the instance
// records its scrap items are built from (sub_865910, chunk 82). The game server derives
// CGPackageItem (SR_GameServer\GPackageItem.h) and keeps the item objects.

class CInstanceItem;
struct RefPackageItem;
struct RefRentItem;
struct RefShopItemStockPeriod;
class CShopApp;
class CInstanceShopItemStockQuantity;

class CPackageItem
{
public:
    // sub_865670 (__stdcall): the vftable, an empty record list and map; the reference, the
    // owner, +18 and +1C cleared.
    CPackageItem();
    // CPackageItem::dtor (0x865760; slot 0 0x8656F0): Clear (called directly), the map and the
    // list.
    virtual ~CPackageItem();                                                // 0
    // CPackageItem::vf01 (0x865D30): stores the owner (+08) and the reference (+04), then
    // builds the records (BuildRecords). 1.
    virtual int Initialize(CShopApp* pOwner, const RefPackageItem* pRef);   // 1
    // CPackageItem::vf02 (0x8657E0): the item records back to instance table 4, the stock
    // quantity record (+18) back to table 0x23 (both tables asserted to exist); +18 and +1C
    // cleared.
    virtual void Clear();                                                   // 2
    // CPackageItem::vf03 (0x865E60, chunk 119): the gold price (currency 0) of *pwCount items
    // (CalcCurrencyPrice). pBuyer is the buying player (the game server passes a CGObjPC*; the
    // base ignores it). ax: 1.
    virtual WORD CalcPrice(__int64* pnPrice, WORD* pwCount, void* pBuyer);  // 3

    // sub_865DF0 (currency in eax, package item in edi, price / count pushed; chunk 119):
    // asserts a reference without scrap items, a currency >= 16 (twice) and a currency that is
    // not in the reference's price mask, then *pnPrice = GetCurrencyCost; ax: 1.
    WORD CalcCurrencyPrice(int nCurrency, __int64* pnPrice, WORD wCount);   // 0x865DF0
    // sub_865D90 (count in ax, currency in esi, package item pushed; chunk 119): the
    // reference's cost of the currency times the count (sign-extended: movsx); a product of
    // 0x7FFFFFFFFFFFFFFF is asserted (and returned).
    __int64 GetCurrencyCost(int nCurrency, WORD wCount) const;              // 0x865D90

    // sub_865E80 (package item in eax, RefItemID pushed; CGShop::BuyItem): the rent row of the
    // scrap item's RefItemID (m_mapRentItem), NULL for an empty map or an unknown ID.
    const RefRentItem* FindRentItem(DWORD dwRefItemID);                     // 0x865E80
    // sub_865910 (__thiscall; Initialize): per scrap item of the reference (m_pRef asserted) a
    // new record of instance table 4 (_Items; InitData) takes the scrap item's RefItemID,
    // OptLevel, Variance, Data, MagParamNum and the first MagParamNum MagParams through the
    // column setters (an ID64 is cleared), resolves its reference object (slot 9) and loses its
    // dirty bits; it must pass CheckPetSummonScroll (else the build stops, asserted) and joins
    // m_listRecord. A rent code (the scrap item's first parameter description, not "xxx" and
    // not empty) with a _RefRentItem row puts the row into m_mapRentItem by the RefItemID.
    void BuildRecords();                                                    // 0x865910
    // sub_8658B0 (record in esi; BuildRecords): FALSE (asserted, message box "can't assign
    // overlap count greater than 1 to pet summon scroll ! [cur overlap count: %d]") for an item
    // of TypeID 3-2 without the bionic bit whose Data is not 0; TRUE otherwise. The reference
    // object is asserted, then read.
    static BOOL CheckPetSummonScroll(CInstanceItem* pItem);                 // 0x8658B0

#ifdef SR_GAMESERVER
    // The game server's helpers of a package item as the goods of a storage update (the
    // update's m_dwPackageOrder).
    // The stock quantity record (+18; CShopApp::LoadStockQuantity), NULL without one
    // (GPackageItem.cpp).
    CInstanceShopItemStockQuantity* GetStockRecord() const;
    // sub_4DE0F0 (goods in eax; sub_4E73D0, sub_617A50; GObjPC.cpp): the reference has exactly
    // one scrap item.
    BOOL IsSingleScrap() const;
    bool HasValidScraps() const;
    // sub_4DE120 (quantity in cx, stock in esi; sub_4E73D0, sub_6186D0, sub_865D50;
    // GObjPC.cpp): the stock quantity of the record +18 (asserted without the update flag of
    // the table), then its dirty bits cleared; nothing without a record.
    void SetStockQuantity(short nQuantity);
    // sub_865D50 (stock in eax, count in dl; the silkmall packet 0x3167; GObjPC.cpp): the stock
    // quantity less the count, 0 when it does not reach above the count.
    void ReduceStockQuantity(BYTE byCount);
    // sub_4DE170 (count in ax, goods in esi; sub_4E73D0, sub_617A50, sub_6186D0, sub_618FE0;
    // GObjPC.cpp): 1 for a single scrap of an item 3-3 (bit 1 clear) without data, else the
    // count clamped to 1 .. 5.
    BYTE ClampBuyCount(short nCount) const;
    // sub_459DB0 (order in eax; AsyncQuery_Storage.cpp): the ID of the shop group of the stock
    // record (its RefShopGroupCodeName and the reference's country; the record and the group
    // are asserted).
    WORD GetStockShopGroupID() const;
    // sub_459E00 (order in esi; AsyncQuery_Storage.cpp): the reference's ID (the reference is
    // asserted).
    DWORD GetRefID() const;
#endif

public:
    const RefPackageItem*       m_pRef;         // +04 the _RefPackageItem row
    // +08: the shop (CGShop in the game server); its group's +30 is the NPC whose world the
    // items are created in (CGShop::GetNPC).
    CShopApp*                   m_pOwner;       // +08
    CDBRecordList               m_listRecord;   // +0C the instance records of the scrap items
    // +18: the _ShopItemStockQuantity record (CInstanceShopItemStockQuantity,
    // CShopApp::LoadStockQuantity), NULL without one; back to table slot 0x23 by Clear.
    CDBRecord*                  m_pRecord18;    // +18
    // +1C: the _RefShopItemStockPeriod row (CShopApp::LoadStockPeriod), NULL without one.
    const RefShopItemStockPeriod* m_pStockPeriod; // +1C
    // +20: the rent rows of the scrap items by RefItemID (filled by sub_865910, chunk 82).
    std::map<DWORD, const RefRentItem*> m_mapRentItem; // +20
};

C_ASSERT(FIELD_OFFSET(CPackageItem, m_listRecord) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(FIELD_OFFSET(CPackageItem, m_pRecord18) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CPackageItem, m_pStockPeriod) == (sizeof(void*) == 8 ? 48 : 0x1C));
C_ASSERT(FIELD_OFFSET(CPackageItem, m_mapRentItem) == (sizeof(void*) == 8 ? 56 : 0x20));
C_ASSERT(sizeof(CPackageItem) == (sizeof(void*) == 8 ? 72 : 0x2C));
