#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>

#include "ServerCommon/RefDataMisc.h"
#include "ServerCommon/ReferenceData.h"

// The object rows of the reference data (ServerCommon\ReferenceData.cpp of the original):
// _RefObjCommon with the derived parts of _RefObjItem / _RefObjChar / _RefObjStruct, the objects
// built in code (DUMMY_OBJECT, EVENT_DAEMON), the post-processing of slot 0xB, CRefCharGen
// (slot 0x37) and the skill tables (slots 4 and 5).

// ---------------------------------------------------------------------------------------------
// TypeID (WORD at RefObjCommon +0x80): bit 0 CashItem, bit 1 Bionic, bits 2-4 TID1, 5-6 TID2,
// 7-10 TID3, 11-15 TID4.

inline BOOL RefTypeID_Is(WORD w, int nBionic, int nTID1, int nTID2 = -1, int nTID3 = -1,
                         int nTID4 = -1)
{
    if (((w & 2) != 0) != (nBionic != 0))
        return FALSE;
    if ((w & 0x1C) != (nTID1 << 2))
        return FALSE;
    if (nTID2 >= 0 && (w & 0x60) != (nTID2 << 5))
        return FALSE;
    if (nTID3 >= 0 && (w & 0x780) != (nTID3 << 7))
        return FALSE;
    if (nTID4 >= 0 && (w & 0xF800) != (nTID4 << 11))
        return FALSE;
    return TRUE;
}

// The packing of the six TypeID columns (inlined in RefObjCommon::ReadAndCreate 0x4a2cf0 and
// RefObjCommon::vf01 0x48edc0).
inline WORD RefTypeID_Pack(BYTE btCash, BYTE btBionic, BYTE btTID1, BYTE btTID2, BYTE btTID3,
                           BYTE btTID4)
{
    return (WORD)(btCash & 1 | 2 * (btBionic & 1 | 2 * (btTID1 & 7 | 8 * ((btTID4 << 6)
        | btTID2 & 3 | (4 * (btTID3 & 0xF)) & 0x3F))));
}

BOOL RefObjTID_IsItemEtcType13(const WORD& wTypeID);           // 0x4a13c0  item 3/1/13
BOOL RefObj_IsAccessoryType(const WORD& wTypeID);              // 0x4eaa60  item 3/1/5 or 3/1/12
BOOL RefObj_IsSiegeGuard_TID4_1(const WORD& wTypeID);          // 0x4ebc10  char 1/2/4/1
BOOL RefObj_IsSiegeGuard_TID4_3(const WORD& wTypeID);          // 0x4ebb90  char 1/2/4/3
BOOL RefObj_IsSiegeGuard_TID4_4(const WORD& wTypeID);          // 0x4ebbd0  char 1/2/4/4
BOOL RefObj_IsGuildMercenary(const WORD& wTypeID);             // 0x4ebdd0  char 1/2/3/5

// ---------------------------------------------------------------------------------------------
// RefObjCommon (vftable 0x78c814, 0x198 bytes)

// One ReqLevelType / ReqLevel column pair.
struct RefObjReqLevel
{
    int              Type;                       // +0
    BYTE             Level;                      // +4
};

C_ASSERT(sizeof(RefObjReqLevel) == 8);

// The bits of RefObjCommon::Flags.
enum
{
    REFOBJ_CAN_TRADE = 0x1,
    REFOBJ_CAN_SELL = 0x2,
    REFOBJ_CAN_DROP = 0x10,                      // CanDrop bit 0 (bit 1 is 0x4000)
    REFOBJ_CAN_PICK = 0x20,
    REFOBJ_CAN_REPAIR = 0x40,
    REFOBJ_CAN_REVIVE = 0x80,
    REFOBJ_CAN_USE = 0x100,
    REFOBJ_CAN_THROW = 0x200,
    REFOBJ_CAN_BE_VEHICLE = 0x400,               // RefObjChar
    REFOBJ_CAN_CONTROL = 0x800,                  // RefObjChar
    REFOBJ_CAN_BORROW_80 = 0x1000,               // CanBorrow bit 7
    REFOBJ_CAN_BORROW_40 = 0x2000,               // CanBorrow bit 6
};

