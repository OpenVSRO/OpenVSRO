#pragma once

#include <string.h>

#include <map>
#include <list>
#include <string>

#include "BSLib/DB/Database.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/RecordT.h"

// Instance record classes of SR_ShardManager (ServerCommon; CShardDB::RegisterInstanceTables opens
// one CDBTable per class, CTableKeeper::RegisterTable_<T> gives it a CCustomAllocator<T, ...>).
//
// Every record has the parts of SR_RECORD_PARTS (RecordT.h) and its table columns. The table
// description declares each column with its name and member offset in its field group (0: key,
// 1: read only, 2..63: update groups, one dirty bit each); m_nDataOffset is 24, or 32 after the
// CInstanceObj part. The comment before each record lists the original constructor, destructor,
// slot 2 / 3 and table description (StaticInit_TableInfo) addresses.
//
// The columns are changed through setters (inlined everywhere in the original): a new value is
// only stored when it differs; a table without DBTABLE_UPDATE asserts and keeps the old value;
// a column of an update group marks its dirty bit. InitData (slot 5) resets the columns the
// original resets, in its order.

// The parsed _RefObjCommon row of the reference data (RefDataObj.h). The instance records keep a
// pointer to it and read a few of its members (InstanceRecords.cpp).
class CMsg;
struct RefObjCommon;
struct RefRentItem;
struct Vector3;
typedef RefObjCommon RefObjCommonRow;

// RefData_HashFindAt108 (0x42e280) on the CReferenceData singleton (0x8a8944, asserted when not
// created): the object row of an object id, NULL when there is none. Defined by the reference
// data (SM_ref).
RefObjCommonRow* ReferenceData_FindRefObj(int nRefObjID);

// sub_862DF0 (ServerCommon\ShardDB.cpp; a in eax, b in ecx): year .. second of the two
// timestamps differ (the fraction is not compared).
BOOL InstanceRecord_TimeDiffers(const TIMESTAMP_STRUCT* pA, const TIMESTAMP_STRUCT* pB);

// Sets year .. second of a timestamp (the fraction is kept).
inline void InstanceRecord_SetDate(TIMESTAMP_STRUCT& ts, int nYear, int nMonth, int nDay)
{
    ts.year = (SQLSMALLINT)nYear;
    ts.month = (SQLUSMALLINT)nMonth;
    ts.day = (SQLUSMALLINT)nDay;
    ts.hour = 0;
    ts.minute = 0;
    ts.second = 0;
}

#define SR_SET_COLUMN(member, value, group)                                                    \
    DBRecord_SetColumn(this, s_TableInfo, member, value, group)
#define SR_COPY_COLUMN(pDest, member, group)                                                   \
    DBRecord_SetColumn(pDest, s_TableInfo, (pDest)->member, member, group)

// 0x4a1f10: TypeID 1-2-3-3 (character, NPC, COS, TypeID4 3).
inline BOOL InstanceRecord_IsCOSTypeID4_3(WORD wTypeID)
{
    return (wTypeID & 2) != 0 && (wTypeID & 0x1C) == 4 && (wTypeID & 0x60) == 0x40 &&
           (wTypeID & 0x780) == 0x180 && (wTypeID & 0xF800) == 0x1800;
}

// 0x61b690: TypeID 1-2-3-3 or 1-2-3-4.
inline BOOL InstanceRecord_IsCOSTypeID4_3or4(WORD wTypeID)
{
    if ((wTypeID & 2) == 0 || (wTypeID & 0x1C) != 4 || (wTypeID & 0x60) != 0x40 ||
        (wTypeID & 0x780) != 0x180)
    {
        return FALSE;
    }
    WORD wTypeID4 = (WORD)(wTypeID >> 11);
    return wTypeID4 == 3 || wTypeID4 == 4;
}

// =============================================================================================
// Base classes

// Base of the object records (character, item, structure): the reference object row and the slots
// 9 / 10. RTC 0x7815c4, ctor 0x520ad0, dtor 0x520b80 (slot 1 0x520b60).
class CInstanceObj : public CDBRecord
{
    BS_DECLARE_RUNTIME_CLASS(CInstanceObj)

public:
    CInstanceObj();
    virtual ~CInstanceObj();

    // 0x520b40 / 0x520b50: the base has no table.
    virtual const char* GetTableName();                                     // 2
    virtual CDBTableInfo* GetTableInfo();                                   // 3
    // 0x520b30
    virtual void InitData();                                                // 5
    // Looks the reference object up (asserts that it is not set yet).
    virtual void ResolveRefObj() = 0;                                       // 9
    // Writes the object to a stream; nMode selects the packet layout.
    virtual void Write(CByteStream* pStream, int nMode) = 0;               // 10

public:
    RefObjCommonRow*    m_pRefObj;      // +18
    DWORD               m_dw1C;         // +1C

public:
    // Former free functions (R4b, CInstanceObj placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    DWORD GetRefObjID();                                    // 0x489470

public:
    // Former free functions (R4b2, CInstanceObj placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    WORD GetTypeID() const;                                 // rewrite helper
};

C_ASSERT(FIELD_OFFSET(CInstanceObj, m_pRefObj) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(sizeof(CInstanceObj) == (sizeof(void*) == 8 ? 56 : 0x20));

// Base of the character records (PC, COS, siege fortress objects). RTC 0x7815d8, ctor 0x520bd0,
// dtor 0x520c30 (slot 1 0x520c90).
class CInstanceChar : public CInstanceObj
{
    BS_DECLARE_RUNTIME_CLASS(CInstanceChar)

public:
    CInstanceChar();
    virtual ~CInstanceChar();

    virtual const char* GetName() = 0;                                      // 11
    virtual BYTE GetLevel() = 0;                                            // 12
    // 0x520c80: a value of the reference object row.
    virtual int GetRefObjDword250();                                        // 13
    virtual int GetHP() = 0;                                                // 14
    virtual int GetMP() = 0;                                                // 15
    virtual void SetHP(int nHP) = 0;                                        // 16
    virtual void SetMP(int nMP) = 0;                                        // 17
};

C_ASSERT(sizeof(CInstanceChar) == (sizeof(void*) == 8 ? 56 : 0x20));

// Base of the slot records (inventories, chests): the slot number is the only column. RTC
// 0x781614, ctor 0x5321f0, dtor 0x532250 (slot 1 0x5323a0).
class CInstanceSlot : public CDBRecord
{
    BS_DECLARE_RUNTIME_CLASS(CInstanceSlot)

public:
    CInstanceSlot();
    virtual ~CInstanceSlot();

    virtual BYTE GetSlot() = 0;                                             // 9
};

C_ASSERT(sizeof(CInstanceSlot) == (sizeof(void*) == 8 ? 40 : 0x18));

// Interface of the timed job records (no runtime class of its own: slot 0 is CDBRecord's).
// ctor 0x5322f0, dtor 0x532350 (slot 1 0x5323c0).
struct ITimedJobCommonData : public CDBRecord
{
public:
    ITimedJobCommonData();
    virtual ~ITimedJobCommonData();

    // 0x524830: every column to zero through the setters, then the dirty bits.
    virtual void InitData();                                                // 5
    virtual void SetID(int nID) = 0;                                        // 9
    virtual void SetCharID(int nCharID) = 0;                                // 10
    virtual void SetCategory(BYTE byCategory) = 0;                          // 11
    virtual void SetJobID(int nJobID) = 0;                                  // 12
    virtual void SetTimeToKeep(int nTimeToKeep) = 0;                        // 13
    virtual void SetData1(int nData) = 0;                                   // 14
    virtual void SetData2(int nData) = 0;                                   // 15
    virtual void SetData3(int nData) = 0;                                   // 16
    virtual void SetData4(int nData) = 0;                                   // 17
    virtual void SetData5(int nData) = 0;                                   // 18
    virtual void SetData6(int nData) = 0;                                   // 19
    virtual void SetData7(int nData) = 0;                                   // 20
    virtual void SetData8(int nData) = 0;                                   // 21
    virtual void SetSerial64(__int64 nSerial) = 0;                          // 22
    virtual void SetJID(int nJID) = 0;                                      // 23
    virtual int GetID() = 0;                                                // 24
    virtual int GetCharID() = 0;                                            // 25
    virtual BYTE GetCategory() = 0;                                         // 26
    virtual int GetJobID() = 0;                                             // 27
    virtual int GetTimeToKeep() = 0;                                        // 28
    virtual int GetData1() = 0;                                             // 29
    virtual int GetData2() = 0;                                             // 30
    virtual int GetData3() = 0;                                             // 31
    virtual int GetData4() = 0;                                             // 32
    virtual int GetData5() = 0;                                             // 33
    virtual int GetData6() = 0;                                             // 34
    virtual int GetData7() = 0;                                             // 35
    virtual int GetData8() = 0;                                             // 36
    virtual __int64 GetSerial64() = 0;                                      // 37
    virtual int GetJID() = 0;                                               // 38
};

C_ASSERT(sizeof(ITimedJobCommonData) == (sizeof(void*) == 8 ? 40 : 0x18));

// =============================================================================================
// Character, object and slot records

// _USER

class CInstanceUser : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceUser)
    SR_RECORD_PARTS(CInstanceUser)

public:
    int              UserJID;               // +18
    int              CharID;                // +1C

public:
    virtual void InitData();                                                // 5
};

