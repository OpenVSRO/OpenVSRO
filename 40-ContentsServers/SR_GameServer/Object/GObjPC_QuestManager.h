#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <string>
#include <vector>

#include "BSLib/ChunkAllocator.h"

class CByteStream;
class CGObjPC;
class CInstanceQuest;
class CMsg;
namespace Quest { class CQuestManager; }

// GObjPC_QuestManager.cpp: the quest manager of a player (CGObjPC::m_QuestManager, +0x1D98) and
// its pooled records: sQuestManagerData (one quest of the player with its _CHARQUEST record),
// sQuestContents (one contents string of a quest), sEventData (the volatile data of an event)
// and sEventResult (the result infos of the events), with their pools. The free functions of
// the manager are declared where their callers have them (GObjPC_Calls.h, GObjPCProvidedA.h,
// GObjPC_Jobs.h, GObjPC_Stream.h, GObjPC_Requests.h, GObjPC_Trijob.cpp).

struct sQuestContents;

// The containers of the packed records, instantiated here with the default packing (a class
// template is laid out with the packing in effect where it is first instantiated).
C_ASSERT(sizeof(std::map<BYTE, sQuestContents*>) == 0x0C);
C_ASSERT(sizeof(std::vector<DWORD>) == 0x10);
C_ASSERT(sizeof(std::string) == 0x1C);

#pragma pack(push, 1)

// sQuestContents (vftable 1 slot, 0x33 bytes, packed).
struct sQuestContents
{
    // sub_56EF50 (the pool's block constructor).
    sQuestContents();

    // sQuestContents::vf00 (0x56F200): back to the pool (nothing reset); logged and asserted
    // when it is there already.
    virtual void Release();                                                 // 0

    void ResetForPool()
    {
    }

    BYTE        m_bInUse;           // +04
    std::string m_strText;          // +05
    DWORD       m_dwState;          // +21 1 once set (UpdateContentsString)
    BYTE        m_by25;             // +25
    DWORD       m_dw26;             // +26
    DWORD       m_dw2A;             // +2A
    DWORD       m_dw2E;             // +2E
    BYTE        m_by32;             // +32 1 from the constructor

    // "sQuestContents" (initializer 0x572FE0, AllocItemBlock 0x575890).
    static CChunkAllocatorST<sQuestContents> s_Pool;
};

C_ASSERT(FIELD_OFFSET(sQuestContents, m_strText) == 0x05);
C_ASSERT(FIELD_OFFSET(sQuestContents, m_dwState) == 0x21);
C_ASSERT(FIELD_OFFSET(sQuestContents, m_by32) == 0x32);
C_ASSERT(sizeof(sQuestContents) == 0x33);

// sQuestManagerData (vftable 1 slot, 0x9D bytes, packed): the head is PC_QUEST_DATA_HEAD
// (GObjPC_Requests.h).
struct sQuestManagerData
{
    typedef std::map<BYTE, sQuestContents*> ContentsMap;

    // sub_56EFB0 (the pool's block constructor): the containers, +99 = 0, then Reset.
    sQuestManagerData();

    // sQuestManagerData::vf00 (0x56F130): Reset, back to the pool; logged and asserted when it
    // is there already.
    virtual void Release();                                                 // 0

    // sub_56F030 (this in esi): the head and the block +21 zero, the contents map emptied (the
    // contents are not released here), the NPC IDs cleared, the time limit -1.
    void Reset();
    void ResetForPool()
    {
        Reset();
    }

    BYTE            m_bInUse;           // +04
    CGObjPC*        m_pOwner;           // +05
    const BYTE*     m_pQuestRef;        // +09 the quest of the reference data (ID +04)
    CInstanceQuest* m_pRecord;          // +0D the _CHARQUEST record
    __int64         m_nQuestData1;      // +11
    __int64         m_nQuestData2;      // +19
    BYTE            m_ab21[0x5C];       // +21
    ContentsMap     m_mapContents;      // +7D contents index -> contents
    std::vector<DWORD> m_vecNpcID;      // +89 (UpdateNpcID)
    DWORD           m_dwTimeLimit;      // +99 -1: none (UpdateTimeLimit)