struct RefObjCommon
{
public:
    // RefObjCommon::ctor (0x519440, InitMembers 0x5194e0).
    RefObjCommon();
    // RefObjCommon::dtor (0x4a1a50, DestroyMembers 0x4a1b10; vf00 0x4a1af0 deletes).
    virtual ~RefObjCommon();

    // RefObjCommon::vf01 (0x48edc0): reads the _RefObjCommon row; the ID, 0 for a row out of
    // service. The derived classes read their own table after it.
    virtual int Read(CRefRow& row, int nReserved);

    // RefObjCommon::CopyFrom (0x4ebf60): the data part (+8 on); vptr and +4 are kept.
    void CopyFrom(const RefObjCommon& src);

    WORD GetTypeID() const
    {
        return TypeID;
    }

    DWORD            m_dw04;                     // +4    not initialised
    int              ID;                         // +8
    int              OrgObjID;                   // +C    IndexObjByLinkName
    std::string      CodeName128;                // +10
    std::string      ObjName128;                 // +2C
    std::string      OrgObjCodeName128;          // +48   "xxx" -> empty
    std::string      DescStrID128;               // +64   "xxx" -> empty
    WORD             TypeID;                     // +80
    float            DecayTime;                  // +84   seconds
    BYTE             Country;                    // +88
    BYTE             Rarity;                     // +89
    DWORD            Flags;                      // +8C   REFOBJ_*
    std::set<BYTE>   TeleportFlags;              // +90   by the teleport table (7, 8, 9)
    int              Price;                      // +9C
    int              CostBorrow;                 // +A0
    int              CostRepair;                 // +A4
    int              CostRevive;                 // +A8
    int              KeepingFee;                 // +AC
    int              SellPrice;                  // +B0
    RefObjReqLevel   ReqLevel[4];                // +B4
    int              MaxContain;                 // +D4
    RefRegionRow*    pRegion;                    // +D8   RegionID column
    WORD             Dir;                        // +DC
    WORD             OffsetX;                    // +DE
    WORD             OffsetY;                    // +E0
    WORD             OffsetZ;                    // +E2
    WORD             Speed1;                     // +E4
    WORD             Speed2;                     // +E6
    int              Scale;                      // +E8
    WORD             BCHeight;                   // +EC
    WORD             BCRadius;                   // +EE
    int              EventID;                    // +F0
    std::string      AssocFile[5];               // +F4   Obj, Drop, Icon, 1, 2
    int              GP;                         // +180  "GP:<n>" in AssocFile1_128
    int              Link;                       // +184
    DWORD            SpecialFlag1;               // +188  set by the special code lists
    DWORD            SpecialFlag2;               // +18C  set by the special code lists
    RefTeleportRow*  pTeleport;                  // +190  the teleport of the object (slot 0x12)
    DWORD            m_dw194;                    // +194

public:
    // Former free functions (R4b, RefObjCommon placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own. The static ones
    // take no RefObjCommon.
    // RefObjCommon::ReadAndCreate (0x4a2cf0): creates the object of the row's TypeID and reads it.
    static int ReadAndCreate(CReferenceData* pData, CDBRecord* pRecord); // 0x4A2CF0
};

