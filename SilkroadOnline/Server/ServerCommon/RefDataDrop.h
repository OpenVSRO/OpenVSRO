#pragma once

#include <windows.h>

#include <list>
#include <map>
#include <string>
#include <vector>

// The drop tables of the reference data (part of ServerCommon\ReferenceData.cpp of the
// original): _RefDropGold, _RefDropOptLevelSel, the ten _RefDropClassSel_* tables,
// _RefDropItemAssign (the drop class tables), _RefDropItemGroup,
// _RefMonster_AssignedItemRndDrop and _RefCustomizingReservedItemDropForMonster.

class CReferenceData;
struct RefTableEntry;
struct RefObjCommon;
class CRefRow;
typedef RefObjCommon RefObjCommonRow;

// ---------------------------------------------------------------------------------------------
// Rows

// _RefDropGold row (12 bytes, RefDropGold::Read 0x4961e0; key: the level column).
struct RefDropGold
{
    DWORD            Prob;                       // +0  probability * 100, truncated
    DWORD            GoldMin;                    // +4
    DWORD            GoldMax;                    // +8
};

C_ASSERT(sizeof(RefDropGold) == 12);

// _RefDropOptLevelSel row (12 bytes, RefDropOptLevelSel::Read 0x4962b0; key: Level, which
// the reader increments).
struct RefDropOptLevelSel
{
    RefDropOptLevelSel()
        : Level(0), Prob(0), dw08(0)
    {
    }

    BYTE             Level;                      // +0  the column + 1
    DWORD            Prob;                       // +4  probability * 1000000, truncated
    DWORD            dw08;                       // +8

    // Former free functions (R4b, RefDropOptLevelSel placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    DWORD Read(CRefRow& row);                               // 0x4962B0
};

C_ASSERT(sizeof(RefDropOptLevelSel) == 12);

// _RefDropClassSel_* row (12 bytes, RefData_RecCtor_RefDropClassSel 0x4d3160 / RecDtor
// 0x4dcee0): cumulative probability * 1000000 -> class index, for the classes whose
// probability is above 0.000001.
typedef std::map<DWORD, DWORD> RefDropClassSel;

C_ASSERT(sizeof(RefDropClassSel) == (sizeof(void*) == 8 ? 16 : 12));

// The parsed _RefDropItemAssign row (16 bytes, RefDropItemAssign::Read 0x4964a0), kept as the
// value of a drop class entry.
struct RefDropItemAssign
{
    RefObjCommonRow* pItem;                      // +0
    DWORD            Weight;                     // +4  added to the entry's total
    DWORD            dw08;                       // +8
    DWORD            dw0C;                       // +C
};

C_ASSERT(sizeof(RefDropItemAssign) == (sizeof(void*) == 8 ? 24 : 16));

// DropClassEntry (28 bytes, ctor 0x51f0d0, copy 0x51bbd0, assignment 0x51ba50): the items of
// one class index. mapProb is keyed by the running total of the weights; mapItem lists the
// equipment by TypeID (pointers into mapProb).
struct RefDropClassEntry
{
    RefDropClassEntry()
        : dwCount(0)
    {
    }

    DWORD                                   dwCount;  // +0   total weight
    std::map<DWORD, RefDropItemAssign>      mapProb;  // +4
    std::map<DWORD, std::vector<RefDropItemAssign*> > mapItem; // +10

    // Former free functions (R4b, RefDropClassEntry placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    void AddItem(const RefDropItemAssign& assign);          // 0x51DE70

