#pragma once

#include <winsock2.h>
#include <windows.h>

#include <list>
#include <string>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/RefData/InstanceRecords.h"
#include "ServerCommon/PoolObject.h"

class CMsg;

// The client configuration of a player (_ClientConfig rows of the character): config type 0 is
// one value, type 1 the quick slots (one row per slot), types 11 .. 14 four option values. The
// object is a member of the player (the CGObjPC slots 212 / 214 / 320 load, release and save
// it); the values sent to the client are copies of the record columns.

// The pooled quick slot (15 bytes, RTTI _QuickSlotData). The member pointer of the pool's init
// function has the multiple-inheritance size (8 bytes): every member of the pool after it is
// 4 bytes further than in the other pools (items per block +0x0C, name +0x44 of 0xCC3F00).
// The RTTI has one base, _QuickSlot (class hierarchy descriptor 0xB52D88, base class
// descriptor 0xB52DA4: mdisp 4), a struct without virtual functions under the vfptr. With that
// one base VC2005 /vmb still picks the 4-byte representation, and a __multiple_inheritance
// declaration is rejected (C2292). BUILD: the pool fields are a second base
// (_QuickSlotPoolState) so that the best case is multiple_inheritance (8 bytes) with the same
// layout; only the RTTI differs from the original (work\BUILD_log.txt).
#pragma pack(push, 1)
struct _QuickSlot
{
    BYTE                    m_bySlotSeq;    // +04 SlotSeq of the record
    BYTE                    m_bySlotType;   // +05
    DWORD                   m_dwData;       // +06
};

struct _QuickSlotPoolState
{
    BYTE                    m_bInUse;       // +0A
    CInstanceClientConfig*  m_pRecord;      // +0B
};

struct _QuickSlotData : public _QuickSlot, public _QuickSlotPoolState
{
    // Inlined in CChunkAllocatorST::AllocItemBlock (0x408e70): m_bInUse is not set.
    _QuickSlotData()
    {
        m_bySlotSeq = 0;
        m_bySlotType = 0;
        m_dwData = 0;
        m_pRecord = NULL;
    }

    // _QuickSlotData::vf00 (0x407890): back to the pool.
    virtual void Release();                                                 // 0

    // The reset of Release / the free (0x407860) before the slot goes back to the pool.
    void ResetForPool()
    {
        m_bySlotSeq = 0;
        m_bySlotType = 0;
        m_dwData = 0;
        m_pRecord = NULL;
    }

    // +04 .. +09 _QuickSlot: m_bySlotSeq, m_bySlotType, m_dwData
    // +0A .. +0E _QuickSlotPoolState: m_bInUse, m_pRecord

    // 0xCC3F00 (dynamic initializer 0x408640, atexit 0x408710).
    static CChunkAllocatorST<_QuickSlotData> s_Pool;
};

// An option value of config types 11 .. 13 (a WORD) / 14 (a BYTE) and its record.
struct ClientConfigOptionW
{
    WORD                    wValue;         // +0
    CInstanceClientConfig*  pRecord;        // +2
};

struct ClientConfigOptionB
{
    BYTE                    byValue;        // +0
    CInstanceClientConfig*  pRecord;        // +1
};
#pragma pack(pop)

C_ASSERT(sizeof(_QuickSlotData) == 0x0F);
C_ASSERT(sizeof(CChunkAllocatorST<_QuickSlotData>::PFN_INIT) == 8);
C_ASSERT(FIELD_OFFSET(CChunkAllocatorST<_QuickSlotData>, m_nItemsPerBlock) == 0x0C);
C_ASSERT(FIELD_OFFSET(CChunkAllocatorST<_QuickSlotData>, m_strName) == 0x44);

typedef std::vector<_QuickSlotData*> QuickSlotVector;
typedef std::list<CInstanceClientConfig*> ClientConfigRecordList;
typedef std::list<std::string> SqlStatementList;

// Instantiated here with the default packing (16 bytes), before the packed class below.
C_ASSERT(sizeof(QuickSlotVector) == 16);