C_ASSERT(FIELD_OFFSET(CInstanceUser, UserJID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceUser, CharID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(sizeof(CInstanceUser) == (sizeof(void*) == 8 ? 48 : 0x20));

// _CHAR

class CInstancePC : public CInstanceChar
{
    SR_RECORD_MEMBERS(CInstancePC)
    SR_RECORD_PARTS(CInstancePC)

public:
    int              CharID;                // +20
    BYTE             Deleted;               // +24
    int              RefObjID;              // +28
    std::string      CharName16;            // +2C
    std::string      NickName16;            // +48
    BYTE             Scale;                 // +64
    BYTE             CurLevel;              // +65
    BYTE             MaxLevel;              // +66
    __int64          ExpOffset;             // +68
    int              SExpOffset;            // +70
    short            Strength;              // +74
    short            Intellect;             // +76
    __int64          RemainGold;            // +78
    int              RemainSkillPoint;      // +80
    short            RemainStatPoint;       // +84
    BYTE             RemainHwanCount;       // +86
    int              GatheredExpPoint;      // +88
    int              HP;                    // +8C
    int              MP;                    // +90
    short            LatestRegion;          // +94
    float            PosX;                  // +98
    float            PosY;                  // +9C
    float            PosZ;                  // +A0
    int              AppointedTeleport;     // +A4
    BYTE             AutoInvestExp;         // +A8
    int              InventorySize;         // +AC
    BYTE             DailyPK;               // +B0
    short            TotalPK;               // +B2
    int              PKPenaltyPoint;        // +B4
    int              GuildID;               // +B8
    TIMESTAMP_STRUCT LastLogout;            // +BC
    short            TelRegion;             // +CC
    float            TelPosX;               // +D0
    float            TelPosY;               // +D4
    float            TelPosZ;               // +D8
    short            DiedRegion;            // +DC
    float            DiedPosX;              // +E0
    float            DiedPosY;              // +E4
    float            DiedPosZ;              // +E8
    short            WorldID;               // +EC
    short            TelWorldID;            // +EE
    short            DiedWorldID;           // +F0
    BYTE             HwanLevel;             // +F2

public:
    virtual void InitData();                                                // 5
    // 0x520ce0: a PC record is never copied.
    virtual void CopyTo(CDBRecord* pDest);                                  // 8
    virtual void ResolveRefObj();                                           // 9
    virtual void Write(CByteStream* pStream, int nMode);                    // 10
    virtual const char* GetName();                                          // 11
    virtual BYTE GetLevel();                                                // 12
    virtual int GetHP();                                                    // 14
    virtual int GetMP();                                                    // 15
    virtual void SetHP(int nHP);                                            // 16
    virtual void SetMP(int nMP);                                            // 17
    virtual const char* GetNickName();                                      // 18

public:
    // Former free functions (R4b, CInstancePC placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // sub_4F9850 (position in edi, record in esi; CGObjPC::vf222, vf235, vf299, sub_4DF050,
    // sub_4E0410): the PosX / PosY / PosZ columns (group 5). The original leaves Z in st0.
    void SetPosition(const Vector3* pPos);                  // 0x4F9850
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstancePC InstancePCData;

C_ASSERT(FIELD_OFFSET(CInstancePC, CharID) == (sizeof(void*) == 8 ? 56 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstancePC, Deleted) == (sizeof(void*) == 8 ? 60 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstancePC, RefObjID) == (sizeof(void*) == 8 ? 64 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstancePC, CharName16) == (sizeof(void*) == 8 ? 72 : 0x2C));
C_ASSERT(FIELD_OFFSET(CInstancePC, NickName16) == (sizeof(void*) == 8 ? 104 : 0x48));
C_ASSERT(FIELD_OFFSET(CInstancePC, Scale) == (sizeof(void*) == 8 ? 136 : 0x64));
C_ASSERT(FIELD_OFFSET(CInstancePC, CurLevel) == (sizeof(void*) == 8 ? 137 : 0x65));
C_ASSERT(FIELD_OFFSET(CInstancePC, MaxLevel) == (sizeof(void*) == 8 ? 138 : 0x66));
C_ASSERT(FIELD_OFFSET(CInstancePC, ExpOffset) == (sizeof(void*) == 8 ? 144 : 0x68));
C_ASSERT(FIELD_OFFSET(CInstancePC, SExpOffset) == (sizeof(void*) == 8 ? 152 : 0x70));
C_ASSERT(FIELD_OFFSET(CInstancePC, Strength) == (sizeof(void*) == 8 ? 156 : 0x74));
C_ASSERT(FIELD_OFFSET(CInstancePC, Intellect) == (sizeof(void*) == 8 ? 158 : 0x76));
C_ASSERT(FIELD_OFFSET(CInstancePC, RemainGold) == (sizeof(void*) == 8 ? 160 : 0x78));
C_ASSERT(FIELD_OFFSET(CInstancePC, RemainSkillPoint) == (sizeof(void*) == 8 ? 168 : 0x80));
C_ASSERT(FIELD_OFFSET(CInstancePC, RemainStatPoint) == (sizeof(void*) == 8 ? 172 : 0x84));
C_ASSERT(FIELD_OFFSET(CInstancePC, RemainHwanCount) == (sizeof(void*) == 8 ? 174 : 0x86));
C_ASSERT(FIELD_OFFSET(CInstancePC, GatheredExpPoint) == (sizeof(void*) == 8 ? 176 : 0x88));
C_ASSERT(FIELD_OFFSET(CInstancePC, HP) == (sizeof(void*) == 8 ? 180 : 0x8C));
C_ASSERT(FIELD_OFFSET(CInstancePC, MP) == (sizeof(void*) == 8 ? 184 : 0x90));
C_ASSERT(FIELD_OFFSET(CInstancePC, LatestRegion) == (sizeof(void*) == 8 ? 188 : 0x94));
C_ASSERT(FIELD_OFFSET(CInstancePC, PosX) == (sizeof(void*) == 8 ? 192 : 0x98));
C_ASSERT(FIELD_OFFSET(CInstancePC, PosY) == (sizeof(void*) == 8 ? 196 : 0x9C));
C_ASSERT(FIELD_OFFSET(CInstancePC, PosZ) == (sizeof(void*) == 8 ? 200 : 0xA0));
C_ASSERT(FIELD_OFFSET(CInstancePC, AppointedTeleport) == (sizeof(void*) == 8 ? 204 : 0xA4));
C_ASSERT(FIELD_OFFSET(CInstancePC, AutoInvestExp) == (sizeof(void*) == 8 ? 208 : 0xA8));
C_ASSERT(FIELD_OFFSET(CInstancePC, InventorySize) == (sizeof(void*) == 8 ? 212 : 0xAC));
C_ASSERT(FIELD_OFFSET(CInstancePC, DailyPK) == (sizeof(void*) == 8 ? 216 : 0xB0));
C_ASSERT(FIELD_OFFSET(CInstancePC, TotalPK) == (sizeof(void*) == 8 ? 218 : 0xB2));
C_ASSERT(FIELD_OFFSET(CInstancePC, PKPenaltyPoint) == (sizeof(void*) == 8 ? 220 : 0xB4));
C_ASSERT(FIELD_OFFSET(CInstancePC, GuildID) == (sizeof(void*) == 8 ? 224 : 0xB8));
C_ASSERT(FIELD_OFFSET(CInstancePC, LastLogout) == (sizeof(void*) == 8 ? 228 : 0xBC));
C_ASSERT(FIELD_OFFSET(CInstancePC, TelRegion) == (sizeof(void*) == 8 ? 244 : 0xCC));
C_ASSERT(FIELD_OFFSET(CInstancePC, TelPosX) == (sizeof(void*) == 8 ? 248 : 0xD0));
C_ASSERT(FIELD_OFFSET(CInstancePC, TelPosY) == (sizeof(void*) == 8 ? 252 : 0xD4));
C_ASSERT(FIELD_OFFSET(CInstancePC, TelPosZ) == (sizeof(void*) == 8 ? 256 : 0xD8));
C_ASSERT(FIELD_OFFSET(CInstancePC, DiedRegion) == (sizeof(void*) == 8 ? 260 : 0xDC));
C_ASSERT(FIELD_OFFSET(CInstancePC, DiedPosX) == (sizeof(void*) == 8 ? 264 : 0xE0));
C_ASSERT(FIELD_OFFSET(CInstancePC, DiedPosY) == (sizeof(void*) == 8 ? 268 : 0xE4));
C_ASSERT(FIELD_OFFSET(CInstancePC, DiedPosZ) == (sizeof(void*) == 8 ? 272 : 0xE8));
C_ASSERT(FIELD_OFFSET(CInstancePC, WorldID) == (sizeof(void*) == 8 ? 276 : 0xEC));
C_ASSERT(FIELD_OFFSET(CInstancePC, TelWorldID) == (sizeof(void*) == 8 ? 278 : 0xEE));
C_ASSERT(FIELD_OFFSET(CInstancePC, DiedWorldID) == (sizeof(void*) == 8 ? 280 : 0xF0));
C_ASSERT(FIELD_OFFSET(CInstancePC, HwanLevel) == (sizeof(void*) == 8 ? 282 : 0xF2));
C_ASSERT(sizeof(CInstancePC) == (sizeof(void*) == 8 ? 288 : 0xF8));

// _CHARCOS

class CInstanceCOS : public CInstanceChar
{
    SR_RECORD_MEMBERS(CInstanceCOS)
    SR_RECORD_PARTS(CInstanceCOS)

public:
    int              ID;                    // +20
    int              OwnerCharID;           // +24
    int              RefCharID;             // +28
    int              HP;                    // +2C
    int              MP;                    // +30
    int              KeeperNPC;             // +34
    BYTE             State;                 // +38
    std::string      CharName;              // +3C
    BYTE             Lvl;                   // +58
    __int64          ExpOffset;             // +60
    short            HGP;                   // +68
    int              PetOption;             // +6C
    TIMESTAMP_STRUCT RentEndTime;           // +70

public:
    virtual void InitData();                                                // 5
    // 0x522ee0: copies the columns through the setters of pDest.
    virtual void CopyTo(CDBRecord* pDest);                                  // 8
    virtual void ResolveRefObj();                                           // 9
    virtual void Write(CByteStream* pStream, int nMode);                    // 10
    virtual const char* GetName();                                          // 11
    virtual BYTE GetLevel();                                                // 12
    virtual int GetHP();                                                    // 14
    virtual int GetMP();                                                    // 15
    virtual void SetHP(int nHP);                                            // 16
    virtual void SetMP(int nMP);                                            // 17

    // 0x522aa0 / 0x522b50 (SetName / SetTime_112 of the analysis)
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceCOS InstanceCOSData;

C_ASSERT(FIELD_OFFSET(CInstanceCOS, ID) == (sizeof(void*) == 8 ? 56 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceCOS, OwnerCharID) == (sizeof(void*) == 8 ? 60 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceCOS, RefCharID) == (sizeof(void*) == 8 ? 64 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstanceCOS, HP) == (sizeof(void*) == 8 ? 68 : 0x2C));
C_ASSERT(FIELD_OFFSET(CInstanceCOS, MP) == (sizeof(void*) == 8 ? 72 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceCOS, KeeperNPC) == (sizeof(void*) == 8 ? 76 : 0x34));
C_ASSERT(FIELD_OFFSET(CInstanceCOS, State) == (sizeof(void*) == 8 ? 80 : 0x38));
C_ASSERT(FIELD_OFFSET(CInstanceCOS, CharName) == (sizeof(void*) == 8 ? 88 : 0x3C));
C_ASSERT(FIELD_OFFSET(CInstanceCOS, Lvl) == (sizeof(void*) == 8 ? 120 : 0x58));
C_ASSERT(FIELD_OFFSET(CInstanceCOS, ExpOffset) == (sizeof(void*) == 8 ? 128 : 0x60));
C_ASSERT(FIELD_OFFSET(CInstanceCOS, HGP) == (sizeof(void*) == 8 ? 136 : 0x68));
C_ASSERT(FIELD_OFFSET(CInstanceCOS, PetOption) == (sizeof(void*) == 8 ? 140 : 0x6C));
C_ASSERT(FIELD_OFFSET(CInstanceCOS, RentEndTime) == (sizeof(void*) == 8 ? 144 : 0x70));
C_ASSERT(sizeof(CInstanceCOS) == (sizeof(void*) == 8 ? 160 : 0x80));

// _STRUCT

class CInstanceStruct : public CInstanceObj
{
    SR_RECORD_MEMBERS(CInstanceStruct)
    SR_RECORD_PARTS(CInstanceStruct)

public:
    CInstanceStruct();

    int              m_nRefObjID;           // +20
    DWORD            m_dw24;                // +24

public:
    virtual void InitData();                                                // 5
    virtual void ResolveRefObj();                                           // 9
    virtual void Write(CByteStream* pStream, int nMode);                    // 10
};

C_ASSERT(FIELD_OFFSET(CInstanceStruct, m_nRefObjID) == (sizeof(void*) == 8 ? 56 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceStruct, m_dw24) == (sizeof(void*) == 8 ? 60 : 0x24));
C_ASSERT(sizeof(CInstanceStruct) == (sizeof(void*) == 8 ? 64 : 0x28));

// _DUMMY
class CInstanceDummy : public CInstanceObj
{
    SR_RECORD_MEMBERS(CInstanceDummy)
    SR_RECORD_PARTS(CInstanceDummy)

public:
    virtual void ResolveRefObj();                                           // 9
    virtual void Write(CByteStream* pStream, int nMode);                    // 10
};

C_ASSERT(sizeof(CInstanceDummy) == (sizeof(void*) == 8 ? 56 : 0x20));

// _EVENTDAEMON
class CInstanceEventDaemon : public CInstanceObj
{
    SR_RECORD_MEMBERS(CInstanceEventDaemon)
    SR_RECORD_PARTS(CInstanceEventDaemon)

public:
    virtual void ResolveRefObj();                                           // 9
    virtual void Write(CByteStream* pStream, int nMode);                    // 10
};

C_ASSERT(sizeof(CInstanceEventDaemon) == (sizeof(void*) == 8 ? 56 : 0x20));

// _INVENTORY

class CInstanceInventory : public CInstanceSlot
{
    SR_RECORD_MEMBERS(CInstanceInventory)
    SR_RECORD_PARTS(CInstanceInventory)

public:
    BYTE             Slot;                  // +18

public:
    // 0x523780 / 0x5237c0 (shared by the slot records)
    virtual void InitData();                                                // 5
    virtual BYTE GetSlot();                                                 // 9
};

C_ASSERT(FIELD_OFFSET(CInstanceInventory, Slot) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(sizeof(CInstanceInventory) == (sizeof(void*) == 8 ? 48 : 0x20));

// _INVENTORYFORAVATAR

class CInstanceInventoryForAvatar : public CInstanceSlot
{
    SR_RECORD_MEMBERS(CInstanceInventoryForAvatar)
    SR_RECORD_PARTS(CInstanceInventoryForAvatar)

public:
    BYTE             Slot;                  // +18

public:
    // 0x523780 / 0x5237c0 (shared by the slot records)
    virtual void InitData();                                                // 5
    virtual BYTE GetSlot();                                                 // 9
};

C_ASSERT(FIELD_OFFSET(CInstanceInventoryForAvatar, Slot) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(sizeof(CInstanceInventoryForAvatar) == (sizeof(void*) == 8 ? 48 : 0x20));

// _INVENTORYFORLINKEDSTORAGE

class CInstanceInventoryForLinkedStorage : public CInstanceSlot
{
    SR_RECORD_MEMBERS(CInstanceInventoryForLinkedStorage)
    SR_RECORD_PARTS(CInstanceInventoryForLinkedStorage)

public:
    BYTE             Slot;                  // +18

public:
    // 0x523780 / 0x5237c0 (shared by the slot records)
    virtual void InitData();                                                // 5
    virtual BYTE GetSlot();                                                 // 9
};

C_ASSERT(FIELD_OFFSET(CInstanceInventoryForLinkedStorage, Slot) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(sizeof(CInstanceInventoryForLinkedStorage) == (sizeof(void*) == 8 ? 48 : 0x20));

// _CHEST

class CInstanceChest : public CInstanceSlot
{
    SR_RECORD_MEMBERS(CInstanceChest)
    SR_RECORD_PARTS(CInstanceChest)

public:
    BYTE             Slot;                  // +18

public:
    // 0x523780 / 0x5237c0 (shared by the slot records)
    virtual void InitData();                                                // 5
    virtual BYTE GetSlot();                                                 // 9
};

C_ASSERT(FIELD_OFFSET(CInstanceChest, Slot) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(sizeof(CInstanceChest) == (sizeof(void*) == 8 ? 48 : 0x20));

// _INVCOS

class CInstanceInvCOS : public CInstanceSlot
{
    SR_RECORD_MEMBERS(CInstanceInvCOS)
    SR_RECORD_PARTS(CInstanceInvCOS)

public:
    BYTE             Slot;                  // +18

public:
    // 0x523780 / 0x5237c0 (shared by the slot records)
    virtual void InitData();                                                // 5
    virtual BYTE GetSlot();                                                 // 9
};

C_ASSERT(FIELD_OFFSET(CInstanceInvCOS, Slot) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(sizeof(CInstanceInvCOS) == (sizeof(void*) == 8 ? 48 : 0x20));

// _GUILDCHEST

class CInstanceGuildChest : public CInstanceSlot
{
    SR_RECORD_MEMBERS(CInstanceGuildChest)
    SR_RECORD_PARTS(CInstanceGuildChest)

public:
    BYTE             Slot;                  // +18

public:
    // 0x523780 / 0x5237c0 (shared by the slot records)
    virtual void InitData();                                                // 5
    virtual BYTE GetSlot();                                                 // 9
};

C_ASSERT(FIELD_OFFSET(CInstanceGuildChest, Slot) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(sizeof(CInstanceGuildChest) == (sizeof(void*) == 8 ? 48 : 0x20));

// _ITEMQUOTATION

class CInstanceQuot : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceQuot)
    SR_RECORD_PARTS(CInstanceQuot)

public:
    int              ID;                    // +18
    int              Service;               // +1C
    int              AssocNPC;              // +20
    int              RefItemID;             // +24
    float            BaseQuot;              // +28
    float            Quot_LB;               // +2C
    float            Quot_UB;               // +30
    int              BaseStockAmount;       // +34
    int              FluctuateAmount;       // +38
    int              CurStockAmount;        // +3C

public:
    virtual void InitData();                                                // 5

public:
    // Former free functions (R4b, CInstanceQuot placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // sub_4CC5A0 (record in eax, amount in ecx; sub_4C8D10): the CurStockAmount column (group 2).
    void SetCurStockAmount(int nAmount);                    // 0x4CC5A0
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceQuot InstanceQuotData;

C_ASSERT(FIELD_OFFSET(CInstanceQuot, ID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceQuot, Service) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceQuot, AssocNPC) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceQuot, RefItemID) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceQuot, BaseQuot) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstanceQuot, Quot_LB) == (sizeof(void*) == 8 ? 60 : 0x2C));
C_ASSERT(FIELD_OFFSET(CInstanceQuot, Quot_UB) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceQuot, BaseStockAmount) == (sizeof(void*) == 8 ? 68 : 0x34));
C_ASSERT(FIELD_OFFSET(CInstanceQuot, FluctuateAmount) == (sizeof(void*) == 8 ? 72 : 0x38));
C_ASSERT(FIELD_OFFSET(CInstanceQuot, CurStockAmount) == (sizeof(void*) == 8 ? 76 : 0x3C));
C_ASSERT(sizeof(CInstanceQuot) == (sizeof(void*) == 8 ? 80 : 0x40));

// _CHARSKILL

class CInstanceSkill : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceSkill)
    SR_RECORD_PARTS(CInstanceSkill)

public:
    int              CharID;                // +18
    int              SkillID;               // +1C
    BYTE             Enable;                // +20

public:
    virtual void InitData();                                                // 5
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceSkill InstanceSkillData;

C_ASSERT(FIELD_OFFSET(CInstanceSkill, CharID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceSkill, SkillID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceSkill, Enable) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(sizeof(CInstanceSkill) == (sizeof(void*) == 8 ? 56 : 0x28));

// _CHARSKILLMASTERY

class CInstanceSkillMastery : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceSkillMastery)
    SR_RECORD_PARTS(CInstanceSkillMastery)

public:
    int              CharID;                // +18
    int              MasteryID;             // +1C
    BYTE             Level;                 // +20

public:
    virtual void InitData();                                                // 5
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceSkillMastery InstanceSkillMasteryData;

C_ASSERT(FIELD_OFFSET(CInstanceSkillMastery, CharID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceSkillMastery, MasteryID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceSkillMastery, Level) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(sizeof(CInstanceSkillMastery) == (sizeof(void*) == 8 ? 56 : 0x28));

// _CHARQUEST

class CInstanceQuest : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceQuest)
    SR_RECORD_PARTS(CInstanceQuest)

public:
    int              CharID;                // +18
    int              QuestID;               // +1C
    BYTE             Status;                // +20
    short            AchievementCount;      // +22
    TIMESTAMP_STRUCT StartTime;             // +24
    TIMESTAMP_STRUCT EndTime;               // +34
    __int64          QuestData1;            // +48
    __int64          QuestData2;            // +50

public:
    virtual void InitData();                                                // 5
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceQuest InstanceQuestData;

C_ASSERT(FIELD_OFFSET(CInstanceQuest, CharID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceQuest, QuestID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceQuest, Status) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceQuest, AchievementCount) == (sizeof(void*) == 8 ? 50 : 0x22));
C_ASSERT(FIELD_OFFSET(CInstanceQuest, StartTime) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceQuest, EndTime) == (sizeof(void*) == 8 ? 68 : 0x34));
C_ASSERT(FIELD_OFFSET(CInstanceQuest, QuestData1) == (sizeof(void*) == 8 ? 88 : 0x48));
C_ASSERT(FIELD_OFFSET(CInstanceQuest, QuestData2) == (sizeof(void*) == 8 ? 96 : 0x50));
C_ASSERT(sizeof(CInstanceQuest) == (sizeof(void*) == 8 ? 104 : 0x58));

// _STATICAVATAR

class CInstanceStaticAvatar : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceStaticAvatar)
    SR_RECORD_PARTS(CInstanceStaticAvatar)