    // The game server's sub_72E140 (entry in eax; ServerCommon\RefItemDrop.cpp): the weighted
    // draw, rand() % dwCount, the first entry of mapProb with a running total not below it (the
    // last one when the draw is above every total). NULL without a total or entries.
    const RefDropItemAssign* PickItem() const;              // 0x72E140
    // The game server's sub_7242E0 (class index in eax, list in esi; RefItemDrop.cpp; the
    // alchemy material lists of CMakeStuff_ResolveEquip::CalcResult): PickItem of entry
    // nClass of the list; NULL for an index outside the list or an entry without items.
    static const RefDropItemAssign* PickFromList(const std::vector<RefDropClassEntry>& vecEntry,
                                                 int nClass);       // 0x7242E0
    // The game server's sub_72E040 (entry in eax, TypeID pushed; RefItemDrop.cpp): a random item
    // of the TypeID's list of mapItem, NULL for an unknown TypeID.
    const RefDropItemAssign* PickItemOfType(DWORD dwTypeID) const;          // 0x72E040
};

C_ASSERT(sizeof(RefDropClassEntry) == (sizeof(void*) == 8 ? 40 : 0x1C));

// _RefDropItemGroup row (44 bytes, RefDropItemGroup::InitMembers 0x514870).
struct RefDropItemGroupRow
{
    RefDropItemGroupRow()
        : ID(0), RefItemID(0), SelectRatio(0.0f), RefMagicGroupID(0)
    {
    }

    DWORD            ID;                         // +0   key of the group map
    std::string      CodeName;                   // +4
    DWORD            RefItemID;                  // +20
    float            SelectRatio;                // +24
    DWORD            RefMagicGroupID;            // +28
};

C_ASSERT(sizeof(RefDropItemGroupRow) == (sizeof(void*) == 8 ? 56 : 0x2C));

struct RefRentItem;

// The part of a _RefMonster_AssignedItemDrop row a monster keeps (48 bytes,
// RefMonsterAssignedItemDropEntry::Init 0x514b30 / DestroyMembers 0x514a30; the monster's
// vector at RefObjChar +0x288).
struct RefMonsterAssignedItemDropEntry
{
    RefMonsterAssignedItemDropEntry()
        : RefItemID(0), DropGroupType(0), OptLevel(0), DropAmountMin(0), DropAmountMax(0),
          DropRatio(0.0f), pRentItem(NULL)
    {
    }

    DWORD               RefItemID;               // +0
    BYTE                DropGroupType;           // +4
    BYTE                OptLevel;                // +5
    BYTE                DropAmountMin;           // +6
    BYTE                DropAmountMax;           // +7
    float               DropRatio;               // +8
    std::vector<WORD>   vecMagicOptID;           // +C   the non-zero RefMagicOptionID columns
    std::vector<DWORD>  vecMagicOptValue;        // +1C  their CustomValue columns
    RefRentItem*        pRentItem;               // +2C  NULL for "xxx"
};

C_ASSERT(sizeof(RefMonsterAssignedItemDropEntry) == (sizeof(void*) == 8 ? 72 : 0x30));

// _RefMonster_AssignedItemDrop row (52 bytes, InitMembers 0x514ab0).
struct RefMonsterAssignedItemDropRow
{
    RefMonsterAssignedItemDropRow()
        : RefMonsterID(0)
    {
    }

    DWORD                           RefMonsterID; // +0
    RefMonsterAssignedItemDropEntry Entry;        // +4
};

C_ASSERT(sizeof(RefMonsterAssignedItemDropRow) == (sizeof(void*) == 8 ? 80 : 0x34));

// The part of a _RefMonster_AssignedItemRndDrop row a monster keeps (48 bytes,
// RefMonsterAssignedItemRndDropEntry::Init 0x5149c0; the monster's vector at RefObjChar
// +0x298). Column names are not known.
struct RefMonsterAssignedItemRndDropEntry
{
    RefMonsterAssignedItemRndDropEntry()
        : ItemGroupID(0), b20(0), DropAmountMin(0), DropAmountMax(0), f24(0.0f)
    {
    }

    DWORD            ItemGroupID;                // +0
    std::string      str04;                      // +4
    BYTE             b20;                        // +20
    BYTE             DropAmountMin;              // +21
    BYTE             DropAmountMax;              // +22
    float            f24;                        // +24
    DWORD            dw28;                       // +28  not initialised
    DWORD            dw2C;                       // +2C  not initialised
};