enum
{
    CLIENT_CONFIG_VALUE         = 0,
    CLIENT_CONFIG_QUICKSLOT     = 1,
    CLIENT_CONFIG_OPTION_FIRST  = 11,   // 11, 12, 13: WORD values; 14: a BYTE value
    CLIENT_CONFIG_OPTION_LAST   = 14,

    // The CInstanceClientConfig slot of the instance tables of g_pShardDB.
    SHARD_TABLE_CLIENT_CONFIG   = 0x21,
};

#pragma pack(push, 1)
class CPCClientConfig
{
public:
    // sub_4DD800 (CGObjPC::ctor): every value and record pointer 0.
    CPCClientConfig();
    // sub_4DD880 (CGObjPC::dtor): ReleaseRecords, then the quick slot vector is freed.
    ~CPCClientConfig();

    // sub_407BE0 (CGObjPC::vf212): takes the rows of the character out of the list (the list is
    // emptied, the records are kept). dwCharID is only logged.
    void Load(ClientConfigRecordList* pList, DWORD dwCharID);
    // sub_408120 (CGObjPC::vf214): returns every record to the _ClientConfig table and clears
    // the values; without database it only asserts on what is still held.
    void ReleaseRecords();
    // sub_4082B0 (CGObjPC::vf320): the UPDATE statements of every record (sub_408330 each).
    void CollectUpdates(SqlStatementList* pList);
    // sub_4078D0 (sub_4F0E80): the configuration into the stream 0xCD3A80: the value (as a
    // BYTE), the count and the set quick slots (seq, type, data), the three WORD options and
    // the BYTE option.
    void Serialize();

    // sub_407D80 (handler sub_518C20): the BYTE value from the request, every quick slot and
    // every option back to 0.
    void Reset(CMsg* pMsg);
    // sub_407E00 (handler sub_518C20): BYTE seq, BYTE type, DWORD data for one quick slot.
    void OnSetQuickSlot(CMsg* pMsg);
    // sub_407EE0 (handler sub_518C20): the three WORD options and the BYTE option.
    void OnSetOptions(CMsg* pMsg);

private:
    // sub_407CE0: a quick slot from the pool for the record (asserts and returns without one).
    void AddQuickSlot(CInstanceClientConfig* pRecord);
    // sub_407D30: the option of config type nType (11 .. 14) and its record.
    void SetOption(CInstanceClientConfig* pRecord, int nType);
    // sub_4084B0: the slot and its record (SlotType, Data, then the update group once more).
    void SetQuickSlot(BYTE bySeq, BYTE bySlotType, DWORD dwData);
    // sub_408070
    void ResetQuickSlots();
    // The tail 0x4080b0 of sub_407D80.
    void ResetOptions();

public:
    DWORD                   m_dwValue;          // +00 config type 0
    CInstanceClientConfig*  m_pValueRecord;     // +04
    QuickSlotVector         m_vecQuickSlot;     // +08
    ClientConfigOptionW     m_aOptionW[3];      // +18 / +1E / +24 config types 11 / 12 / 13
    ClientConfigOptionB     m_OptionB;          // +2A config type 14
};
#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(CPCClientConfig, m_vecQuickSlot) == 0x08);
C_ASSERT(FIELD_OFFSET(CPCClientConfig, m_aOptionW) == 0x18);
C_ASSERT(FIELD_OFFSET(CPCClientConfig, m_OptionB) == 0x2A);
C_ASSERT(sizeof(CPCClientConfig) == 0x2F);

// sub_408330: the UPDATE statement of all dirty groups of the record, appended to the list when
// there is one; nothing for a NULL record.
void ClientConfig_AppendUpdate(SqlStatementList* pList, CInstanceClientConfig* pRecord);

// 0xCD3A80: the stream the player data is serialised into, a CMsgStream (InstanceItem.h; its
// +0x14 0xCD3A94 is the attached packet / buffer). Defined in GObjPC.cpp.
class CMsgStream;
extern CMsgStream g_PCDataStream;