public:
    int              CharID;                // +18
    int              Param1;                // +1C

public:
    virtual void InitData();                                                // 5
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceStaticAvatar InstanceStaticAvatarData;

C_ASSERT(FIELD_OFFSET(CInstanceStaticAvatar, CharID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceStaticAvatar, Param1) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(sizeof(CInstanceStaticAvatar) == (sizeof(void*) == 8 ? 48 : 0x20));

// _CharInstanceWorldData

class CCharInstanceGameWorldData : public CDBRecord
{
    SR_RECORD_MEMBERS(CCharInstanceGameWorldData)
    SR_RECORD_PARTS(CCharInstanceGameWorldData)

public:
    int              CharID;                // +18
    int              DungeonKeyID;          // +1C
    int              WorldID;               // +20
    int              LayerID;               // +24
    TIMESTAMP_STRUCT OpenedTime;            // +28
    short            RegionID;              // +38
    int              PosX;                  // +3C
    int              PosY;                  // +40
    int              PosZ;                  // +44
    BYTE             IsActivated;           // +48
    int              EnterCount;            // +4C
    TIMESTAMP_STRUCT LastEnterTime;         // +50

public:
    virtual void InitData();                                                // 5
};

// The column struct of the earlier rewrite is the record itself.
typedef CCharInstanceGameWorldData CharInstanceGameWorldData;

C_ASSERT(FIELD_OFFSET(CCharInstanceGameWorldData, CharID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CCharInstanceGameWorldData, DungeonKeyID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CCharInstanceGameWorldData, WorldID) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CCharInstanceGameWorldData, LayerID) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(FIELD_OFFSET(CCharInstanceGameWorldData, OpenedTime) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(FIELD_OFFSET(CCharInstanceGameWorldData, RegionID) == (sizeof(void*) == 8 ? 72 : 0x38));
C_ASSERT(FIELD_OFFSET(CCharInstanceGameWorldData, PosX) == (sizeof(void*) == 8 ? 76 : 0x3C));
C_ASSERT(FIELD_OFFSET(CCharInstanceGameWorldData, PosY) == (sizeof(void*) == 8 ? 80 : 0x40));
C_ASSERT(FIELD_OFFSET(CCharInstanceGameWorldData, PosZ) == (sizeof(void*) == 8 ? 84 : 0x44));
C_ASSERT(FIELD_OFFSET(CCharInstanceGameWorldData, IsActivated) == (sizeof(void*) == 8 ? 88 : 0x48));
C_ASSERT(FIELD_OFFSET(CCharInstanceGameWorldData, EnterCount) == (sizeof(void*) == 8 ? 92 : 0x4C));
C_ASSERT(FIELD_OFFSET(CCharInstanceGameWorldData, LastEnterTime) == (sizeof(void*) == 8 ? 96 : 0x50));
C_ASSERT(sizeof(CCharInstanceGameWorldData) == (sizeof(void*) == 8 ? 112 : 0x60));

// _CharTrijob

class CInstanceCharTrijob : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceCharTrijob)
    SR_RECORD_PARTS(CInstanceCharTrijob)

public:
    int              CharID;                // +18
    BYTE             JobType;               // +1C
    BYTE             Level;                 // +1D
    int              Exp;                   // +20
    int              Contribution;          // +24
    int              Reward;                // +28

public:
    virtual void InitData();                                                // 5
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceCharTrijob InstanceCharTrijobData;

C_ASSERT(FIELD_OFFSET(CInstanceCharTrijob, CharID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceCharTrijob, JobType) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceCharTrijob, Level) == (sizeof(void*) == 8 ? 45 : 0x1D));
C_ASSERT(FIELD_OFFSET(CInstanceCharTrijob, Exp) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceCharTrijob, Contribution) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceCharTrijob, Reward) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(sizeof(CInstanceCharTrijob) == (sizeof(void*) == 8 ? 64 : 0x30));

// _CharTrijobSafeTrade

class CInstanceCharTrijobSafeTrade : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceCharTrijobSafeTrade)
    SR_RECORD_PARTS(CInstanceCharTrijobSafeTrade)

public:
    int              CharID;                // +18
    int              AbleCount;             // +1C
    int              Status;                // +20
    TIMESTAMP_STRUCT LastSafeTrade;         // +24

public:
    virtual void InitData();                                                // 5
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceCharTrijobSafeTrade InstanceCharTrijobSafeTradeData;

C_ASSERT(FIELD_OFFSET(CInstanceCharTrijobSafeTrade, CharID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceCharTrijobSafeTrade, AbleCount) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceCharTrijobSafeTrade, Status) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceCharTrijobSafeTrade, LastSafeTrade) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(sizeof(CInstanceCharTrijobSafeTrade) == (sizeof(void*) == 8 ? 72 : 0x38));

// _ClientConfig

class CInstanceClientConfig : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceClientConfig)
    SR_RECORD_PARTS(CInstanceClientConfig)

public:
    int              CharID;                // +18
    BYTE             ConfigType;            // +1C
    BYTE             SlotSeq;               // +1D
    BYTE             SlotType;              // +1E
    int              Data;                  // +20
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceClientConfig InstanceClientConfigData;

C_ASSERT(FIELD_OFFSET(CInstanceClientConfig, CharID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceClientConfig, ConfigType) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceClientConfig, SlotSeq) == (sizeof(void*) == 8 ? 45 : 0x1D));
C_ASSERT(FIELD_OFFSET(CInstanceClientConfig, SlotType) == (sizeof(void*) == 8 ? 46 : 0x1E));
C_ASSERT(FIELD_OFFSET(CInstanceClientConfig, Data) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(sizeof(CInstanceClientConfig) == (sizeof(void*) == 8 ? 56 : 0x28));

// _BlockedWhisperers

class CInstanceBlockedWhispererEntity : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceBlockedWhispererEntity)
    SR_RECORD_PARTS(CInstanceBlockedWhispererEntity)

public:
    int              OwnerID;               // +18
    std::string      TargetName;            // +1C
};

C_ASSERT(FIELD_OFFSET(CInstanceBlockedWhispererEntity, OwnerID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceBlockedWhispererEntity, TargetName) == (sizeof(void*) == 8 ? 48 : 0x1C));
C_ASSERT(sizeof(CInstanceBlockedWhispererEntity) == (sizeof(void*) == 8 ? 80 : 0x38));

// _DELETEDCHAR

class CInstanceDeletedChar : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceDeletedChar)
    SR_RECORD_PARTS(CInstanceDeletedChar)

public:
    int              CharID;                // +18
    int              UserJID;               // +1C
    TIMESTAMP_STRUCT DeletedDate;           // +20

public:
    virtual void InitData();                                                // 5

    // 0x40bb30 (DBRecord_SetField1C_Dirty4 of the analysis)
};

C_ASSERT(FIELD_OFFSET(CInstanceDeletedChar, CharID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceDeletedChar, UserJID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceDeletedChar, DeletedDate) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(sizeof(CInstanceDeletedChar) == (sizeof(void*) == 8 ? 64 : 0x30));

// _CharCollectionBook

class CInstanceCollectionBook : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceCollectionBook)
    SR_RECORD_PARTS(CInstanceCollectionBook)

public:
    int              CharID;                // +18
    int              ThemeID;               // +1C
    int              SlotIndex;             // +20
    TIMESTAMP_STRUCT RegDate;               // +24
};

C_ASSERT(FIELD_OFFSET(CInstanceCollectionBook, CharID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceCollectionBook, ThemeID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceCollectionBook, SlotIndex) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceCollectionBook, RegDate) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(sizeof(CInstanceCollectionBook) == (sizeof(void*) == 8 ? 72 : 0x38));

// _AssociationReputation

class CInstanceAssociatedReputation : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceAssociatedReputation)
    SR_RECORD_PARTS(CInstanceAssociatedReputation)

public:
    std::string      AssociationCodeName;   // +18
    int              Reputation;            // +34
    int              PriorOccupation;       // +38

public:
    virtual void InitData();                                                // 5
};

C_ASSERT(FIELD_OFFSET(CInstanceAssociatedReputation, AssociationCodeName) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceAssociatedReputation, Reputation) == (sizeof(void*) == 8 ? 72 : 0x34));
C_ASSERT(FIELD_OFFSET(CInstanceAssociatedReputation, PriorOccupation) == (sizeof(void*) == 8 ? 76 : 0x38));
C_ASSERT(sizeof(CInstanceAssociatedReputation) == (sizeof(void*) == 8 ? 80 : 0x40));

// _ChestInfo

class CInstanceChestInfo : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceChestInfo)
    SR_RECORD_PARTS(CInstanceChestInfo)

public:
    int              JID;                   // +18
    BYTE             ChestSize;             // +1C

public:
    virtual void InitData();                                                // 5
    // 0x525a00: adds to the chest size (BYTE arithmetic).
    virtual void AddChestSize(BYTE byAdd);                                  // 9
};

C_ASSERT(FIELD_OFFSET(CInstanceChestInfo, JID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceChestInfo, ChestSize) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(sizeof(CInstanceChestInfo) == (sizeof(void*) == 8 ? 48 : 0x20));

// _BindingOptionWithItem

class CInstanceBindingOptionWithItem : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceBindingOptionWithItem)
    SR_RECORD_PARTS(CInstanceBindingOptionWithItem)