C_ASSERT(sizeof(RefMonsterAssignedItemRndDropEntry) == (sizeof(void*) == 8 ? 56 : 0x30));

// _RefMonster_AssignedItemRndDrop row (52 bytes, InitMembers 0x514940).
struct RefMonsterAssignedItemRndDropRow
{
    RefMonsterAssignedItemRndDropRow()
        : MonsterID(0)
    {
    }

    DWORD                               MonsterID;  // +0
    RefMonsterAssignedItemRndDropEntry  Entry;      // +4
};

C_ASSERT(sizeof(RefMonsterAssignedItemRndDropRow) == (sizeof(void*) == 8 ? 64 : 0x34));

// The part of a _RefCustomizingReservedItemDropForMonster row a monster keeps (32 bytes; the
// monster's vectors by group at RefObjChar +0x2A8). Column names are not known.
struct RefCustomizingReservedItemDropEntry
{
    BYTE             b00;                        // +0   below 9
    DWORD            dw04;                       // +4   at most 4
    BYTE             GroupID;                    // +8   0..15
    DWORD            adw0C[5];                   // +C
};

C_ASSERT(sizeof(RefCustomizingReservedItemDropEntry) == 0x20);

// _RefCustomizingReservedItemDropForMonster row (36 bytes, zeroed by
// CRefInstanceGenerator::LoadCustomizingReservedItemDrop 0x4a57d0).
struct RefCustomizingReservedItemDropRow
{
    DWORD                               RefCommonID; // +0
    RefCustomizingReservedItemDropEntry Entry;       // +4
};

C_ASSERT(sizeof(RefCustomizingReservedItemDropRow) == 0x24);

enum
{
    REF_CUSTOMIZING_DROP_GROUP_COUNT = 16,      // the vectors of RefObjChar
};

// The drop vectors of a monster (RefObjChar +0x288 / +0x298 / +0x2A8).
typedef std::vector<RefMonsterAssignedItemDropEntry> RefObjAssignedDropVector;
typedef std::vector<RefMonsterAssignedItemRndDropEntry> RefObjRndDropVector;
typedef std::vector<RefCustomizingReservedItemDropEntry> RefObjCustomizingDropVector;

// ---------------------------------------------------------------------------------------------
// CRefDropData (the game server's drop draws of ServerCommon\RefItemDrop.cpp; the original
// names the class in its assert strings; the bodies take no object, so the members are static)

class CDBRecord;
class CDBTable;
class CInstanceItem;
struct RefObjChar;
class RefMagicOptTables;
// The magic option block of an item operation (0x78 bytes, a local of sub_4ED910): a mask of
// the set fields (GS36: bit 0 the variance, 1 the magic parameters, 2 the plus, 3 the data),
// then the values and the 12 magic parameters.
struct ITEM_OPTION_BLOCK
{
    DWORD       dwFlags;            // +00
    BYTE        byOptLevel;         // +04
    __int64     nVariance;          // +08
    DWORD       dwData;             // +10
    BYTE        byMagParamNum;      // +14
    __int64     anMagParam[12];     // +18
#ifdef SR_GAMESERVER
    // sub_4F8E90 (block in eax; sub_4ED910; SR_GameServer\GObjPCTokenMap.cpp): every field 0 (the
    // mask is set field by field and cleared at the end).
    void Reset();
#endif
};

C_ASSERT(FIELD_OFFSET(ITEM_OPTION_BLOCK, nVariance) == 0x08);

C_ASSERT(FIELD_OFFSET(ITEM_OPTION_BLOCK, dwData) == 0x10);

C_ASSERT(FIELD_OFFSET(ITEM_OPTION_BLOCK, byMagParamNum) == 0x14);

C_ASSERT(FIELD_OFFSET(ITEM_OPTION_BLOCK, anMagParam) == 0x18);

C_ASSERT(sizeof(ITEM_OPTION_BLOCK) == 0x78);