    // "sQuestManagerData" (initializer 0x572AE0, AllocItemBlock 0x575340).
    static CChunkAllocatorST<sQuestManagerData> s_Pool;
};

C_ASSERT(FIELD_OFFSET(sQuestManagerData, m_pRecord) == 0x0D);
C_ASSERT(FIELD_OFFSET(sQuestManagerData, m_nQuestData1) == 0x11);
C_ASSERT(FIELD_OFFSET(sQuestManagerData, m_mapContents) == 0x7D);
C_ASSERT(FIELD_OFFSET(sQuestManagerData, m_vecNpcID) == 0x89);
C_ASSERT(FIELD_OFFSET(sQuestManagerData, m_dwTimeLimit) == 0x99);
C_ASSERT(sizeof(sQuestManagerData) == 0x9D);

// sEventData (vftable 1 slot, 0x41 bytes, packed): the volatile data of an event of the player.
struct sEventData
{
    // sEventData::vf00 (0x56F1A0): back to the pool (nothing reset).
    virtual void Release();                                                 // 0

    void ResetForPool()
    {
    }

    BYTE        m_bInUse;           // +04
    BYTE        m_abData[0x3C];     // +05 zeroed when made (AddAutoQuests)

    // "sEventData" (initializer 0x572D60, AllocItemBlock 0x5755E0).
    static CChunkAllocatorST<sEventData> s_Pool;
};

C_ASSERT(sizeof(sEventData) == 0x41);

// sEventResult (vftable 1 slot, 7 bytes, packed): the result info of an event
// (QuestMgr_SetEventResultInfo / QuestMgr_GetEventResultInfo).
struct sEventResult
{
    // Inlined in the pool's block constructor (AllocItemBlock 0x575BB0): +05 and +06 zero.
    sEventResult()
        : m_byKind(0), m_byResult(0)
    {
    }

    // sEventResult::vf00 (0x56F260): back to the pool (nothing reset).
    virtual void Release();                                                 // 0

    void ResetForPool()
    {
    }

    BYTE        m_bInUse;           // +04
    BYTE        m_byKind;           // +05 compared by GetEventResultInfo
    BYTE        m_byResult;         // +06 its answer

    // "sEventResult" (initializer 0x573260, AllocItemBlock 0x575BB0).
    static CChunkAllocatorST<sEventResult> s_Pool;
};

C_ASSERT(FIELD_OFFSET(sEventResult, m_byResult) == 0x06);
C_ASSERT(sizeof(sEventResult) == 0x07);

#pragma pack(pop)

// The pool getters (the pool's Alloc, in use = 1; __thiscall, this unused) and releases (the
// pointer in edi / esi; *pp = NULL).
sQuestManagerData* QuestManagerData_New();          // sub_56F0F0
void QuestManagerData_Delete(sQuestManagerData** pp); // sub_56F100 (edi)
sEventData* EventData_New();                        // sub_56F170
void EventData_Delete(sEventData** pp);             // sub_56F180 (esi)
sQuestContents* QuestContents_New();                // sub_56F1D0
void QuestContents_Delete(sQuestContents** pp);     // sub_56F1E0 (esi)
sEventResult* EventResult_New();                    // sub_56F230
void EventResult_Delete(sEventResult** pp);         // sub_56F240 (esi)

// CGObjPC_QuestManager (vftable 1 slot, 0x50 bytes).
class CGObjPC_QuestManager
{
public:
    typedef std::map<DWORD, sQuestManagerData*> QuestMap;
    typedef std::list<sQuestManagerData*>       QuestList;
    typedef std::map<DWORD, sEventData*>        EventDataMap;
    typedef std::map<DWORD, sEventResult*>      EventResultMap;
    typedef std::map<std::string, DWORD>        NpcBlockMap;
    typedef std::map<DWORD, DWORD>              InsDungeonMap;