public:
    __int64          nItemDBID;             // +18
    BYTE             bOptType;              // +20
    BYTE             nSlot;                 // +21
    int              nOptID;                // +24
    BYTE             nOptLvl;               // +28
    int              nOptValue;             // +2C
    int              nParam1;               // +30
    int              nParam2;               // +34

public:
    virtual void InitData();                                                // 5
    // 0x5214b0: copies the columns through the setters of pDest.
    virtual void CopyTo(CDBRecord* pDest);                                  // 8
    virtual void Write(CByteStream* pStream, int nMode);                    // 9
    virtual void Read(CByteStream* pStream, int nMode);                     // 10
    // 0x524f10 (shared)
    virtual BYTE GetOptType();                                              // 11
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceBindingOptionWithItem InstanceBindingOptionWithItemData;

C_ASSERT(FIELD_OFFSET(CInstanceBindingOptionWithItem, nItemDBID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceBindingOptionWithItem, bOptType) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceBindingOptionWithItem, nSlot) == (sizeof(void*) == 8 ? 49 : 0x21));
C_ASSERT(FIELD_OFFSET(CInstanceBindingOptionWithItem, nOptID) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceBindingOptionWithItem, nOptLvl) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstanceBindingOptionWithItem, nOptValue) == (sizeof(void*) == 8 ? 60 : 0x2C));
C_ASSERT(FIELD_OFFSET(CInstanceBindingOptionWithItem, nParam1) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceBindingOptionWithItem, nParam2) == (sizeof(void*) == 8 ? 68 : 0x34));
C_ASSERT(sizeof(CInstanceBindingOptionWithItem) == (sizeof(void*) == 8 ? 72 : 0x38));

// _RentItemInfo

class CInstanceRentItemInfo : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceRentItemInfo)
    SR_RECORD_PARTS(CInstanceRentItemInfo)

public:
    __int64          nItemDBID;             // +18
    int              nRentType;             // +20
    short            nCanDelete;            // +24
    short            nCanRecharge;          // +26
    TIMESTAMP_STRUCT PeriodBeginTime;       // +28
    TIMESTAMP_STRUCT PeriodEndTime;         // +38
    TIMESTAMP_STRUCT MeterRateTime;         // +48
    short            nPackingState;         // +58
    int              nPackingTime;          // +5C

public:
    virtual void InitData();                                                // 5
    // 0x521b00: copies the columns through the setters of pDest.
    virtual void CopyTo(CDBRecord* pDest);                                  // 8
    virtual void Write(CByteStream* pStream, int nMode);                    // 9
    virtual void Read(CByteStream* pStream, int nMode);                     // 10

    // sub_85F9B0 (record in edi; sub_845BA0 of the game server, defined in SR_GameServer/GItem.cpp):
    // the rent period against the current local time. Rent type bit 0: 0 before PeriodBeginTime,
    // 2 from PeriodEndTime on, else 1; then bit 1: 2 from MeterRateTime on, else 1.
    int CheckPeriod();
    // sub_85FB80 (rent row in ebx, record pushed; SR_GameServer, ServerCommon\ShardDB.cpp; the
    // caller CInstanceItem::CreateRentInfo): nRentType the row's flags (+8), nCanDelete its
    // byte +4; flag 1: the period begin / end from the row's two times; flag 2: MeterRateTime
    // now plus the row's PickValue in minutes (stored without a setter, no dirty bit) and
    // nCanRecharge the row's byte +5. The setters are the usual ones (dirty group 2).
    void SetFromRentItem(const RefRentItem* pRent);
    // sub_85FCA0 (rent row in edi, record in esi; SR_GameServer, ServerCommon\ShardDB.cpp; the
    // caller CInstanceItem::CreatePackedRentInfo): like SetFromRentItem, but flag 1 sets the
    // period through the setters and flag 2 sets nCanRecharge, nPackingState 1 and nPackingTime
    // the row's PickValue (no MeterRateTime). All setters dirty group 2.
    void SetFromPackedRentItem(const RefRentItem* pRent);
    // sub_85FDD0 (record in edi; SR_GameServer, ServerCommon\ShardDB.cpp; the caller
    // CInstanceItem::StartPackedRentMeter): nPackingState 0 (setter, dirty group 2), then
    // MeterRateTime now plus nPackingTime minutes (stored without a setter, fraction 0).
    void StartMeterFromPacking();
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceRentItemInfo InstanceRentItemInfoData;

C_ASSERT(FIELD_OFFSET(CInstanceRentItemInfo, nItemDBID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceRentItemInfo, nRentType) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceRentItemInfo, nCanDelete) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceRentItemInfo, nCanRecharge) == (sizeof(void*) == 8 ? 54 : 0x26));
C_ASSERT(FIELD_OFFSET(CInstanceRentItemInfo, PeriodBeginTime) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstanceRentItemInfo, PeriodEndTime) == (sizeof(void*) == 8 ? 72 : 0x38));
C_ASSERT(FIELD_OFFSET(CInstanceRentItemInfo, MeterRateTime) == (sizeof(void*) == 8 ? 88 : 0x48));
C_ASSERT(FIELD_OFFSET(CInstanceRentItemInfo, nPackingState) == (sizeof(void*) == 8 ? 104 : 0x58));
C_ASSERT(FIELD_OFFSET(CInstanceRentItemInfo, nPackingTime) == (sizeof(void*) == 8 ? 108 : 0x5C));
C_ASSERT(sizeof(CInstanceRentItemInfo) == (sizeof(void*) == 8 ? 112 : 0x60));

// The item TypeID tests of the record code (0x61b770, 0x61b7a0, 0x61b7d0, 0x61b800, 0x4a1f50,
// 0x51f2c0, 0x51f300 and inline copies): TypeID1 3 (item), not bionic, the given TypeID2 and,
// when not -1, TypeID3 / TypeID4.
inline BOOL InstanceItem_IsTypeID(WORD wTypeID, int nTypeID2, int nTypeID3 = -1,
                                  int nTypeID4 = -1)
{
    return (wTypeID & 2) == 0 && (wTypeID & 0x1C) == 0xC && ((wTypeID >> 5) & 3) == nTypeID2 &&
           (nTypeID3 < 0 || ((wTypeID >> 7) & 0xF) == nTypeID3) &&
           (nTypeID4 < 0 || (wTypeID >> 11) == nTypeID4);
}

// 0x61b840: item 3-3-5 except TypeID4 1.
inline BOOL InstanceItem_IsTypeID_3_3_5_Not1(WORD wTypeID)
{
    return InstanceItem_IsTypeID(wTypeID, 3, 5) && (wTypeID >> 11) != 1;
}

// _ITEMS

class CInstanceItem : public CInstanceObj
{
    SR_RECORD_MEMBERS(CInstanceItem)
    SR_RECORD_PARTS(CInstanceItem)

public:
    __int64          ID64;                  // +20
    int              RefItemID;             // +28
    BYTE             OptLevel;              // +2C
    __int64          Variance;              // +30
    int              Data;                  // +38
    std::string      CreaterName;           // +3C
    BYTE             MagParamNum;           // +58
    __int64          MagParam[12];          // +60
    __int64          Serial64;              // +C0

public:
    typedef std::list<CInstanceBindingOptionWithItem*> BindingOptionList;
    typedef std::map<BYTE, BindingOptionList> BindingOptionMap;

    // 0x521fa0: the columns except the magic parameters; the binding options are kept.
    virtual void InitData();                                                // 5
    // 0x5220c0: copies the columns through the setters of pDest (ID64 becomes 0) and gives
    // pDest copies of the rent info and the binding options.
    virtual void CopyTo(CDBRecord* pDest);                                  // 8
    // 0x521320 (shared with CInstancePC / CInstanceCOS)
    virtual void ResolveRefObj();                                           // 9
    // 0x522490
    virtual void Write(CByteStream* pStream, int nMode);                    // 10
    // 0x522930: mode 3 reads what Write mode 3 wrote, then resolves the reference object.
    virtual void Read(CByteStream* pStream, int nMode);                     // 11