typedef std::list<CDBRecord*> CDBRecordList;    // as BSLib\DB\Database.h

class CRefDropData
{
public:
    // sub_7245C0 (monster in eax; tables, item table, kind, list, ratio pushed; the drop
    // generator of CGObjMob::CreateInventory): the list limit and the number of rounds by the
    // kind's low nibble (1: 9 / 2, 3: 250 for MOB_RM_ROC else 60 / 10, 4: 30 / 5, 5: 60 / 60,
    // 6: 20 / 4, 7: 30 / 8, 8: 60 / 10, else 8 / 1; the rounds from adw0C[1] of the monster's
    // customizing entry of group 11 or 12), then the customizing drops (or the unique drops of
    // kinds 3 and 8), the random group drops, the assigned drops, and rounds of eight draws:
    // gold, the class draws of the selectors 0, 2, 3, 6, 10, 4 / 5 and 8 / 9, until the list
    // limit.
    static void GenerateMonsterDrops(const RefObjChar* pMonster, RefMagicOptTables* pTables,
                                     CDBTable* pItemTable, BYTE byKind, CDBRecordList* pList,
                                     float fRatio);
    // sub_724E30 (__stdcall; lines 713 / 813 of RefItemDrop.cpp): for each entry of the monster's
    // random drop list (RefObjChar +0x298) whose ratio draw passes, DropAmountMin ..
    // DropAmountMax items of its _RefDropItemGroup (by SelectRatio; b20 1: each row once), the
    // equipment with white stats and the magic options of the row's RefMagicGroupID. A full list
    // logs and ends; an unknown group logs, asserts and ends.
    static void AddRndItemDrops(RefMagicOptTables* pTables, CDBTable* pItemTable,
                                const RefObjChar* pMonster, CDBRecordList* pList,
                                unsigned int nMax);
    // sub_724A00 (__stdcall; line 675 of RefItemDrop.cpp): for every entry of the monster's
    // assigned drop list (RefObjChar +0x288) with a RefItemID, DropAmountMin .. DropAmountMax
    // draws while the list holds fewer than nMax items; a draw ((g_nRandHigh << 15 |
    // g_nRandLow) % 1000000) not above DropRatio * 1000000 adds a new record of pItemTable
    // (RefItemID, Data 1, OptLevel, the magic options, the packed rent info) with cleared
    // dirty bits.
    static void AddAssignedItemDrop(RefMagicOptTables* pTables, CDBTable* pItemTable,
                                    const RefObjChar* pMonster, CDBRecordList* pList,
                                    unsigned int nMax);
    // sub_725600 (item table in eax, tables in ecx, level in ebx; country, out reference
    // pushed): an equipment item of class slot 0 for the level's band (m_mapLevelBand
    // lower_bound); *ppRef the drawn reference (NULL first). NULL without a draw, for an
    // accessory, or when InitItemOptions fails (the record is freed).
    static CInstanceItem* CreateEquipItem(CDBTable* pItemTable, RefMagicOptTables* pTables,
                                          DWORD dwLevel, int nCountry,
                                          const RefObjCommon** ppRef);
    // sub_725720 (record in esi, block pushed): the plus of new equipment (the block's when its
    // flag 4 is set, else 5 lowered by two rand() % 5 + 1 draws), the white stats and the magic
    // options. FALSE for no equipment, a bad slot / record (asserted) or a failed step.
    static BOOL InitItemOptions(CInstanceItem* pItem, const ITEM_OPTION_BLOCK* pBlock);
    // sub_725990 (__fastcall list, monster; tables, group, item table, kind pushed): the drops of
    // the monster's customizing entry of the group: 0 equipment with the group-0 options,
    // 6 reinforce recipes, 10 items of class selector 10, 14 return scrolls.
    static void AddCustomizingDrop(CDBRecordList* pList, const RefObjChar* pMonster,
                                   RefMagicOptTables* pTables, int nGroup, CDBTable* pItemTable,
                                   BYTE byKind);
    // sub_725FD0 (list in edi, monster in eax; tables, item table, kind, limit pushed):
    // AddCustomizingDrop of the 16 groups while the list is below nMax, when the monster has a
    // customizing entry of the kind.
    static void AddCustomizingDrops(CDBRecordList* pList, const RefObjChar* pMonster,
                                    RefMagicOptTables* pTables, CDBTable* pItemTable,
                                    BYTE byKind, unsigned int nMax);
    // sub_726020 (__fastcall item table, list; tables, monster pushed): the drops of a unique
    // (kinds 3 / 8 without customizing entries): equipment with MATTR_NOT_REPARABLE, more
    // equipment, reinforce recipes and return scrolls; the counts by Rarity 8 and the code
    // names MOB_RM_ROC, MOB_TK_BONELORD and MOB_TQ_WHITESNAKE.
    static void AddUniqueDrops(CDBTable* pItemTable, CDBRecordList* pList,
                               RefMagicOptTables* pTables, const RefObjChar* pMonster);
    // sub_726A70 (__stdcall): one item of class selector nSel (0 may become 1 by a 1 / 1000
    // draw) into pItem: up to nTries class draws (1, x9 for kind high nibble 1, x60 / x30 / x4
    // by the kind, or the customizing entries 12 / 1), the class slot's PickItem; equipment gets
    // its plus (PickDropOptLevel, at most m_adw00[ItemClass - 1]), white stats and magic options,
    // other items (3-3) the entry's dw0C as Data. 1 for an item, else 0.
    static int DrawClassItem(RefMagicOptTables* pTables, int nSel, BYTE byKind, DWORD dwLevel,
                             int nCountry, CInstanceItem* pItem, const RefObjChar* pMonster,
                             float fRatio);
    // sub_726900 (level in eax, monster in ecx; kind, tables, record pushed): the gold of a
    // drop (RefMagicOptTables::PickDropGold of the level, x1 / x9 by the kind's high nibble,
    // the rarity factors of the low nibble or the monster's customizing group 11 factor) into
    // the record: RefItemID the gold size (1 / 2 / 3 from 1000 / 10000 on, no dirty bit), Data
    // the amount. 0 when no gold is drawn, else 1.
    static int SetDropGold(const RefObjChar* pMonster, DWORD dwLevel, BYTE byKind,
                           RefMagicOptTables* pTables, CInstanceItem* pItem);
};