    // sub_56F290 (__stdcall; CGObjPC::ctor): the containers (the owner +28 is not set).
    CGObjPC_QuestManager();
    // CGObjPC_QuestManager::dtor (0x56F440; vf00 0x56F330 the deleting one).
    virtual ~CGObjPC_QuestManager();                                        // 0

    // sub_56F770 (__stdcall; WriteToStream): the automatic quests the player has not got and
    // whose level he has are added (prepared, status 1, saved, announced); the events he has no
    // data for get their data. 0 (asserted) when a quest cannot be prepared.
    BOOL AddAutoQuests();

    QuestMap        m_mapQuest;         // +04 quest ID -> data
    QuestList       m_listQuest;        // +10 the same data in load order
    EventDataMap    m_mapEventData;     // +1C event ID -> volatile data
    CGObjPC*        m_pOwner;           // +28 (CGObjPC_QuestManager::Init, NULL in CGObjPC_QuestManager::Clear)
    NpcBlockMap     m_mapNpcBlock;      // +2C the NPC interaction blocks (name -> value)
    EventResultMap  m_mapEventResult;   // +38
    InsDungeonMap   m_mapInsDungeon;    // +44 the instance dungeon infos

public:
    // Former free functions (R4b, CGObjPC_QuestManager placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // GObjPC_QuestManager.cpp: sub_56F4F0 (__stdcall; CGObjPC::vf212): the quests of the player from the list (PCData +0x84).
    BOOL Init(CGObjPC* pOwner, void* pQuestList);           // 0x56F4F0
    // sub_56F9A0 (__stdcall; CGObjPC::vf214): every quest let go.
    void Clear();                                           // 0x56F9A0
    // GS38: sub_4FC770 (list, mask, game ID pushed) is CGObjPC_COSManager::BackupDB (slot 320 of
    // the COS with the list and the mask).
    // sub_56FDF0 (list in ecx, quest manager pushed): GObjPC_QuestManager.cpp.
    void CollectUpdateQueries(std::list<std::string>* pList); // 0x56FDF0
    // GS38: sub_4FD7E0 is CGObjPC_COSManager::GetRideID.
    // sub_570010 (stream in eax, quest manager pushed; GObjPC_QuestManager.cpp); sub_579A60
    // (stream in eax, spot manager in ecx; GObjPC_SpotManager.cpp, returns the stream); GS63:
    // sub_59D040 (CGCharSkillBlock::WriteSkillListToStream); GS103: sub_69E530 (stream in eax; block,
    // mode pushed): their parts of the mode 1 stream (slot 294).
    void WriteToStream(CByteStream* pStream);               // 0x570010
    int Sub572340();                                        // 0x572340
};

C_ASSERT(FIELD_OFFSET(CGObjPC_QuestManager, m_mapQuest) == 0x04);
C_ASSERT(FIELD_OFFSET(CGObjPC_QuestManager, m_listQuest) == 0x10);
C_ASSERT(FIELD_OFFSET(CGObjPC_QuestManager, m_mapEventData) == 0x1C);
C_ASSERT(FIELD_OFFSET(CGObjPC_QuestManager, m_pOwner) == 0x28);
C_ASSERT(FIELD_OFFSET(CGObjPC_QuestManager, m_mapNpcBlock) == 0x2C);
C_ASSERT(FIELD_OFFSET(CGObjPC_QuestManager, m_mapEventResult) == 0x38);
C_ASSERT(FIELD_OFFSET(CGObjPC_QuestManager, m_mapInsDungeon) == 0x44);
C_ASSERT(sizeof(CGObjPC_QuestManager) == 0x50);

// sub_571970 / sub_571A80 (manager in eax, quest ID pushed; no callers in the binary): the answers
// 0xB0DB (an active quest: event 23) and 0xB0D8 (a quest of status 2: event 7) of the quest
// manager: {1, ID} and the event, {2, 1} without the quest, {2, 2} for another status.
int QuestMgr_RequestB0DB(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);
int QuestMgr_RequestB0D8(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);