    // 0x6377b0: appends the option to the list of its type.
    void AddBindingOption(BYTE byType, CInstanceBindingOptionWithItem* pOption);
    // 0x637770 (WriteMagicParamByMode of the analysis; the game server's copy 0x845B30 is also
    // called by sub_4E9480): the rent info (modes 1 and 4).
    void WriteRentItemInfo(CByteStream* pStream, int nMode);

public:
    // 0x637980 (SR_ShardManager; game server copy sub_846280, called by CBuyBackItem::WriteToMsg
    // too, hence public): count and options of the types 1 and 2.
    void WriteBindingOptions(CByteStream* pStream, int nMode);

private:
    // 0x637900: adds the option values of type 2 to bySum (sets it to 0 when there is none).
    void SumBindingOptionValues(BYTE& bySum);
    // MagParamNum and the magic parameters (inline in Write).
    void WriteMagParams(CByteStream* pStream);

public:
    BindingOptionMap        m_mapBindingOptions;    // +C8
    CInstanceRentItemInfo*  m_pRentItemInfo;        // +D4

public:
    // Former free functions (R4b, CInstanceItem placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // sub_4F8FF0 (destination in esi, source pushed; sub_4E73D0): the reference object, then the
    // columns of the source through the setters of the destination (ID64, RefItemID and Serial64
    // without dirty bits; the magic parameters up to the source's count).
    void CopyColumns(const CInstanceItem* pSrc);            // 0x4F8FF0
    BYTE GetMagParamNumChecked();                           // rewrite helper

public:
    // Former free functions (R4b2, CInstanceItem placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    void SetMagParam(unsigned int nIndex, __int64 nValue);  // rewrite helper

public:
    // The rent info accessors of the game server (record in eax unless noted; defined in
    // ServerCommon\ShardDB.cpp, the .obj range of their bodies). Without rent info the getters
    // give 0 (CheckRentPeriod 1).
    // sub_845A10: nItemDBID of the rent info (a plain column set, no update group); without
    // rent info an assert and 0, else 1.
    BYTE SetRentItemDBID(__int64 nItemDBID);                // 0x845A10
    __int64 GetRentItemDBID() const;                        // 0x845B70
    int GetRentType() const;                                // 0x845B90
    // sub_845BA0: CInstanceRentItemInfo::CheckPeriod.
    int CheckRentPeriod() const;                            // 0x845BA0
    // sub_845BC0 (begin in ecx, end in eax, record in esi): PeriodBeginTime and PeriodEndTime.
    // Returns pEnd.
    TIMESTAMP_STRUCT* GetRentPeriod(TIMESTAMP_STRUCT* pBegin, TIMESTAMP_STRUCT* pEnd) const; // 0x845BC0
    // sub_845C50 (out in eax, record in ecx): MeterRateTime; 2000-01-01 00:00:00 without rent
    // info (the fraction is not set). Returns pOut.
    TIMESTAMP_STRUCT* GetRentMeterRateTime(TIMESTAMP_STRUCT* pOut) const; // 0x845C50
    short GetRentCanDelete() const;                         // 0x845CC0
    short GetRentCanRecharge() const;                       // 0x845CE0
    // sub_845E00: nPackingState and nPackingTime (no NULL check). Returns nPackingTime.
    int GetRentPacking(short* pnState, int* pnTime) const;  // 0x845E00
    // sub_845A60 (record in eax, other in ecx; CGItem::IsSameRent): TRUE when both items have
    // the same rent: this one has rent info, the other exists and has the same rent type; type
    // bit 1: the same period and nCanDelete; bit 2: the same MeterRateTime, nCanRecharge and
    // nCanDelete.
    BOOL IsSameRent(const CInstanceItem* pOther) const;     // 0x845A60
    // sub_846460 (record in edx, ID pushed as two DWORDs; AQ_StorageUpdater): nItemDBID of every
    // binding option through its column setter (no update group; a table that cannot be
    // updated asserts per option). The options are not NULL-checked.
    void SetBindingOptionsDBID(__int64 nItemDBID);          // 0x846460
    // sub_845D00 (rent row in eax, rent info table in ecx, record pushed): a new record of the
    // table (InitData, SetFromRentItem) with the item's ID64 as nItemDBID becomes the item's
    // rent info. 1; 0 (asserted) without the table or the row. The new record replaces an
    // existing rent info without freeing it.
    BYTE CreateRentInfo(CDBTable* pTable, const RefRentItem* pRent); // 0x845D00
    // sub_845D80 (rent info table in eax, record in ebx, rent row pushed;
    // CRefDropData::AddAssignedItemDrop): CreateRentInfo with SetFromPackedRentItem. 1; 0
    // (asserted) without the table or the row.
    BYTE CreatePackedRentInfo(CDBTable* pTable, const RefRentItem* pRent); // 0x845D80
    // sub_845E30 (record in eax; CGObjNPC::vf398, a dropped item): a packed rent info
    // (nPackingState 1) starts its meter (CInstanceRentItemInfo::StartMeterFromPacking).
    void StartPackedRentMeter();                            // 0x845E30
    // sub_8459B0 (record in esi; CGItem::vf214, chunk 97): the rent info back to its table and
    // NULL; nothing without rent info or its table.
    void ReleaseRentInfo();                                 // 0x8459B0
    // 0x8459E0 (record in eax, rent info in ecx; CGItem::AttachRentInfo, game server): the rent
    // info becomes the item's when it has none and the info's nItemDBID is the item's ID64. 1;
    // else 0.
    BYTE AttachRentInfo(CInstanceRentItemInfo* pRentInfo);  // 0x8459E0
    // sub_845E50 (record in eax; CGItem::vf214, chunk 97): with binding options, every option of
    // every list back to its table (NULL in the list; an option without its table asserts and
    // stays), each list emptied, then the map.
    void ReleaseBindingOptions();                           // 0x845E50
    // sub_6BEA80 (__thiscall, chunk 97; CGObjPC::vf139, sub_60F8A0; game server only, defined in
    // ServerCommon\RefInstanceGenerator.cpp): ItemVariance_Init without an option block for the
    // reference object of the record. Its result.
    int InitVariance();                                     // 0x6BEA80
    // The game server's binding option lookups (ShardDB.cpp, chunk 68; former placeholders
    // InstanceItem_FindBindingOptions / InstanceItem_FindBindingOption of GItem.h).
    // sub_8461A0 (record in eax, type pushed): the options of the type, NULL without them.
    BindingOptionList* FindBindingOptions(BYTE byType);     // 0x8461A0
    // sub_8460F0 (record in eax, slot pushed): the type 1 option of the slot, NULL without one.
    CInstanceBindingOptionWithItem* FindBindingOption(BYTE bySlot); // 0x8460F0
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceItem InstanceItemData;

C_ASSERT(FIELD_OFFSET(CInstanceItem, ID64) == (sizeof(void*) == 8 ? 56 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceItem, RefItemID) == (sizeof(void*) == 8 ? 64 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstanceItem, OptLevel) == (sizeof(void*) == 8 ? 68 : 0x2C));
C_ASSERT(FIELD_OFFSET(CInstanceItem, Variance) == (sizeof(void*) == 8 ? 72 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceItem, Data) == (sizeof(void*) == 8 ? 80 : 0x38));
C_ASSERT(FIELD_OFFSET(CInstanceItem, CreaterName) == (sizeof(void*) == 8 ? 88 : 0x3C));
C_ASSERT(FIELD_OFFSET(CInstanceItem, MagParamNum) == (sizeof(void*) == 8 ? 120 : 0x58));
C_ASSERT(FIELD_OFFSET(CInstanceItem, MagParam) == (sizeof(void*) == 8 ? 128 : 0x60));
C_ASSERT(FIELD_OFFSET(CInstanceItem, Serial64) == (sizeof(void*) == 8 ? 224 : 0xC0));
C_ASSERT(FIELD_OFFSET(CInstanceItem, m_mapBindingOptions) == (sizeof(void*) == 8 ? 232 : 0xC8));
C_ASSERT(FIELD_OFFSET(CInstanceItem, m_pRentItemInfo) == (sizeof(void*) == 8 ? 248 : 0xD4));
C_ASSERT(sizeof(CInstanceItem) == (sizeof(void*) == 8 ? 256 : 0xD8));

// sub_42ECB0 (index in edi, item in esi): magic parameter nIndex, update group 5.
inline void CInstanceItem::SetMagParam(unsigned int nIndex, __int64 nValue)
{
    if (nIndex >= _countof(MagParam))
    {
        BSAssertFail();
        return;
    }
    DBRecord_SetColumn(this, CInstanceItem::s_TableInfo, this->MagParam[nIndex], nValue, 5);
}

// _TIMEDJOB

class CInstanceTimedJob : public ITimedJobCommonData
{
    SR_RECORD_MEMBERS(CInstanceTimedJob)
    SR_RECORD_PARTS(CInstanceTimedJob)

public:
    int              ID;                    // +18
    int              CharID;                // +1C
    BYTE             Category;              // +20
    int              JobID;                 // +24
    int              TimeToKeep;            // +28
    int              Data1;                 // +2C
    int              Data2;                 // +30
    int              Data3;                 // +34
    int              Data4;                 // +38
    int              Data5;                 // +3C
    int              Data6;                 // +40
    int              Data7;                 // +44
    int              Data8;                 // +48
    __int64          Serial64;              // +50
    int              JID;                   // +58

public:
    // 0x524c20: jumps to ITimedJobCommonData::InitData.
    virtual void InitData();                                                // 5
    virtual void SetID(int nID);                                            // 9
    virtual void SetCharID(int nCharID);                                    // 10
    virtual void SetCategory(BYTE byCategory);                              // 11
    virtual void SetJobID(int nJobID);                                      // 12
    virtual void SetTimeToKeep(int nTimeToKeep);                            // 13
    virtual void SetData1(int nData);                                       // 14
    virtual void SetData2(int nData);                                       // 15
    virtual void SetData3(int nData);                                       // 16
    virtual void SetData4(int nData);                                       // 17
    virtual void SetData5(int nData);                                       // 18
    virtual void SetData6(int nData);                                       // 19
    virtual void SetData7(int nData);                                       // 20
    virtual void SetData8(int nData);                                       // 21
    virtual void SetSerial64(__int64 nSerial);                              // 22
    virtual void SetJID(int nJID);                                          // 23
    virtual int GetID();                                                    // 24
    virtual int GetCharID();                                                // 25
    virtual BYTE GetCategory();                                             // 26
    virtual int GetJobID();                                                 // 27
    virtual int GetTimeToKeep();                                            // 28
    virtual int GetData1();                                                 // 29
    virtual int GetData2();                                                 // 30
    virtual int GetData3();                                                 // 31
    virtual int GetData4();                                                 // 32
    virtual int GetData5();                                                 // 33
    virtual int GetData6();                                                 // 34
    virtual int GetData7();                                                 // 35
    virtual int GetData8();                                                 // 36
    virtual __int64 GetSerial64();                                          // 37
    virtual int GetJID();                                                   // 38
};

C_ASSERT(FIELD_OFFSET(CInstanceTimedJob, ID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJob, CharID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJob, Category) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJob, JobID) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJob, TimeToKeep) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJob, Data1) == (sizeof(void*) == 8 ? 60 : 0x2C));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJob, Data2) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJob, Data3) == (sizeof(void*) == 8 ? 68 : 0x34));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJob, Data4) == (sizeof(void*) == 8 ? 72 : 0x38));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJob, Data5) == (sizeof(void*) == 8 ? 76 : 0x3C));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJob, Data6) == (sizeof(void*) == 8 ? 80 : 0x40));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJob, Data7) == (sizeof(void*) == 8 ? 84 : 0x44));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJob, Data8) == (sizeof(void*) == 8 ? 88 : 0x48));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJob, Serial64) == (sizeof(void*) == 8 ? 96 : 0x50));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJob, JID) == (sizeof(void*) == 8 ? 104 : 0x58));
C_ASSERT(sizeof(CInstanceTimedJob) == (sizeof(void*) == 8 ? 112 : 0x60));

// _TIMEDJOBFORPET

class CInstanceTimedJobForPet : public ITimedJobCommonData
{
    SR_RECORD_MEMBERS(CInstanceTimedJobForPet)
    SR_RECORD_PARTS(CInstanceTimedJobForPet)

public:
    int              ID;                    // +18
    int              CharID;                // +1C
    BYTE             Category;              // +20
    int              JobID;                 // +24
    int              TimeToKeep;            // +28
    int              Data1;                 // +2C
    int              Data2;                 // +30
    int              Data3;                 // +34
    int              Data4;                 // +38
    int              Data5;                 // +3C
    int              Data6;                 // +40
    int              Data7;                 // +44
    int              Data8;                 // +48
    __int64          Serial64;              // +50
    int              JID;                   // +58

public:
    // 0x524c20: jumps to ITimedJobCommonData::InitData.
    virtual void InitData();                                                // 5
    virtual void SetID(int nID);                                            // 9
    virtual void SetCharID(int nCharID);                                    // 10
    virtual void SetCategory(BYTE byCategory);                              // 11
    virtual void SetJobID(int nJobID);                                      // 12
    virtual void SetTimeToKeep(int nTimeToKeep);                            // 13
    virtual void SetData1(int nData);                                       // 14
    virtual void SetData2(int nData);                                       // 15
    virtual void SetData3(int nData);                                       // 16
    virtual void SetData4(int nData);                                       // 17
    virtual void SetData5(int nData);                                       // 18
    virtual void SetData6(int nData);                                       // 19
    virtual void SetData7(int nData);                                       // 20
    virtual void SetData8(int nData);                                       // 21
    virtual void SetSerial64(__int64 nSerial);                              // 22
    virtual void SetJID(int nJID);                                          // 23
    virtual int GetID();                                                    // 24
    virtual int GetCharID();                                                // 25
    virtual BYTE GetCategory();                                             // 26
    virtual int GetJobID();                                                 // 27
    virtual int GetTimeToKeep();                                            // 28
    virtual int GetData1();                                                 // 29
    virtual int GetData2();                                                 // 30
    virtual int GetData3();                                                 // 31
    virtual int GetData4();                                                 // 32
    virtual int GetData5();                                                 // 33
    virtual int GetData6();                                                 // 34
    virtual int GetData7();                                                 // 35
    virtual int GetData8();                                                 // 36
    virtual __int64 GetSerial64();                                          // 37
    virtual int GetJID();                                                   // 38
};

C_ASSERT(FIELD_OFFSET(CInstanceTimedJobForPet, ID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJobForPet, CharID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJobForPet, Category) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJobForPet, JobID) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJobForPet, TimeToKeep) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJobForPet, Data1) == (sizeof(void*) == 8 ? 60 : 0x2C));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJobForPet, Data2) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJobForPet, Data3) == (sizeof(void*) == 8 ? 68 : 0x34));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJobForPet, Data4) == (sizeof(void*) == 8 ? 72 : 0x38));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJobForPet, Data5) == (sizeof(void*) == 8 ? 76 : 0x3C));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJobForPet, Data6) == (sizeof(void*) == 8 ? 80 : 0x40));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJobForPet, Data7) == (sizeof(void*) == 8 ? 84 : 0x44));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJobForPet, Data8) == (sizeof(void*) == 8 ? 88 : 0x48));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJobForPet, Serial64) == (sizeof(void*) == 8 ? 96 : 0x50));
C_ASSERT(FIELD_OFFSET(CInstanceTimedJobForPet, JID) == (sizeof(void*) == 8 ? 104 : 0x58));
C_ASSERT(sizeof(CInstanceTimedJobForPet) == (sizeof(void*) == 8 ? 112 : 0x60));

// =============================================================================================
// Guild, social and training camp records

// _GUILD

class CInstanceGuild : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceGuild)
    SR_RECORD_PARTS(CInstanceGuild)

public:
    int              ID;                    // +18
    std::string      Name;                  // +1C
    BYTE             Lvl;                   // +38
    int              GatheredSP;            // +3C
    TIMESTAMP_STRUCT FoundationDate;        // +40
    int              Alliance;              // +50
    std::string      MasterCommentTitle;    // +54
    std::string      MasterComment;         // +70
    int              Booty;                 // +8C
    int              LastCrestRev;          // +90
    int              CurCrestRev;           // +94
    BYTE             MercenaryAttr;         // +98

public:
    virtual void InitData();                                                // 5

    // GuildRecord_Serialize (0x445ca0) / GuildRecord_WriteToMsg (0x445db0) (GuildCommon.cpp):
    // the fields selected by byMask: 1 ID, 2 name, 4 level, 8 gathered SP, 0x10 notice title
    // and text, 0x20 current crest revision, 0x40 mercenary abilities.
    void Serialize(CByteStream* pStream, BYTE byMask) const;
    void WriteToMsg(CMsg* pMsg, BYTE byMask) const;
#ifdef SR_GAMESERVER
    // sub_5CFC20 (mask in bl, record in edi, packet in esi; CGuild::OnInfoChanged; Guild.cpp):
    // the fields of byMask, the same order (stored without the column setters).
    void ReadFromMsg(BYTE byMask, CMsg* pMsg);
#endif
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceGuild InstanceGuildData;

C_ASSERT(FIELD_OFFSET(CInstanceGuild, ID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceGuild, Name) == (sizeof(void*) == 8 ? 48 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceGuild, Lvl) == (sizeof(void*) == 8 ? 80 : 0x38));
C_ASSERT(FIELD_OFFSET(CInstanceGuild, GatheredSP) == (sizeof(void*) == 8 ? 84 : 0x3C));
C_ASSERT(FIELD_OFFSET(CInstanceGuild, FoundationDate) == (sizeof(void*) == 8 ? 88 : 0x40));
C_ASSERT(FIELD_OFFSET(CInstanceGuild, Alliance) == (sizeof(void*) == 8 ? 104 : 0x50));
C_ASSERT(FIELD_OFFSET(CInstanceGuild, MasterCommentTitle) == (sizeof(void*) == 8 ? 112 : 0x54));
C_ASSERT(FIELD_OFFSET(CInstanceGuild, MasterComment) == (sizeof(void*) == 8 ? 144 : 0x70));
C_ASSERT(FIELD_OFFSET(CInstanceGuild, Booty) == (sizeof(void*) == 8 ? 176 : 0x8C));
C_ASSERT(FIELD_OFFSET(CInstanceGuild, LastCrestRev) == (sizeof(void*) == 8 ? 180 : 0x90));
C_ASSERT(FIELD_OFFSET(CInstanceGuild, CurCrestRev) == (sizeof(void*) == 8 ? 184 : 0x94));
C_ASSERT(FIELD_OFFSET(CInstanceGuild, MercenaryAttr) == (sizeof(void*) == 8 ? 188 : 0x98));
C_ASSERT(sizeof(CInstanceGuild) == (sizeof(void*) == 8 ? 192 : 0xA0));

// _GUILDMEMBER

class CInstanceGuildMember : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceGuildMember)
    SR_RECORD_PARTS(CInstanceGuildMember)

public:
    int              GuildID;               // +18
    int              CharID;                // +1C
    std::string      CharName;              // +20
    BYTE             MemberClass;           // +3C
    BYTE             CharLevel;             // +3D
    int              GP_Donation;           // +40
    TIMESTAMP_STRUCT JoinDate;              // +44
    int              Permission;            // +54
    int              Contribution;          // +58
    int              GuildWarKill;          // +5C
    int              GuildWarKilled;        // +60
    std::string      Nickname;              // +64
    int              RefObjID;              // +80
    BYTE             SiegeAuthority;        // +84