// ---------------------------------------------------------------------------------------------
// Builders (entries of the BuildFromTable switch, see ReferenceData.cpp)

// ---------------------------------------------------------------------------------------------
// The item creation helpers of RefItemDrop.cpp (SR_GameServer 0x7243E0 .. 0x72F410; only the game
// server links the file)

struct RefObjItem;

// 0xC82580 / 0xC82584: the two rand() values of the last (rand2 << 15 | rand1) % 1000000 draw
// (RefMagicOptGroupByName::PickLevelByProb; the same inlined draw in sub_724400, sub_724A00,
// sub_724E30 and CGameTriggerAction_MONSTER_LOAD_MONSTER::vf03 writes them too).
extern int g_nRandLow;      // 0xC82580

extern int g_nRandHigh;     // 0xC82584

// _AddMagicOptions (0x7276A0, __stdcall; callers sub_725720 and sub_726A70): rolls the magic
// options of pItem from the assign table of its reference item (g_aMagOptEachLevelTable of the
// Country, key TID3 | TID4 << 16), or takes them from pBlock when its flag 2 is set. MagParamNum
// is cleared first and set to the number added at the end. FALSE when the item gets no option
// (rand() % 101 > 30 for an item that is not equipment of Rarity 2 and has no given parameters,
// no assign entry, a given value out of range), TRUE otherwise.
BOOL __stdcall AddMagicOptions(const RefObjItem* pRefItem, CInstanceItem* pItem,
                               const ITEM_OPTION_BLOCK* pBlock);

// The item creation helpers of the drops.
struct RefObjItemRange;

