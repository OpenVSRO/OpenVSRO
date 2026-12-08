#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSLib/DB/Database.h"
#include "SR_GameServer/Object/GObj.h"
#include "GameTime.h"

class CGItem;

// The items of a player's entry of PCData::m_mapItemEntry (the mapped part of the 0x38-byte tree
// node: vector +18, list +28).
struct PCDATA_ITEM_ENTRY
{
    std::vector<DWORD>  vecValue;   // +00
    CDBRecordList       listItem;   // +10 slot 4 (CInstanceItem)
};

C_ASSERT(sizeof(PCDATA_ITEM_ENTRY) == 0x1C);

// The character data of a player (RTTI PCData, 0xF0 bytes: AQ_CharDataLoader embeds it at +0x40
// before its list +0x130).
struct PCData : public CharData
{
public:
    typedef std::vector<CharData>                       CharDataVector;
    typedef std::map<__int64, PCDATA_ITEM_ENTRY>        ItemEntryMap;

    // PCData::ctor (0x44b100, __stdcall): the members, then the gold and the chest info; the
    // trijob and safe trade pointers are not set.
    PCData();
    // PCData::dtor (0x44abf0, deleting vf00 0x44ad50): Release, then the members.
    virtual ~PCData();                                                      // 0

    // PCData::vf01 (0x44ad70): CharData::Clear, then the lists +6C / +78 / +84 / +9C, the
    // vector, the gold, the chest info, the map and the list +E4 (the static avatar and client
    // config lists and the trijob / safe trade pointers stay).
    virtual void Clear();                                                   // 1
    // PCData::vf02 (0x431080): with a shard database CharData::Release, then the player's own
    // records and lists.
    virtual void Release();                                                 // 2
    // PCData::vf03 (0x44ae90): CharData::IsEmpty's checks plus the skill and mastery lists and
    // the gold.
    virtual BOOL IsEmpty();                                                 // 3

public:
    CDBRecordList   m_listSkill;            // +6C slot 5 (CInstanceSkill)
    CDBRecordList   m_listSkillMastery;     // +78 slot 6 (CInstanceSkillMastery)
    CDBRecordList   m_listQuest;            // +84 slot 0x0A (CInstanceQuest)
    CDBRecordList   m_listStaticAvatar;     // +90 slot 0x13 (CInstanceStaticAvatar)
    CDBRecordList   m_listGameWorldData;    // +9C slot 0x1A (CCharInstanceGameWorldData)
    CharDataVector  m_vecCharData;          // +A8 (CharDataVector_Release)
    DWORD           m_dwGoldLow;            // +B8 the gold of a chest load (__int64, low part)
    DWORD           m_dwGoldHigh;           // +BC (high part)
    CDBRecord*      m_pTrijob;              // +C0 slot 0x1F (CInstanceCharTrijob)
    CDBRecordList   m_listClientConfig;     // +C4 slot 0x21 (CInstanceClientConfig)
    CDBRecord*      m_pChestInfo;           // +D0 slot 0x2F (CInstanceChestInfo)
    ItemEntryMap    m_mapItemEntry;         // +D4 by the 64-bit key of the item (slot 224)
    CDBRecord*      m_pSafeTrade;           // +E0 slot 0x31 (CInstanceCharTrijobSafeTrade)
    CDBRecordList   m_listCollectionBook;   // +E4 slot 0x37 (CInstanceCollectionBook)

public:
    // Former free functions (R4b, PCData placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // sub_4316F0 (__stdcall; the chest / inventory operations, slot 39): the entry of the item's key
    // (item slot 224) is handed to PCDataItemEntry_Apply and erased when that succeeds. FALSE when
    // it fails, TRUE otherwise (also without an entry).
    BOOL ApplyItemEntry(CGItem* pItem);                     // 0x4316F0
};

C_ASSERT(FIELD_OFFSET(PCData, m_listSkill) == 0x6C);

C_ASSERT(FIELD_OFFSET(PCData, m_listStaticAvatar) == 0x90);

C_ASSERT(FIELD_OFFSET(PCData, m_vecCharData) == 0xA8);

C_ASSERT(FIELD_OFFSET(PCData, m_dwGoldLow) == 0xB8);

C_ASSERT(FIELD_OFFSET(PCData, m_listClientConfig) == 0xC4);

C_ASSERT(FIELD_OFFSET(PCData, m_pChestInfo) == 0xD0);

C_ASSERT(FIELD_OFFSET(PCData, m_mapItemEntry) == 0xD4);

C_ASSERT(FIELD_OFFSET(PCData, m_pSafeTrade) == 0xE0);

C_ASSERT(FIELD_OFFSET(PCData, m_listCollectionBook) == 0xE4);

C_ASSERT(sizeof(PCData) == 0xF0);

// sub_431340 (list in eax; AQ_CharDataLoader): the records of a memo list go back to slot 0x15
// (CInstanceMemo), the list is emptied.
void MemoList_Release(CDBRecordList* pList);

// sub_4313B0 (list in eax; AQ_CharDataLoader): the same for slot 0x24
// (CInstanceBlockedWhispererEntity).
void BlockedWhispererList_Release(CDBRecordList* pList);

// sub_431420 (vector in ebx): with the tables of slots 7 and 4 present, every entry releases
// its records (slot 2) and the vector is emptied; otherwise nothing happens.
void CharDataVector_Release(std::vector<CharData>* pVector);

// ---------------------------------------------------------------------------------------------
// Provided by the item part (CGItem)

// sub_4A30E0 (item in eax, entry in ecx): FALSE on failure.
BOOL PCDataItemEntry_Apply(CGItem* pItem, PCDATA_ITEM_ENTRY* pEntry);