public:
    virtual void InitData();                                                // 5

    // GuildMemberRecord_WriteToMsg (0x43f610) / GuildMemberRecord_Serialize (0x445b90)
    // (GuildCommon.cpp): CharID, name, class, level, donation, permission, contribution, war
    // kills / deaths, nickname, RefObjID, siege authority.
    void WriteToMsg(CMsg* pMsg) const;
    void Serialize(CByteStream* pStream) const;
#ifdef SR_GAMESERVER
    // sub_5CF940 (packet in eax, record in edi; CGuildManager::OnMemberJoined; Guild.cpp): the
    // same fields back.
    void ReadFromMsg(CMsg* pMsg);
#endif
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceGuildMember InstanceGuildMemberData;

C_ASSERT(FIELD_OFFSET(CInstanceGuildMember, GuildID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceGuildMember, CharID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceGuildMember, CharName) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceGuildMember, MemberClass) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(FIELD_OFFSET(CInstanceGuildMember, CharLevel) == (sizeof(void*) == 8 ? 81 : 0x3D));
C_ASSERT(FIELD_OFFSET(CInstanceGuildMember, GP_Donation) == (sizeof(void*) == 8 ? 84 : 0x40));
C_ASSERT(FIELD_OFFSET(CInstanceGuildMember, JoinDate) == (sizeof(void*) == 8 ? 88 : 0x44));
C_ASSERT(FIELD_OFFSET(CInstanceGuildMember, Permission) == (sizeof(void*) == 8 ? 104 : 0x54));
C_ASSERT(FIELD_OFFSET(CInstanceGuildMember, Contribution) == (sizeof(void*) == 8 ? 108 : 0x58));
C_ASSERT(FIELD_OFFSET(CInstanceGuildMember, GuildWarKill) == (sizeof(void*) == 8 ? 112 : 0x5C));
C_ASSERT(FIELD_OFFSET(CInstanceGuildMember, GuildWarKilled) == (sizeof(void*) == 8 ? 116 : 0x60));
C_ASSERT(FIELD_OFFSET(CInstanceGuildMember, Nickname) == (sizeof(void*) == 8 ? 120 : 0x64));
C_ASSERT(FIELD_OFFSET(CInstanceGuildMember, RefObjID) == (sizeof(void*) == 8 ? 152 : 0x80));
C_ASSERT(FIELD_OFFSET(CInstanceGuildMember, SiegeAuthority) == (sizeof(void*) == 8 ? 156 : 0x84));
C_ASSERT(sizeof(CInstanceGuildMember) == (sizeof(void*) == 8 ? 160 : 0x88));

// _ALLIEDCLANS

class CInstanceAlliedClan : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceAlliedClan)
    SR_RECORD_PARTS(CInstanceAlliedClan)

public:
    int              ID;                    // +18
    int              Ally[8];               // +1C  Ally1..Ally8
    int              LastCrestRev;          // +3C
    int              CurCrestRev;           // +40

public:
    virtual void InitData();                                                // 5

    // Inlined in InitData: an index outside 0..7 asserts and is used anyway.
    void SetAlly(int nIndex, int nGuildID);
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceAlliedClan InstanceAlliedClanData;

C_ASSERT(FIELD_OFFSET(CInstanceAlliedClan, ID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceAlliedClan, Ally) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceAlliedClan, LastCrestRev) == (sizeof(void*) == 8 ? 76 : 0x3C));
C_ASSERT(FIELD_OFFSET(CInstanceAlliedClan, CurCrestRev) == (sizeof(void*) == 8 ? 80 : 0x40));
C_ASSERT(sizeof(CInstanceAlliedClan) == (sizeof(void*) == 8 ? 88 : 0x48));

// _GUILDWAR

class CInstanceGuildWar : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceGuildWar)
    SR_RECORD_PARTS(CInstanceGuildWar)

public:
    int              ID;                    // +18
    BYTE             WarType;               // +1C
    BYTE             VictoryPointIndex;     // +1D
    int              LodgedGold;            // +20
    TIMESTAMP_STRUCT WarEndTime;            // +24
    int              Guild[2];              // +34  Guild1..Guild2
    int              PointGain[2];          // +3C  PointGain1..PointGain2
    int              Data1;                 // +44
    int              Data2;                 // +48

public:
    virtual void InitData();                                                // 5

    // GuildWarRecord::SetSlotValue (game server 0x5CF790, SR_ShardManager 0x4359D0;
    // GuildCommon.cpp): PointGain[nIndex] (asserts for an index above 1).
    void SetPointGain(DWORD nIndex, int nValue);
#ifdef SR_GAMESERVER
    // sub_5CF7D0 (record in edi, packet in esi; CGuildManager::OnGuildWarBegun; Guild.cpp): ID,
    // the packed end time (0: the six fields 0, the fraction kept), victory point index, lodged
    // gold, the guilds and their points.
    void ReadFromMsg(CMsg* pMsg);
    // sub_5CFD30 (war in eax, packet in esi, value pushed; CGuild::vf08, sub_5CADE0; Guild.cpp):
    // ID, dwSecondsLeft, victory point index, lodged gold, the two guilds and their points.
    void WriteToMsg(CMsg* pMsg, DWORD dwSecondsLeft) const;
#endif
#ifdef SR_SHARDMANAGER
    // GuildWarRecord::Update (SR_ShardManager 0x435a10; Guild.cpp): a new war of dwGuild1
    // against dwGuild2.
    void Update(DWORD dwGuild1, const struct GUILD_WAR_REQUEST& request, DWORD dwGuild2);
    // GuildMember_WriteInfo (SR_ShardManager 0x435c10, misnamed; Guild.cpp): ID, packed end time
    // (0 when unset), victory point index, lodged gold, the two guilds and their points.
    void WriteToMsg(CMsg* pMsg) const;
#endif
};

C_ASSERT(FIELD_OFFSET(CInstanceGuildWar, ID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceGuildWar, WarType) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceGuildWar, VictoryPointIndex) == (sizeof(void*) == 8 ? 45 : 0x1D));
C_ASSERT(FIELD_OFFSET(CInstanceGuildWar, LodgedGold) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceGuildWar, WarEndTime) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceGuildWar, Guild) == (sizeof(void*) == 8 ? 68 : 0x34));
C_ASSERT(FIELD_OFFSET(CInstanceGuildWar, PointGain) == (sizeof(void*) == 8 ? 76 : 0x3C));
C_ASSERT(FIELD_OFFSET(CInstanceGuildWar, Data1) == (sizeof(void*) == 8 ? 84 : 0x44));
C_ASSERT(FIELD_OFFSET(CInstanceGuildWar, Data2) == (sizeof(void*) == 8 ? 88 : 0x48));
C_ASSERT(sizeof(CInstanceGuildWar) == (sizeof(void*) == 8 ? 96 : 0x50));

// _GPHistory

class CInstanceGPHistory : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceGPHistory)
    SR_RECORD_PARTS(CInstanceGPHistory)

public:
    int              ID;                    // +18
    int              GuildID;               // +1C
    TIMESTAMP_STRUCT UsedTime;              // +20
    std::string      CharName;              // +30
    int              UsedGP;                // +4C
    BYTE             Reason;                // +50

public:
    virtual void InitData();                                                // 5

    // GuildGPHistory_WriteToMsg (0x43fa00; GuildCommon.cpp): ID, guild ID, time (time_t),
    // name, GP, reason.
    void WriteToMsg(CMsg* pMsg) const;
#ifdef SR_GAMESERVER
    // sub_5CF600 (packet in eax, record in edi; CGuildManager::OnGPHistoryAdded; Guild.cpp):
    // ID, guild ID, time (time_t, as local time into UsedTime, fraction 0), name, GP, reason.
    void ReadFromMsg(CMsg* pMsg);
    // sub_5D6090 (record in eax, packet pushed; sub_5D1560; GuildMgrCommon.cpp): time (time_t),
    // name, GP, reason; WriteToMsg without the ID and the guild ID.
    void WriteToMsgShort(CMsg* pMsg) const;
#endif
};

C_ASSERT(FIELD_OFFSET(CInstanceGPHistory, ID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceGPHistory, GuildID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceGPHistory, UsedTime) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceGPHistory, CharName) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceGPHistory, UsedGP) == (sizeof(void*) == 8 ? 96 : 0x4C));
C_ASSERT(FIELD_OFFSET(CInstanceGPHistory, Reason) == (sizeof(void*) == 8 ? 100 : 0x50));
C_ASSERT(sizeof(CInstanceGPHistory) == (sizeof(void*) == 8 ? 104 : 0x58));

// _Friend

class CInstanceFriend : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceFriend)
    SR_RECORD_PARTS(CInstanceFriend)

public:
    int              CharID;                // +18
    int              FriendCharID;          // +1C
    std::string      FriendCharName;        // +20
    int              RefObjID;              // +3C

public:
    virtual void InitData();                                                // 5
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceFriend InstanceFriendData;

C_ASSERT(FIELD_OFFSET(CInstanceFriend, CharID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceFriend, FriendCharID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceFriend, FriendCharName) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceFriend, RefObjID) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(sizeof(CInstanceFriend) == (sizeof(void*) == 8 ? 88 : 0x40));

// _Memo

class CInstanceMemo : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceMemo)
    SR_RECORD_PARTS(CInstanceMemo)

public:
    __int64          ID64;                  // +18
    std::string      FromCharName;          // +20
    std::string      Message;               // +3C
    TIMESTAMP_STRUCT Date;                  // +58
    BYTE             Status;                // +68
    int              RefObjID;              // +6C

public:
    virtual void InitData();                                                // 5
};

C_ASSERT(FIELD_OFFSET(CInstanceMemo, ID64) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceMemo, FromCharName) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceMemo, Message) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(FIELD_OFFSET(CInstanceMemo, Date) == (sizeof(void*) == 8 ? 112 : 0x58));
C_ASSERT(FIELD_OFFSET(CInstanceMemo, Status) == (sizeof(void*) == 8 ? 128 : 0x68));
C_ASSERT(FIELD_OFFSET(CInstanceMemo, RefObjID) == (sizeof(void*) == 8 ? 132 : 0x6C));
C_ASSERT(sizeof(CInstanceMemo) == (sizeof(void*) == 8 ? 136 : 0x70));

// _TRAININGCAMP

class CInstanceTrainingCamp : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceTrainingCamp)
    SR_RECORD_PARTS(CInstanceTrainingCamp)

public:
    int              ID;                    // +18
    TIMESTAMP_STRUCT CreationDate;          // +1C
    BYTE             Rank;                  // +2C
    int              GraduateCount;         // +30
    int              EvaluationPoint;       // +34
    TIMESTAMP_STRUCT LatestEvaluationDate;  // +38
    std::string      CommentTitle;          // +48
    std::string      Comment;               // +64

public:
    virtual void InitData();                                                // 5
};

C_ASSERT(FIELD_OFFSET(CInstanceTrainingCamp, ID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCamp, CreationDate) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCamp, Rank) == (sizeof(void*) == 8 ? 60 : 0x2C));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCamp, GraduateCount) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCamp, EvaluationPoint) == (sizeof(void*) == 8 ? 68 : 0x34));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCamp, LatestEvaluationDate) == (sizeof(void*) == 8 ? 72 : 0x38));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCamp, CommentTitle) == (sizeof(void*) == 8 ? 88 : 0x48));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCamp, Comment) == (sizeof(void*) == 8 ? 120 : 0x64));
C_ASSERT(sizeof(CInstanceTrainingCamp) == (sizeof(void*) == 8 ? 152 : 0x80));

// _TRAININGCAMPMEMBER

class CInstanceTrainingCampMember : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceTrainingCampMember)
    SR_RECORD_PARTS(CInstanceTrainingCampMember)

public:
    int              CampID;                // +18
    int              CharID;                // +1C
    int              RefObjID;              // +20
    std::string      CharName;              // +24
    TIMESTAMP_STRUCT JoinDate;              // +40
    BYTE             MemberClass;           // +50
    BYTE             CharJoinedLevel;       // +51
    BYTE             CharCurLevel;          // +52
    BYTE             CharMaxLevel;          // +53
    int              HonorPoint;            // +54

public:
    virtual void InitData();                                                // 5
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceTrainingCampMember InstanceTrainingCampMemberData;

C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampMember, CampID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampMember, CharID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampMember, RefObjID) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampMember, CharName) == (sizeof(void*) == 8 ? 56 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampMember, JoinDate) == (sizeof(void*) == 8 ? 88 : 0x40));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampMember, MemberClass) == (sizeof(void*) == 8 ? 104 : 0x50));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampMember, CharJoinedLevel) == (sizeof(void*) == 8 ? 105 : 0x51));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampMember, CharCurLevel) == (sizeof(void*) == 8 ? 106 : 0x52));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampMember, CharMaxLevel) == (sizeof(void*) == 8 ? 107 : 0x53));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampMember, HonorPoint) == (sizeof(void*) == 8 ? 108 : 0x54));
C_ASSERT(sizeof(CInstanceTrainingCampMember) == (sizeof(void*) == 8 ? 112 : 0x58));

// _TRAININGCAMPHONORRANK

class CInstanceTrainingCampHonorRank : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceTrainingCampHonorRank)
    SR_RECORD_PARTS(CInstanceTrainingCampHonorRank)

public:
    int              Ranking;               // +18
    int              CampID;                // +1C
    BYTE             Rank;                  // +20

public:
    virtual void InitData();                                                // 5
};

C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampHonorRank, Ranking) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampHonorRank, CampID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampHonorRank, Rank) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(sizeof(CInstanceTrainingCampHonorRank) == (sizeof(void*) == 8 ? 56 : 0x28));