// sub_725820 (__cdecl; sub_725990, sub_726020): the return scroll ITEM_ETC_SCROLL_RETURN_02 as a
// new item record (Data 1) at the end of the list.
void ItemDrop_AddReturnScroll(CDBTable* pTable, std::list<CDBRecord*>* pList);    // 0x725820
// sub_728EB0 (__thiscall block; sub_727590): 1 when the block gives no variance, else 0
// (asserted).
int ItemOptionBlock_CheckNoVariance(const ITEM_OPTION_BLOCK* pBlock);            // 0x728EB0
// sub_729280: the smallest of three rand() / 32767 draws (asserted above 1.0).
float ItemVariance_RandLow();                                                     // 0x729280
// sub_728ED0 (stat in al, range in esi): the part byStat / 31 of the range's width.
float ItemVariance_ScaleRange(BYTE byStat, const RefObjItemRange* pRange);       // 0x728ED0
// sub_728D50 (block in eax, record in esi; sub_727590): the block's variance or two random
// 5-bit stats, then Data 1. Returns 1.
int ItemVariance_InitTwoStats(const ITEM_OPTION_BLOCK* pBlock, CInstanceItem* pItem); // 0x728D50

// The white stats of a new item (chunk 97).
// sub_728470 (reference in eax; record, durability pushed): a durability that is not valid for
// the item asserts. The value clamped into the durability range (a range with its minimum above
// the maximum is logged "CLAMP() ==> ..." line 3592 and ends at the maximum) becomes Data; its
// stat (Data - min) / (max - min) * 31 is ORed into the variance bits 0 .. 4 of an armor, a
// weapon of TypeID 3-1-6 or a shield.
void ItemVariance_SetDurability(const RefObjItem* pRef, CInstanceItem* pItem,
                                DWORD dwDurability);                               // 0x728470
// sub_7286C0 / sub_7289E0 (block in eax, record in edi, reference pushed): the block's
// variance (bit 0; Data from its durability stat through SetDurability), the block's Data (bit
// 3, SetDurability), else six (armor, shield) / seven (weapon) random 5-bit stats
// (ItemVariance_RandLow * 31, all drawn first) and Data from the first one (not clamped). 1.
int ItemVariance_InitSixStats(const ITEM_OPTION_BLOCK* pBlock, CInstanceItem* pItem,
                              const RefObjItem* pRef);                              // 0x7286C0
int ItemVariance_InitSevenStats(const ITEM_OPTION_BLOCK* pBlock, CInstanceItem* pItem,
                                const RefObjItem* pRef);                            // 0x7289E0
// sub_727590 (block in eax, record in ecx, reference pushed): only equipment (TypeID 3-1): the
// variance 0, then by the type armor / weapon / shield / accessory (InitTwoStats) / 3-1-13-4
// (ItemOptionBlock_CheckNoVariance); another type asserts. 0 without a reference or for no
// equipment, else the callee's result.
int ItemVariance_Init(const ITEM_OPTION_BLOCK* pBlock, CInstanceItem* pItem,
                      const RefObjItem* pRef);                                      // 0x727590

// ---------------------------------------------------------------------------------------------
// Provided by the module that links RefItemDrop.cpp (the game server; the same declarations as
// its headers, so that the shared file includes none of them)

// SR_GameServer GObj.cpp: sub_488EB0 (TypeID 3-1 with TypeID3 2, 3, 1, 10, 11 or 9, the
// armors), sub_488F60 (TypeID 3-1-4 with TypeID4 1 or 2, the shields), sub_488FB0 (3-1-6).
BOOL TypeID_IsArmor(const WORD* pwTypeID);
BOOL TypeID_IsShield(const WORD* pwTypeID);
BOOL TypeID_Is3_1_6(const WORD* pwTypeID);

// SR_GameServer GameTime.cpp (0x41C0B0 as SR_ShardManager's, ShardData.cpp): 0 when the strings
// are equal ignoring case.
int Util_StrCmpNoCase(const char* psz1, const char* psz2);