C_ASSERT(FIELD_OFFSET(RefObjCommon, CodeName128) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(FIELD_OFFSET(RefObjCommon, TypeID) == (sizeof(void*) == 8 ? 152 : 0x80));
C_ASSERT(FIELD_OFFSET(RefObjCommon, TeleportFlags) == (sizeof(void*) == 8 ? 168 : 0x90));
C_ASSERT(FIELD_OFFSET(RefObjCommon, pTeleport) == (sizeof(void*) == 8 ? 456 : 0x190));
C_ASSERT(FIELD_OFFSET(RefObjCommon, ReqLevel) == (sizeof(void*) == 8 ? 208 : 0xB4));
C_ASSERT(FIELD_OFFSET(RefObjCommon, pRegion) == (sizeof(void*) == 8 ? 248 : 0xD8));
C_ASSERT(FIELD_OFFSET(RefObjCommon, AssocFile) == (sizeof(void*) == 8 ? 280 : 0xF4));
C_ASSERT(FIELD_OFFSET(RefObjCommon, GP) == (sizeof(void*) == 8 ? 440 : 0x180));
C_ASSERT(sizeof(RefObjCommon) == (sizeof(void*) == 8 ? 472 : 0x198));

// The objects built in code (vftables 0x78cde0 / 0x78cdec, no own members).
struct RefObjDummy : public RefObjCommon
{
};

struct RefObjEventDaemon : public RefObjCommon
{
};

// ---------------------------------------------------------------------------------------------
// RefObjItem (vftable 0x78c820, 0x540 bytes)

// A lower / upper bound column pair and its increment column (0 for the tables without one).
struct RefObjItemRange
{
    float            L;                          // +0
    float            U;                          // +4
    float            Inc;                        // +8
};

// The sDataStream objects of an item, by tag name (RefObjItemLinkTables::ctor 0x48ea10 / dtor
// 0x48ea80): target A, target P, and all of them (owned, RefObjItem_ClearDataStreams 0x655eb0).
// The tag objects are sDataStream (RefDataMisc.h).

struct RefObjItemLinkTables
{
    typedef std::map<std::string, sDataStream*> DataStreamMap;

    ~RefObjItemLinkTables();

    DataStreamMap    mapA;                       // +0
    DataStreamMap    mapP;                       // +C
    DataStreamMap    mapAll;                     // +18

    // Former free functions (R4b2, RefObjItemLinkTables placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // RefObjItem_ParseDataStreams (0x655fa0): the "[TAG:...],[TAG:...]" parameter of a 3/3/13/14
    // or 3/3/13/15 item into the link tables (tags UIU1 USU1 PSU1 UIL1 USL1 UQL1 BFI1 BCS1).
    void ParseDataStreams(const std::string& strDesc);      // 0x655FA0
};

C_ASSERT(sizeof(RefObjItemLinkTables) == (sizeof(void*) == 8 ? 48 : 0x24));

// The grade of an item reference (sub_6BF190, the game server): ItemClass / 3 rounded up, the
// extra byte, the kind (1 for Rarity 0 / 3, 2 for Rarity 2 / 6, not written otherwise) and the
// TypeID.
struct ITEM_GRADE_INFO
{
    BYTE    byGrade;        // +0
    BYTE    byExtra;        // +1
    BYTE    byKind;         // +2
    BYTE    pad3;           // +3
    WORD    wTypeID;        // +4
};

struct RefObjItem : public RefObjCommon
{
public:
    enum
    {
        PARAM_COUNT = 20,
    };

    // 0x5197e0.
    RefObjItem();
    // 0x48f9d0 (vf00 0x4a1c10).
    virtual ~RefObjItem();

    // RefObjItem::vf01 (0x48fa80): the common row, then the _RefObjItem row of Link.
    virtual int Read(CRefRow& row, int nReserved);

    // The game server's sub_6BF210 (this in eax, info pushed; defined in
    // SR_GameServer\Enchant_Reinforce.cpp): 1 when TID3 of the info equals one of the high three
    // bytes of Params[0] or Params[4] (a stone of the upper reinforcement), 0x5409 otherwise.
    WORD CheckGradeKind(const ITEM_GRADE_INFO* pInfo) const;
    // The game server's sub_6BF270 (info in edi, this in esi; the find_if predicate of
    // CReferenceData::FindGradeItem, defined in ServerCommon\RefInstanceGenerator.cpp):
    // CheckGradeKind is 1, the kind is the Rarity, the grade + 1 is the ItemClass and the extra
    // byte is the low byte of Params[7].
    bool IsGradeItemOf(const ITEM_GRADE_INFO* pInfo) const;
    // The game server's sub_6BF190 (this in edi, info in esi, extra pushed; defined in
    // ServerCommon\RefInstanceGenerator.cpp): the grade info of the item (ITEM_GRADE_INFO).
    // Returns pInfo.
    ITEM_GRADE_INFO* GetGradeInfo(ITEM_GRADE_INFO* pInfo, BYTE byExtra) const;

    int              MaxStack;                  // +198
    BYTE             ReqGender;                  // +19C
    int              ReqStr;                     // +1A0
    int              ReqInt;                     // +1A4
    BYTE             ItemClass;                  // +1A8
    int              SetID;                      // +1AC
    RefObjItemRange  Dur;                        // +1B0  no Inc column
    RefObjItemRange  PD;                         // +1BC
    RefObjItemRange  ER;                         // +1C8
    RefObjItemRange  PAR;                        // +1D4
    RefObjItemRange  BR;                         // +1E0  no Inc column
    RefObjItemRange  MD;                         // +1EC
    RefObjItemRange  MAR;                        // +1F8
    RefObjItemRange  PDStr;                      // +204  / 1000, no Inc column
    RefObjItemRange  MDInt;                      // +210  / 1000, no Inc column
    BYTE             Quivered;                   // +21C
    BYTE             Ammo_TID4[5];               // +21D
    BYTE             SpeedClass;                 // +222
    BYTE             TwoHanded;                  // +223
    WORD             Range;                      // +224
    RefObjItemRange  PAttackMin;                 // +228  no Inc column
    RefObjItemRange  PAttackMax;                 // +234
    RefObjItemRange  MAttackMin;                 // +240  no Inc column
    RefObjItemRange  MAttackMax;                 // +24C
    RefObjItemRange  PAStrMin;                   // +258  / 1000, no Inc column
    RefObjItemRange  PAStrMax;                   // +264  / 1000, no Inc column
    RefObjItemRange  MAIntMin;                   // +270  / 1000, no Inc column
    RefObjItemRange  MAIntMax;                   // +27C  / 1000, no Inc column
    RefObjItemRange  HR;                         // +288
    RefObjItemRange  CHR;                        // +294  no Inc column
    RefParam         Params[PARAM_COUNT];        // +2A0
    int              CoolTimeID;                 // +520  "cooltime" parameter
    int              CoolTime;                   // +524
    DWORD            m_dw528;                    // +528
    RefObjItemLinkTables* pLinkTables;           // +52C
    std::set<BYTE>   m_setSlot;                  // +530  FixedTermCosItem: 1, Params[1] values, 0xFF
    BYTE             MaxMagicOptCount;           // +53C
    BYTE             ChildItemCount;             // +53D

public:
    // Former free functions (R4b2, RefObjItem placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own. The static ones
    // take no RefObjItem.
    void BindSkill(const char* pszNotSet, const char* pszUnknown); // 0x48FA80
    // RefObjItem::RegisterSpecialItem (0x4a1210): the item ids of quest / event items go into the
    // set.
    // 0x4A1210
    static void RegisterSpecialItem(const WORD& wTypeID, stdext::hash_set<int>& setID, int nID,
                                    const std::string& strCodeName);
    // RefObjItem::IsWithinMaxStack (0x51ac70).
    BOOL IsWithinMaxStack(WORD wCount) const;               // 0x51AC70
    // RefObjItem::IsValidDurabilityOrStack (0x51adc0): stack for ETC items, durability for
    // equipment, 0 for everything else.
    BOOL IsValidDurabilityOrStack(DWORD dwValue) const;     // 0x51ADC0
    // RefObjItem::GetDurabilityRange (0x51ae20): accessories 1..1, TypeID 3/1/13/4 0..0, other
    // equipment the Dur bounds (truncated); 0..0 for a non-equipment object.
    void GetDurabilityRange(int& nMin, int& nMax) const;    // 0x51AE20
    // RefObjItem::IsValidDurability (0x51aef0).
    BOOL IsValidDurability(DWORD dwValue) const;            // 0x51AEF0
    BOOL ReadCoolTime(const std::string& strDesc, const RefParam& param); // rewrite helper
    void ReadFixedTermSlots();                              // rewrite helper
};

C_ASSERT(FIELD_OFFSET(RefObjItem, MaxStack) == (sizeof(void*) == 8 ? 472 : 0x198));
C_ASSERT(FIELD_OFFSET(RefObjItem, Dur) == (sizeof(void*) == 8 ? 496 : 0x1B0));
C_ASSERT(FIELD_OFFSET(RefObjItem, Quivered) == (sizeof(void*) == 8 ? 604 : 0x21C));
C_ASSERT(FIELD_OFFSET(RefObjItem, PAttackMin) == (sizeof(void*) == 8 ? 616 : 0x228));
C_ASSERT(FIELD_OFFSET(RefObjItem, Params) == (sizeof(void*) == 8 ? 736 : 0x2A0));
C_ASSERT(FIELD_OFFSET(RefObjItem, CoolTimeID) == (sizeof(void*) == 8 ? 1536 : 0x520));
C_ASSERT(FIELD_OFFSET(RefObjItem, pLinkTables) == (sizeof(void*) == 8 ? 1552 : 0x52C));
C_ASSERT(FIELD_OFFSET(RefObjItem, MaxMagicOptCount) == (sizeof(void*) == 8 ? 1576 : 0x53C));
C_ASSERT(sizeof(RefObjItem) == (sizeof(void*) == 8 ? 1584 : 0x540));

// RefObj_IsEquipItem (0x51ac90): asserts a NULL object and returns FALSE.
BOOL RefObj_IsEquipItem(const RefObjCommon* pObj);
// RefObj_IsEquipOfCountry (0x4eaa20, the name of the analysis): equipment of this Rarity (+0x89,
// not Country); CRefInstanceGenerator::BuildEventItemList asks for 0 and 2.
BOOL RefObj_IsEquipOfCountry(const RefObjCommon* pObj, BYTE btRarity);
// RefObj_IsValidSlotForItem (0x51ada0): equipment below slot 12, anything else slot 0.
BOOL RefObj_IsValidSlotForItem(const RefObjCommon* pObj, BYTE btSlot);

// ---------------------------------------------------------------------------------------------
// RefObjChar (vftable 0x78cdd4, 0x408 bytes)

// One Except_N column (8 bytes, the second DWORD is not read).
struct RefObjCharExcept
{
    int              Value;                      // +0
    DWORD            m_dw04;                     // +4
};

struct RefObjChar : public RefObjCommon
{
public:
    // 0x4a3040.
    RefObjChar();
    // 0x4a3110.
    virtual ~RefObjChar();

    // RefObjChar::vf01 (0x4915f0): the common row, then the _RefObjChar row of Link.
    virtual int Read(CRefRow& row, int nReserved);

    // The game server's customizing drop lookups (ServerCommon\RefItemDrop.cpp): sub_72DF10 /
    // sub_72DF90 (group in eax, object in ecx, kind pushed) the entry of the group whose b00 is
    // the low nibble of the kind (NULL / FALSE without one); sub_72DEE0 (object in ebx, kind
    // pushed) any of the 16 groups has one.
    const RefCustomizingReservedItemDropEntry* FindCustomizingDrop(int nGroup,
                                                                   BYTE byKind) const; // 0x72DF10
    BOOL HasCustomizingDrop(int nGroup, BYTE byKind) const;                 // 0x72DF90
    BOOL HasAnyCustomizingDrop(BYTE byKind) const;                          // 0x72DEE0

    BYTE             Lvl;                        // +198
    BYTE             CharGender;                 // +199
    int              MaxHP;                      // +19C
    int              MaxMP;                      // +1A0
    int              Resist[32];                 // +1A4
    BYTE             InventorySize;              // +224
    WORD             CanStore;                   // +226  CanStore_TID1..4 bit fields
    BYTE             DamagePortion;              // +228
    WORD             MaxPassenger;               // +22A
    int              AssocTactics;               // +22C
    int              PD;                         // +230
    int              MD;                         // +234
    int              PAR;                        // +238
    int              MAR;                        // +23C
    int              ER;                         // +240
    int              BR;                         // +244
    int              HR;                         // +248
    int              CHR;                        // +24C
    int              ExpToGive;                  // +250
    int              CreepType;                  // +254
    BYTE             Knockdown;                  // +258
    int              KO_RecoverTime;             // +25C  3000 when 0 and Knockdown is set
    int              DefaultSkill[10];           // +260
    // The drop lists of a monster, filled by the drop tables (element types of RefDataDrop.h:
    // RefMonsterAssignedItemDropEntry, RefMonsterAssignedItemRndDropEntry,
    // RefCustomizingReservedItemDropEntry).
    RefObjAssignedDropVector m_vecAssignedItemDrop;              // +288  slot 0x56
    RefObjRndDropVector m_vecAssignedItemRndDrop;                // +298  slot 0x36
    // +2A8  slot 0x57, by group
    RefObjCustomizingDropVector m_avecCustomizingReservedItemDrop[REF_CUSTOMIZING_DROP_GROUP_COUNT];
    RefObjCharExcept Except[10];                 // +3A8
    float            DecreaseHGPPerSec;          // +3F8
    int              m_n3FC;                     // +3FC  the last column
    BOOL             HasDefaultSkill;            // +400
    DWORD            m_dw404;                    // +404
};

C_ASSERT(FIELD_OFFSET(RefObjChar, Lvl) == (sizeof(void*) == 8 ? 472 : 0x198));
C_ASSERT(FIELD_OFFSET(RefObjChar, InventorySize) == (sizeof(void*) == 8 ? 612 : 0x224));
C_ASSERT(FIELD_OFFSET(RefObjChar, ExpToGive) == (sizeof(void*) == 8 ? 656 : 0x250));
C_ASSERT(FIELD_OFFSET(RefObjChar, m_vecAssignedItemDrop) == (sizeof(void*) == 8 ? 712 : 0x288));
C_ASSERT(FIELD_OFFSET(RefObjChar, m_vecAssignedItemRndDrop) == (sizeof(void*) == 8 ? 736 : 0x298));
C_ASSERT(FIELD_OFFSET(RefObjChar, DefaultSkill) == (sizeof(void*) == 8 ? 672 : 0x260));
C_ASSERT(FIELD_OFFSET(RefObjChar, m_avecCustomizingReservedItemDrop) == (sizeof(void*) == 8 ? 760 : 0x2A8));
C_ASSERT(FIELD_OFFSET(RefObjChar, Except) == (sizeof(void*) == 8 ? 1144 : 0x3A8));
C_ASSERT(FIELD_OFFSET(RefObjChar, HasDefaultSkill) == (sizeof(void*) == 8 ? 1232 : 0x400));
C_ASSERT(sizeof(RefObjChar) == (sizeof(void*) == 8 ? 1240 : 0x408));

// ---------------------------------------------------------------------------------------------
// RefObjStruct (vftable 0x78d278, 0x198 bytes)

struct RefObjStruct : public RefObjCommon
{
public:
    // RefObjStruct::vf01 (0x493020): the common row, then the _RefObjStruct row of Link; the
    // object is added to its region's list.
    virtual int Read(CRefRow& row, int nReserved);
};

C_ASSERT(sizeof(RefObjStruct) == (sizeof(void*) == 8 ? 472 : 0x198));

void RefObj_AddUniqueLinkedID(RefRegionRow* pRegion, RefObjCommon* pObj);

// ---------------------------------------------------------------------------------------------
// Slot 0xB and its post-processing

// CReferenceData::CreateDummyObj (0x4ec330) / CreateEventDaemonObj (0x4ebef0): the object of
// id -1 / -2 copied from the template.
void RefData_CreateDummyObj(const RefObjCommon* pTemplate, RefObjCommon* pObj);
void RefData_CreateEventDaemonObj(const RefObjCommon* pTemplate, RefObjCommon* pObj);

// CReferenceData::RegisterSiegeGuarderRef (0x4eab10) / RegisterMercenaryRef (0x4ebc50): the
// object into the 140 level slots of its code name; FALSE when the slot is taken.
BOOL RefData_RegisterByLevel(CReferenceData::RefObjByLevelHashMap& hash,
                             const std::string& strCodeName, RefObjCommon* pObj);
BOOL RefData_RegisterSiegeGuarderRef(CReferenceData::RefObjByLevelHashMap& hash,
                                     const std::string& strCodeName, RefObjCommon* pObj);
BOOL RefData_RegisterMercenaryRef(const std::string& strCodeName,
                                  CReferenceData::RefObjByLevelHashMap& hash, RefObjCommon* pObj);

// ---------------------------------------------------------------------------------------------
// CRefCharGen (slot 0x37)

void CRefCharGen_AddItemByRace(BYTE btGender, CRefCharGenRace& race, int nRefObjID);
void CRefCharGen_AddItemToRaceList(CRefCharGenGender& gender, int nRefObjID);

// ---------------------------------------------------------------------------------------------
// Skill tables (slots 4 and 5)

// RefData_AddRowRefSkillMastery (0x4d29f0): the copy of the record, its ID.
int RefRec_Read(const CRefSkillMastery& rec, RefSkillMasteryData& r);
// RefSkill_LoadRow_4971B0 + RefSkill::CopyFrom (0x4971d0): 0 for a skill out of service.
int RefRec_Read(const CRefSkill& rec, RefSkill& r);