// _TRAININGCAMPBUFFSTATUS

class CInstanceTrainingCampBuffStatus : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceTrainingCampBuffStatus)
    SR_RECORD_PARTS(CInstanceTrainingCampBuffStatus)

public:
    int              CampID;                // +18
    int              RecipientCharID;       // +1C
    int              BuffSlotIdx;           // +20
    int              DonorCharID;           // +24
    TIMESTAMP_STRUCT StartingTime;          // +28
    int              RemainBuffPoint;       // +38
    BYTE             BuffType;              // +3C

public:
    virtual void InitData();                                                // 5
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceTrainingCampBuffStatus InstanceTrainingCampBuffStatusData;

C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampBuffStatus, CampID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampBuffStatus, RecipientCharID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampBuffStatus, BuffSlotIdx) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampBuffStatus, DonorCharID) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampBuffStatus, StartingTime) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampBuffStatus, RemainBuffPoint) == (sizeof(void*) == 8 ? 72 : 0x38));
C_ASSERT(FIELD_OFFSET(CInstanceTrainingCampBuffStatus, BuffType) == (sizeof(void*) == 8 ? 76 : 0x3C));
C_ASSERT(sizeof(CInstanceTrainingCampBuffStatus) == (sizeof(void*) == 8 ? 80 : 0x40));

// =============================================================================================
// Siege fortress records

// _SiegeFortress

class CInstanceSiegeFortress : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceSiegeFortress)
    SR_RECORD_PARTS(CInstanceSiegeFortress)

public:
    int              FortressID;            // +18
    int              GuildID;               // +1C
    short            TaxRatio;              // +20
    __int64          Tax;                   // +28
    BYTE             NPCHired;              // +30
    int              TempGuildID;           // +34
    std::string      Introduction;          // +38
    TIMESTAMP_STRUCT CreatedDungeonTime;    // +54
    BYTE             CreatedDungeonCount;   // +64
    BYTE             IntroductionModificationPermission;// +65

public:
    virtual void InitData();                                                // 5
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceSiegeFortress InstanceSiegeFortressData;

C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortress, FortressID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortress, GuildID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortress, TaxRatio) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortress, Tax) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortress, NPCHired) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortress, TempGuildID) == (sizeof(void*) == 8 ? 68 : 0x34));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortress, Introduction) == (sizeof(void*) == 8 ? 72 : 0x38));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortress, CreatedDungeonTime) == (sizeof(void*) == 8 ? 104 : 0x54));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortress, CreatedDungeonCount) == (sizeof(void*) == 8 ? 120 : 0x64));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortress, IntroductionModificationPermission) == (sizeof(void*) == 8 ? 121 : 0x65));
C_ASSERT(sizeof(CInstanceSiegeFortress) == (sizeof(void*) == 8 ? 128 : 0x68));

// _SiegeFortressObject
struct InstanceSiegeFortressObjectData
{
    int              ID;                    // +20
    int              FortressID;            // +24
    int              OwnerGuildID;          // +28
    int              RefObjID;              // +2C
    int              HP;                    // +30
    short            Region;                // +34
    float            PosX;                  // +38
    float            PosY;                  // +3C
    float            PosZ;                  // +40
    float            Direction;             // +44
    BYTE             OwnerLevel;            // +48
};

class CInstanceSiegeFortressObject : public CInstanceChar
{
    SR_RECORD_MEMBERS(CInstanceSiegeFortressObject)
    SR_RECORD_PARTS(CInstanceSiegeFortressObject)

public:
    int              ID;                    // +20
    int              FortressID;            // +24
    int              OwnerGuildID;          // +28
    int              RefObjID;              // +2C
    int              HP;                    // +30
    short            Region;                // +34
    float            PosX;                  // +38
    float            PosY;                  // +3C
    float            PosZ;                  // +40
    float            Direction;             // +44
    BYTE             OwnerLevel;            // +48

    // The columns as their struct (the same members in the same order).
    const InstanceSiegeFortressObjectData& Columns() const
    {
        return *reinterpret_cast<const InstanceSiegeFortressObjectData*>(&ID);
    }

public:
    virtual void InitData();                                                // 5
    // 0x525460 (shared)
    virtual void ResolveRefObj();                                           // 9
    virtual void Write(CByteStream* pStream, int nMode);                    // 10
    // 0x525430 (shared): the code name of the reference object.
    virtual const char* GetName();                                          // 11
    // 0x5235c0 (shared)
    virtual BYTE GetLevel();                                                // 12
    // 0x524f30 / 0x525690 (shared): HP, no MP.
    virtual int GetHP();                                                    // 14
    virtual int GetMP();                                                    // 15
    virtual void SetHP(int nHP);                                            // 16
    // 0x41a890 (shared empty function)
    virtual void SetMP(int nMP);                                            // 17

public:
    // Former free functions (R4b, CInstanceSiegeFortressObject placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // sub_4CECA0 (record in eax, HP in ecx; sub_6232C0): the HP column of the record (group 2).
    void SetHPColumn(int nHP);                              // 0x4CECA0
    // Column setters of SR_GameServer (value in eax, record in ecx; sub_6232C0; defined in
    // SR_GameServer/SiegeFortressCommon.cpp): groups 0 / 1, so no dirty bit. eax: the value.
    void SetOwnerLevelColumn(BYTE byOwnerLevel);            // 0x627930
    void SetRefObjIDColumn(int nRefObjID);                  // 0x627950
    void SetIDColumn(int nID);                              // 0x627970
    void SetFortressIDColumn(int nFortressID);              // 0x6279B0
};

C_ASSERT(sizeof(CInstanceSiegeFortressObject) - FIELD_OFFSET(CInstanceSiegeFortressObject, ID) - sizeof(InstanceSiegeFortressObjectData) < 8);

C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressObject, ID) == (sizeof(void*) == 8 ? 56 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressObject, FortressID) == (sizeof(void*) == 8 ? 60 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressObject, OwnerGuildID) == (sizeof(void*) == 8 ? 64 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressObject, RefObjID) == (sizeof(void*) == 8 ? 68 : 0x2C));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressObject, HP) == (sizeof(void*) == 8 ? 72 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressObject, Region) == (sizeof(void*) == 8 ? 76 : 0x34));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressObject, PosX) == (sizeof(void*) == 8 ? 80 : 0x38));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressObject, PosY) == (sizeof(void*) == 8 ? 84 : 0x3C));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressObject, PosZ) == (sizeof(void*) == 8 ? 88 : 0x40));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressObject, Direction) == (sizeof(void*) == 8 ? 92 : 0x44));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressObject, OwnerLevel) == (sizeof(void*) == 8 ? 96 : 0x48));
C_ASSERT(sizeof(CInstanceSiegeFortressObject) == (sizeof(void*) == 8 ? 104 : 0x50));

// _SIEGEFORTRESSSTRUCT
struct InstanceSiegeFortressStructData
{
    int              FortressID;            // +20
    int              OwnerGuildID;          // +24
    int              RefEventStructID;      // +28
    int              RefObjID;              // +2C
    int              HP;                    // +30
    TIMESTAMP_STRUCT MakeDate;              // +34
    short            State;                 // +44
};

class CInstanceSiegeFortressStruct : public CInstanceChar
{
    SR_RECORD_MEMBERS(CInstanceSiegeFortressStruct)
    SR_RECORD_PARTS(CInstanceSiegeFortressStruct)

public:
    int              FortressID;            // +20
    int              OwnerGuildID;          // +24
    int              RefEventStructID;      // +28
    int              RefObjID;              // +2C
    int              HP;                    // +30
    TIMESTAMP_STRUCT MakeDate;              // +34
    short            State;                 // +44

    // The columns as their struct (the same members in the same order).
    const InstanceSiegeFortressStructData& Columns() const
    {
        return *reinterpret_cast<const InstanceSiegeFortressStructData*>(&FortressID);
    }

public:
    virtual void InitData();                                                // 5
    // 0x525460 (shared)
    virtual void ResolveRefObj();                                           // 9
    virtual void Write(CByteStream* pStream, int nMode);                    // 10
    // 0x525430 (shared): the code name of the reference object.
    virtual const char* GetName();                                          // 11
    // 0x5235c0 (shared)
    virtual BYTE GetLevel();                                                // 12
    // 0x524f30 / 0x525690 (shared): HP, no MP.
    virtual int GetHP();                                                    // 14
    virtual int GetMP();                                                    // 15
    virtual void SetHP(int nHP);                                            // 16
    // 0x41a890 (shared empty function)
    virtual void SetMP(int nMP);                                            // 17
    virtual short GetState();                                               // 18
    virtual void SetState(BYTE byState);                                    // 19

public:
    // Former free functions (R4b, CInstanceSiegeFortressStruct placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // sub_4D17F0 (record in eax, state in cx; CGObjSiegeStruct::SetState, sub_6232C0): the State
    // column of a siege fortress structure record (update group 3). It lies after the siege
    // structure code, between CGObjSiegeStruct's CBase slot 1 and CGObjCOS.
    void SetStateColumn(short nState);                      // 0x4D17F0
    // Column setters of SR_GameServer (sub_6232C0; defined in
    // SR_GameServer/SiegeFortressCommon.cpp).
    // sub_6277E0 (record in eax, the timestamp by value): MakeDate (group 3).
    void SetMakeDateColumn(TIMESTAMP_STRUCT tsMakeDate);    // 0x6277E0
    // sub_627890 (value in eax, record in ecx): RefObjID (group 0, no dirty bit).
    void SetRefObjIDColumn(int nRefObjID);                  // 0x627890
    // sub_6278D0 (record in eax, value in ecx): OwnerGuildID (group 3).
    void SetOwnerGuildIDColumn(int nOwnerGuildID);          // 0x6278D0
};

C_ASSERT(sizeof(CInstanceSiegeFortressStruct) - FIELD_OFFSET(CInstanceSiegeFortressStruct, FortressID) - sizeof(InstanceSiegeFortressStructData) < 8);

C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressStruct, FortressID) == (sizeof(void*) == 8 ? 56 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressStruct, OwnerGuildID) == (sizeof(void*) == 8 ? 60 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressStruct, RefEventStructID) == (sizeof(void*) == 8 ? 64 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressStruct, RefObjID) == (sizeof(void*) == 8 ? 68 : 0x2C));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressStruct, HP) == (sizeof(void*) == 8 ? 72 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressStruct, MakeDate) == (sizeof(void*) == 8 ? 76 : 0x34));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressStruct, State) == (sizeof(void*) == 8 ? 92 : 0x44));
C_ASSERT(sizeof(CInstanceSiegeFortressStruct) == (sizeof(void*) == 8 ? 96 : 0x48));

// _SiegeFortressItemForge

class CInstanceSiegeFortressItemForge : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceSiegeFortressItemForge)
    SR_RECORD_PARTS(CInstanceSiegeFortressItemForge)

public:
    int              FortressID;            // +18
    int              ItemRefID;             // +1C
    short            Amount;                // +20
    BYTE             Finished;              // +22
    TIMESTAMP_STRUCT StartDate;             // +24
    TIMESTAMP_STRUCT FinishDate;            // +34

public:
    virtual void InitData();                                                // 5
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceSiegeFortressItemForge InstanceSiegeFortressItemForgeData;

C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressItemForge, FortressID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressItemForge, ItemRefID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressItemForge, Amount) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressItemForge, Finished) == (sizeof(void*) == 8 ? 50 : 0x22));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressItemForge, StartDate) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressItemForge, FinishDate) == (sizeof(void*) == 8 ? 68 : 0x34));
C_ASSERT(sizeof(CInstanceSiegeFortressItemForge) == (sizeof(void*) == 8 ? 88 : 0x48));

// _SiegeFortressRequest

class CInstanceSiegeFortressRequest : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceSiegeFortressRequest)
    SR_RECORD_PARTS(CInstanceSiegeFortressRequest)

public:
    int              FortressID;            // +18
    int              GuildID;               // +1C
    BYTE             RequestType;           // +20

public:
    virtual void InitData();                                                // 5
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceSiegeFortressRequest InstanceSiegeFortressRequestData;

C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressRequest, FortressID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressRequest, GuildID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressRequest, RequestType) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(sizeof(CInstanceSiegeFortressRequest) == (sizeof(void*) == 8 ? 56 : 0x28));

// _SiegeFortressBattleRecord

class CInstanceSiegeFortressBattleRecord : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceSiegeFortressBattleRecord)
    SR_RECORD_PARTS(CInstanceSiegeFortressBattleRecord)

public:
    int              FortressID;            // +18
    int              CharID;                // +1C
    int              KillCount;             // +20
    int              KilledCount;           // +24
    TIMESTAMP_STRUCT RankUpDate;            // +28
    BYTE             CurRank;               // +38

public:
    virtual void InitData();                                                // 5
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceSiegeFortressBattleRecord InstanceSiegeFortressBattleRecordData;

C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressBattleRecord, FortressID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressBattleRecord, CharID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressBattleRecord, KillCount) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressBattleRecord, KilledCount) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressBattleRecord, RankUpDate) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressBattleRecord, CurRank) == (sizeof(void*) == 8 ? 72 : 0x38));
C_ASSERT(sizeof(CInstanceSiegeFortressBattleRecord) == (sizeof(void*) == 8 ? 80 : 0x40));

// _SiegeFortressStoneState

class CInstanceSiegeFortressStoneState : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceSiegeFortressStoneState)
    SR_RECORD_PARTS(CInstanceSiegeFortressStoneState)

public:
    int              FortressID;            // +18
    int              GuildID;               // +1C
    int              AccumulateDamage;      // +20

public:
    virtual void InitData();                                                // 5
};

// The column struct of the earlier rewrite is the record itself.
typedef CInstanceSiegeFortressStoneState InstanceSiegeFortressStoneStateData;

C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressStoneState, FortressID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressStoneState, GuildID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceSiegeFortressStoneState, AccumulateDamage) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(sizeof(CInstanceSiegeFortressStoneState) == (sizeof(void*) == 8 ? 56 : 0x28));

// =============================================================================================
// Market, event and log records

// _OpenMarket

class CInstanceOpenMarket : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceOpenMarket)
    SR_RECORD_PARTS(CInstanceOpenMarket)

public:
    int              JID;                   // +18
    int              PersnalID;             // +1C
    std::string      CharName16;            // +20
    BYTE             Status;                // +3C
    int              RefItemID;             // +40
    int              TidGroupID;            // +44
    BYTE             ItemClass;             // +48
    __int64          ItemID;                // +50
    int              SellCnt;               // +58
    TIMESTAMP_STRUCT RegDate;               // +5C
    TIMESTAMP_STRUCT EndDate;               // +6C
    __int64          Price;                 // +80
    __int64          Deposit;               // +88
    __int64          SellFee;               // +90
    int              UseCash;               // +98
    __int64          Serial64;              // +A0

public:
    virtual void InitData();                                                // 5
};

C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, JID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, PersnalID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, CharName16) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, Status) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, RefItemID) == (sizeof(void*) == 8 ? 84 : 0x40));
C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, TidGroupID) == (sizeof(void*) == 8 ? 88 : 0x44));
C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, ItemClass) == (sizeof(void*) == 8 ? 92 : 0x48));
C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, ItemID) == (sizeof(void*) == 8 ? 96 : 0x50));
C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, SellCnt) == (sizeof(void*) == 8 ? 104 : 0x58));
C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, RegDate) == (sizeof(void*) == 8 ? 108 : 0x5C));
C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, EndDate) == (sizeof(void*) == 8 ? 124 : 0x6C));
C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, Price) == (sizeof(void*) == 8 ? 144 : 0x80));
C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, Deposit) == (sizeof(void*) == 8 ? 152 : 0x88));
C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, SellFee) == (sizeof(void*) == 8 ? 160 : 0x90));
C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, UseCash) == (sizeof(void*) == 8 ? 168 : 0x98));
C_ASSERT(FIELD_OFFSET(CInstanceOpenMarket, Serial64) == (sizeof(void*) == 8 ? 176 : 0xA0));
C_ASSERT(sizeof(CInstanceOpenMarket) == (sizeof(void*) == 8 ? 184 : 0xA8));

// _FleaMarketNetwork

class CInstanceFleaMarketNetwork : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceFleaMarketNetwork)
    SR_RECORD_PARTS(CInstanceFleaMarketNetwork)

public:
    BYTE             AbleOpen;              // +18
    int              CharID;                // +1C
    BYTE             Slot;                  // +20
    int              TidGroupID;            // +24
    BYTE             ItemClass;             // +28
    int              ItemCount;             // +2C
    BYTE             MakeZone;              // +30
    __int64          Cash;                  // +38

public:
    virtual void InitData();                                                // 5
};

C_ASSERT(FIELD_OFFSET(CInstanceFleaMarketNetwork, AbleOpen) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceFleaMarketNetwork, CharID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceFleaMarketNetwork, Slot) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceFleaMarketNetwork, TidGroupID) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(FIELD_OFFSET(CInstanceFleaMarketNetwork, ItemClass) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstanceFleaMarketNetwork, ItemCount) == (sizeof(void*) == 8 ? 60 : 0x2C));
C_ASSERT(FIELD_OFFSET(CInstanceFleaMarketNetwork, MakeZone) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceFleaMarketNetwork, Cash) == (sizeof(void*) == 8 ? 72 : 0x38));
C_ASSERT(sizeof(CInstanceFleaMarketNetwork) == (sizeof(void*) == 8 ? 80 : 0x40));

// _ShopItemStockQuantity

class CInstanceShopItemStockQuantity : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceShopItemStockQuantity)
    SR_RECORD_PARTS(CInstanceShopItemStockQuantity)

public:
    BYTE             Service;               // +18
    int              Country;               // +1C
    std::string      RefShopGroupCodeName;  // +20
    std::string      RefPackageItemCodeName;// +3C
    short            ConstStockQuantity;    // +58
    short            StockQuantity;         // +5A

public:
    virtual void InitData();                                                // 5
};

C_ASSERT(FIELD_OFFSET(CInstanceShopItemStockQuantity, Service) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceShopItemStockQuantity, Country) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceShopItemStockQuantity, RefShopGroupCodeName) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceShopItemStockQuantity, RefPackageItemCodeName) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(FIELD_OFFSET(CInstanceShopItemStockQuantity, ConstStockQuantity) == (sizeof(void*) == 8 ? 112 : 0x58));
C_ASSERT(FIELD_OFFSET(CInstanceShopItemStockQuantity, StockQuantity) == (sizeof(void*) == 8 ? 114 : 0x5A));
C_ASSERT(sizeof(CInstanceShopItemStockQuantity) == (sizeof(void*) == 8 ? 120 : 0x60));

// _ServerEvent

class CInstanceServerEvent : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceServerEvent)
    SR_RECORD_PARTS(CInstanceServerEvent)

public:
    int              ID;                    // +18
    int              CompletionValue;       // +1C
    int              AchievementCondition;  // +20
    int              ProgressCount;         // +24

public:
    virtual void InitData();                                                // 5
};

C_ASSERT(FIELD_OFFSET(CInstanceServerEvent, ID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceServerEvent, CompletionValue) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceServerEvent, AchievementCondition) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(FIELD_OFFSET(CInstanceServerEvent, ProgressCount) == (sizeof(void*) == 8 ? 52 : 0x24));
C_ASSERT(sizeof(CInstanceServerEvent) == (sizeof(void*) == 8 ? 56 : 0x28));

// _ServerEventReward

class CInstanceServerEventReward : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceServerEventReward)
    SR_RECORD_PARTS(CInstanceServerEventReward)

public:
    int              ServerEventID;         // +18
    int              RewardID;              // +1C
    int              RemainRewardTime;      // +20

public:
    virtual void InitData();                                                // 5

    // 0x525b70 (SetValue_32 of the analysis)
};

C_ASSERT(FIELD_OFFSET(CInstanceServerEventReward, ServerEventID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceServerEventReward, RewardID) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceServerEventReward, RemainRewardTime) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(sizeof(CInstanceServerEventReward) == (sizeof(void*) == 8 ? 56 : 0x28));

// _LOGEVENTCHAR

class CInstanceLogChar : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceLogChar)
    SR_RECORD_PARTS(CInstanceLogChar)

public:
    TIMESTAMP_STRUCT EventTime;             // +18
    int              EventID;               // +28
    int              Data1;                 // +2C
    int              Data2;                 // +30
    std::string      EventPos;              // +34
    std::string      strDesc;               // +50
};

C_ASSERT(FIELD_OFFSET(CInstanceLogChar, EventTime) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceLogChar, EventID) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstanceLogChar, Data1) == (sizeof(void*) == 8 ? 60 : 0x2C));
C_ASSERT(FIELD_OFFSET(CInstanceLogChar, Data2) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceLogChar, EventPos) == (sizeof(void*) == 8 ? 72 : 0x34));
C_ASSERT(FIELD_OFFSET(CInstanceLogChar, strDesc) == (sizeof(void*) == 8 ? 104 : 0x50));
C_ASSERT(sizeof(CInstanceLogChar) == (sizeof(void*) == 8 ? 136 : 0x70));

// _LOGEVENTITEM

class CInstanceLogItem : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceLogItem)
    SR_RECORD_PARTS(CInstanceLogItem)

public:
    TIMESTAMP_STRUCT EventTime;             // +18
    int              ItemRefID;             // +28
    int              dwData;                // +2C
    BYTE             TargetStorage;         // +30
    BYTE             Operation;             // +31
    BYTE             Slot_From;             // +32
    BYTE             Slot_To;               // +33
    std::string      EventPos;              // +34
    std::string      strDesc;               // +50
    __int64          Serial64;              // +70
    __int64          Gold;                  // +78
};

C_ASSERT(FIELD_OFFSET(CInstanceLogItem, EventTime) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceLogItem, ItemRefID) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(FIELD_OFFSET(CInstanceLogItem, dwData) == (sizeof(void*) == 8 ? 60 : 0x2C));
C_ASSERT(FIELD_OFFSET(CInstanceLogItem, TargetStorage) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceLogItem, Operation) == (sizeof(void*) == 8 ? 65 : 0x31));
C_ASSERT(FIELD_OFFSET(CInstanceLogItem, Slot_From) == (sizeof(void*) == 8 ? 66 : 0x32));
C_ASSERT(FIELD_OFFSET(CInstanceLogItem, Slot_To) == (sizeof(void*) == 8 ? 67 : 0x33));
C_ASSERT(FIELD_OFFSET(CInstanceLogItem, EventPos) == (sizeof(void*) == 8 ? 72 : 0x34));
C_ASSERT(FIELD_OFFSET(CInstanceLogItem, strDesc) == (sizeof(void*) == 8 ? 104 : 0x50));
C_ASSERT(FIELD_OFFSET(CInstanceLogItem, Serial64) == (sizeof(void*) == 8 ? 136 : 0x70));
C_ASSERT(FIELD_OFFSET(CInstanceLogItem, Gold) == (sizeof(void*) == 8 ? 144 : 0x78));
C_ASSERT(sizeof(CInstanceLogItem) == (sizeof(void*) == 8 ? 152 : 0x80));

// _LOGEVENTSIEGEFORTRESS

class CInstanceLogSiegeFortress : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceLogSiegeFortress)
    SR_RECORD_PARTS(CInstanceLogSiegeFortress)

public:
    int              FortressID;            // +18
    TIMESTAMP_STRUCT EventTime;             // +1C
    int              EventID;               // +2C
    int              CharID;                // +30
    int              Data1;                 // +34
    int              Data2;                 // +38
    std::string      strDesc;               // +3C
};

C_ASSERT(FIELD_OFFSET(CInstanceLogSiegeFortress, FortressID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceLogSiegeFortress, EventTime) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceLogSiegeFortress, EventID) == (sizeof(void*) == 8 ? 60 : 0x2C));
C_ASSERT(FIELD_OFFSET(CInstanceLogSiegeFortress, CharID) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceLogSiegeFortress, Data1) == (sizeof(void*) == 8 ? 68 : 0x34));
C_ASSERT(FIELD_OFFSET(CInstanceLogSiegeFortress, Data2) == (sizeof(void*) == 8 ? 72 : 0x38));
C_ASSERT(FIELD_OFFSET(CInstanceLogSiegeFortress, strDesc) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(sizeof(CInstanceLogSiegeFortress) == (sizeof(void*) == 8 ? 112 : 0x58));

// _LOGSERVEREVENT

class CInstanceLogServerEvent : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceLogServerEvent)
    SR_RECORD_PARTS(CInstanceLogServerEvent)

public:
    int              ID;                    // +18
    TIMESTAMP_STRUCT EventTime;             // +1C
    int              ServerEventID;         // +2C
    int              LogType;               // +30
    std::string      strDesc;               // +34
};

C_ASSERT(FIELD_OFFSET(CInstanceLogServerEvent, ID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceLogServerEvent, EventTime) == (sizeof(void*) == 8 ? 44 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceLogServerEvent, ServerEventID) == (sizeof(void*) == 8 ? 60 : 0x2C));
C_ASSERT(FIELD_OFFSET(CInstanceLogServerEvent, LogType) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(FIELD_OFFSET(CInstanceLogServerEvent, strDesc) == (sizeof(void*) == 8 ? 72 : 0x34));
C_ASSERT(sizeof(CInstanceLogServerEvent) == (sizeof(void*) == 8 ? 104 : 0x50));

// _LogSchedule

class CInstanceLogSchedule : public CDBRecord
{
    SR_RECORD_MEMBERS(CInstanceLogSchedule)
    SR_RECORD_PARTS(CInstanceLogSchedule)

public:
    int              ID;                    // +18
    std::string      ServerType;            // +1C
    int              ServerBodyID;          // +38
    std::string      ScheduleDefine;        // +3C
    int              ScheduleIdx;           // +58
    std::string      Type;                  // +5C
    TIMESTAMP_STRUCT OccureTime;            // +78
};

C_ASSERT(FIELD_OFFSET(CInstanceLogSchedule, ID) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(FIELD_OFFSET(CInstanceLogSchedule, ServerType) == (sizeof(void*) == 8 ? 48 : 0x1C));
C_ASSERT(FIELD_OFFSET(CInstanceLogSchedule, ServerBodyID) == (sizeof(void*) == 8 ? 80 : 0x38));
C_ASSERT(FIELD_OFFSET(CInstanceLogSchedule, ScheduleDefine) == (sizeof(void*) == 8 ? 88 : 0x3C));
C_ASSERT(FIELD_OFFSET(CInstanceLogSchedule, ScheduleIdx) == (sizeof(void*) == 8 ? 120 : 0x58));
C_ASSERT(FIELD_OFFSET(CInstanceLogSchedule, Type) == (sizeof(void*) == 8 ? 128 : 0x5C));
C_ASSERT(FIELD_OFFSET(CInstanceLogSchedule, OccureTime) == (sizeof(void*) == 8 ? 160 : 0x78));
C_ASSERT(sizeof(CInstanceLogSchedule) == (sizeof(void*) == 8 ? 176 : 0x88));
