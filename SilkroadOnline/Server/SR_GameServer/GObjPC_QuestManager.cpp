#include "SR_GameServer/GObjPC_QuestManager.h"
#include "SR_GameServer/Party.h"             // CParty::OnMemberQuestAccepted / Removed

#include <algorithm>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/DateTimeUtil.h"
#include "BSNet/Msg.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/PoolObject.h"
#include "ServerCommon/ShardDB.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/AsyncQuery.h"              // AQ_BrutalQuery
#include "SR_GameServer/AsyncQuery_QuestDataManager.h"
#include "SR_GameServer/InstanceItem.h"             // GameDBJob_Post
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameEventArg.h"
#include "SR_GameServer/GameExtern.h"              // DBTable_CreateBoundHelper
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPC_Calls.h"
#include "SR_GameServer/QuestManager.h"
#include "SR_GameServer/Object/GObjPC_MsgHandler.h"
#include "SR_GameServer/GObjPCProvidedA.h"
#include "BSLib/DB/Database.h"
#include "BSLib/StlInternals.h"

// ---------------------------------------------------------------------------------------------
// Defined in part 57 (at the end of this file).

// sub_571770 (manager in esi, ID pushed): the ID into the accepted quest IDs of the owner
// (+0x21F0) when it is not there (and to the party).
int QuestMgr_AddAcceptedQuestID(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);
// sub_5717F0 (ID in ebx, manager in edi): the ID out of the accepted quest IDs (and the party).
int QuestMgr_RemoveAcceptedQuestID(DWORD dwQuestID, CGObjPC_QuestManager* pMgr);
// sub_571880 (manager in eax, ID pushed): the ID into the completed quest IDs (+0x2200).
int QuestMgr_AddCompletedQuestID(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);
// sub_5718F0 (manager in eax, ID in edi): the ID out of the completed quest IDs.
int QuestMgr_RemoveCompletedQuestID(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);
// sub_5716E0 (__stdcall): the accepted / completed quest IDs of the owner from the quests.
int QuestMgr_FillQuestIDVectors(CGObjPC_QuestManager* pMgr);

// ---------------------------------------------------------------------------------------------
// Defined in part 58 (at the end of this file): the quest data writers.

// sub_578140 (stream in eax; data, mask pushed) / sub_5785E0 (__stdcall data, message, mask):
// the parts of the quest the mask selects (4 time limit, 8 status, 0x10 contents, 0x40 NPCs).
void QuestData_WriteToStream(CByteStream* pStream, sQuestManagerData* pData, BYTE byMask);
void __stdcall QuestData_WriteToMsg(sQuestManagerData* pData, CMsg* pMsg, BYTE byMask);

// QuestManager.h: the quest reference manager (g_pQuestManager), its quest / event objects
// (CQuestBase) and g_vecAutoQuest / g_vecEventObject.

// ---------------------------------------------------------------------------------------------
// Provided by GS88: the global event handlers.

// 0xD6A9F0: the event handlers of the game the quest manager fires event 18 to.
extern CEventHandlers* g_pGlobalEventHandlers;

namespace
{

// The quest references of the game reference data: std::map<DWORD, quest*> at +0x8A0.
typedef std::map<DWORD, const BYTE*> QuestRefMap;

inline QuestRefMap& GameRef_QuestMap()
{
    return *(QuestRefMap*)((BYTE*)GetSingleton_CGameReferenceData() + 0x8A0);
}

inline DWORD QuestData_GetQuestID(const sQuestManagerData* pData)
{
    return *(const DWORD*)(pData->m_pQuestRef + 4);
}

inline BOOL QuestData_HasNpcIDs(const sQuestManagerData* pData)
{
    return !pData->m_vecNpcID.empty();
}

inline BOOL IsActiveQuestStatus(CGObjPC_QuestManager* pMgr, DWORD dwQuestID)
{
    return QuestMgr_GetQuestStatus(dwQuestID, pMgr) == 1 ||
           QuestMgr_GetQuestStatus(dwQuestID, pMgr) == 7 ||
           QuestMgr_GetQuestStatus(dwQuestID, pMgr) == 8;
}

// What the last status check of IsActiveQuestStatus leaves in eax: the status in the low byte
// over the quest data (sub_570C90 keeps sub_56FF50's result in the upper bits).
inline BOOL QuestStatusEax(const sQuestManagerData* pData)
{
    return (BOOL)(((DWORD)(DWORD_PTR)pData & ~0xFFu) | pData->m_pRecord->Status);
}

// A column setter of the _CHARQUEST record with what it leaves in eax: the record, the assert's
// result when a changed value may not be written (DBTABLE_UPDATE clear).
template <class V>
BOOL QuestRecord_SetColumnEax(CInstanceQuest* pRecord, V InstanceQuestData::* pColumn,
                              const typename DBRecordValue<V>::Type& value)
{
    if (pRecord->*pColumn != value && !(CInstanceQuest::s_TableInfo.m_dwFlags & DBTABLE_UPDATE))
        return BSAssertFail();
    pRecord->SetColumn(pColumn, value);
    return (BOOL)(INT_PTR)pRecord;
}

// What sub_44A360 (std::vector<DWORD>::push_back) leaves in eax: the new end when there was
// room, else the address of the iterator temporary of its insert (a stack address; the address
// of a local here).
int VectorPushBackEax(std::vector<DWORD>& vec, DWORD dwValue)
{
    BOOL bRoom = vec.size() < vec.capacity();
    vec.push_back(dwValue);
    if (bRoom)
        return (int)(INT_PTR)(&vec.front() + vec.size());
    int nTemp = 0;
    return (int)(INT_PTR)&nTemp;
}

// The 0x30D5 quest update {2 or 1, quest ID, slot 10 << 4 | achievement count, sub_580AB0, the
// parts of the mask}; the send result, 0 without a message.
BOOL SendQuestUpdate(CGObjPC_QuestManager* pMgr, sQuestManagerData* pData, BYTE byKind,
                     BYTE byMask)
{
    CGObjPC* pOwner = pMgr->m_pOwner;
    CMsg* pMsg = pOwner->AllocMsgForPeer(0x30D5);
    if (!pMsg)
        return FALSE;
    BYTE by = byKind;
    pMsg->WriteBytes(&by, 1);
    pMsg->WriteBytes(pData->m_pQuestRef + 4, 4);
    by = (BYTE)(GetSingleton_CQuestManager()->Sub580A90(QuestData_GetQuestID(pData)) << 4);
    by |= (BYTE)QuestMgr_GetAchievementCount(QuestData_GetQuestID(pData), pMgr);
    pMsg->WriteBytes(&by, 1);
    by = GetSingleton_CQuestManager()->Sub580AB0(QuestData_GetQuestID(pData));
    pMsg->WriteBytes(&by, 1);
    QuestData_WriteToMsg(pData, pMsg, byMask);
    return pOwner->SendMsgToPeer(pMsg);
}

// The 0x30D5 notice {kind, quest ID} (3: done / failed, 4: abandoned).
void SendQuestNotice(CGObjPC_QuestManager* pMgr, sQuestManagerData* pData, BYTE byKind)
{
    CGObjPC* pOwner = pMgr->m_pOwner;
    CMsg* pMsg = pOwner->AllocMsgForPeer(0x30D5);
    if (pMsg)
    {
        BYTE by = byKind;
        pMsg->WriteBytes(&by, 1);
        pMsg->WriteBytes(pData->m_pQuestRef + 4, 4);
        pOwner->SendMsgToPeer(pMsg);
    }
}

}

// ---------------------------------------------------------------------------------------------
// The pooled records

sQuestContents::sQuestContents()
{
    m_dwState = 0;
    m_by32 = 1;
}

void sQuestContents::Release()
{
    PoolObject_Release(this, "sQuestContents");
}

sQuestManagerData::sQuestManagerData()
{
    m_dwTimeLimit = 0;
    Reset();
}

void sQuestManagerData::Release()
{
    PoolObject_Release(this, "sQuestManagerData");
}

void sQuestManagerData::Reset()
{
    m_pOwner = NULL;
    m_pQuestRef = NULL;
    m_pRecord = NULL;
    m_nQuestData1 = 0;
    m_nQuestData2 = 0;
    memset(m_ab21, 0, sizeof(m_ab21));
    m_mapContents.clear();
    m_vecNpcID.clear();
    m_dwTimeLimit = (DWORD)-1;
}

void sEventData::Release()
{
    PoolObject_Release(this, "sEventData");
}

void sEventResult::Release()
{
    PoolObject_Release(this, "sEventResult");
}

sQuestManagerData* QuestManagerData_New()
{
    return PoolObject_Alloc<sQuestManagerData>();
}

void QuestManagerData_Delete(sQuestManagerData** pp)
{
    PoolObject_FreePtr(*pp);
}

sEventData* EventData_New()
{
    return PoolObject_Alloc<sEventData>();
}

void EventData_Delete(sEventData** pp)
{
    PoolObject_FreePtr(*pp);
}

sQuestContents* QuestContents_New()
{
    return PoolObject_Alloc<sQuestContents>();
}

void QuestContents_Delete(sQuestContents** pp)
{
    PoolObject_FreePtr(*pp);
}

sEventResult* EventResult_New()
{
    return PoolObject_Alloc<sEventResult>();
}

void EventResult_Delete(sEventResult** pp)
{
    PoolObject_FreePtr(*pp);
}

// ---------------------------------------------------------------------------------------------
// CGObjPC_QuestManager

CGObjPC_QuestManager::CGObjPC_QuestManager()
{
}

CGObjPC_QuestManager::~CGObjPC_QuestManager()
{
}

// sub_56F4F0 (__stdcall; CGObjPC::vf212): every record of the list whose quest the reference
// data has becomes a quest of the player (status 0 records are set to 4 with their quest data
// zero; the active ones and status 4 are announced); the list is emptied, the owner's quest
// block reset (slot 165).
BOOL CGObjPC_QuestManager::Init(CGObjPC* pOwner, void* pQuestList)
{
    std::list<CInstanceQuest*>* pList = (std::list<CInstanceQuest*>*)pQuestList;
    m_pOwner = pOwner;
    for (std::list<CInstanceQuest*>::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        CInstanceQuest* pRecord = *it;
        pRecord->ClearAllDirty();
        QuestRefMap& refs = GameRef_QuestMap();
        QuestRefMap::iterator itRef = refs.find(pRecord->QuestID);
        if (itRef == refs.end())
            continue;
        const BYTE* pQuestRef = itRef->second;
        if (!pQuestRef)
            continue;

        sQuestManagerData* pData = QuestManagerData_New();
        pData->m_pOwner = pOwner;
        pData->m_pRecord = pRecord;
        pData->m_pQuestRef = pQuestRef;
        if (pData->m_pRecord->Status == 0)
        {
            pData->m_pRecord->SetColumn(&InstanceQuestData::Status, (BYTE)4);
            pData->m_pRecord->SetColumn(&InstanceQuestData::QuestData1, (__int64)0);
            pData->m_pRecord->SetColumn(&InstanceQuestData::QuestData2, (__int64)0);
        }
        pData->m_nQuestData1 = pData->m_pRecord->QuestData1;
        pData->m_nQuestData2 = pData->m_pRecord->QuestData2;
        memset(pData->m_ab21, 0, sizeof(pData->m_ab21));
        m_mapQuest.insert(CGObjPC_QuestManager::QuestMap::value_type(pRecord->QuestID,
                                                                            pData));
        m_listQuest.push_back(pData);

        BYTE byStatus = pData->m_pRecord->Status;
        if (byStatus == 1 || byStatus == 7 || byStatus == 8 || byStatus == 4)
        {
            GetSingleton_CQuestManager()->OnQuestAdded(QuestData_GetQuestID(pData), pOwner);
        }
    }
    pList->clear();
    m_pOwner->ResetQuestBlock();
    return TRUE;
}

BOOL CGObjPC_QuestManager::AddAutoQuests()
{
    for (std::vector<CQuestBase*>::iterator it = g_vecAutoQuest.begin();
         it != g_vecAutoQuest.end(); ++it)
    {
        CQuestBase* pQuest = *it;
        if (m_mapQuest.find(QuestObject_GetID(pQuest)) != m_mapQuest.end())
            continue;
        if (m_pOwner->GetLevel() < QuestObject_GetMinLevel(pQuest))
            continue;
        if (QuestMgr_PrepareQuestData(this, QuestObject_GetID(pQuest)))
        {
            BSAssertFail();
            return FALSE;
        }
        QuestMgr_UpdateQuestStatus(this, QuestObject_GetID(pQuest), 1, 1, 1);
        QuestMgr_SaveQuestNow(QuestObject_GetID(pQuest), this);
        Quest::CQuestManager* pQuestMgr = GetSingleton_CQuestManager();
        CGObjPC* pOwner = m_pOwner;
        pQuestMgr->OnQuestAdded(QuestObject_GetID(pQuest), pOwner);
    }

    for (std::vector<CQuestBase*>::iterator it = g_vecEventObject.begin();
         it != g_vecEventObject.end(); ++it)
    {
        CQuestBase* pEvent = *it;
        if (m_mapEventData.find(QuestObject_GetID(pEvent)) != m_mapEventData.end())
            continue;
        sEventData* pData = EventData_New();
        memset(pData->m_abData, 0, sizeof(pData->m_abData));
        m_mapEventData.insert(EventDataMap::value_type(QuestObject_GetID(pEvent), pData));
        GetSingleton_CQuestManager();
        CGObjPC* pOwner = m_pOwner;
        Quest::CQuestManager::OnEventAdded(QuestObject_GetID(pEvent), pOwner);
    }
    return TRUE;
}

// sub_56F9A0 (__stdcall; CGObjPC::vf214): every event data, contents, quest (its record back to
// the _CHARQUEST table 10) and event result released, every container emptied, no owner.
void CGObjPC_QuestManager::Clear()
{
    for (CGObjPC_QuestManager::EventDataMap::iterator it = m_mapEventData.begin();
         it != m_mapEventData.end(); ++it)
    {
        sEventData* pData = it->second;
        EventData_Delete(&pData);
    }
    m_mapEventData.clear();

    if (m_mapQuest.size())
    {
        CDBTable* pTable = GetSingleton_CShardDB()->GetTable(10);
        for (CGObjPC_QuestManager::QuestMap::iterator it = m_mapQuest.begin();
             it != m_mapQuest.end(); ++it)
        {
            sQuestManagerData* pData = it->second;
            for (sQuestManagerData::ContentsMap::iterator itC = pData->m_mapContents.begin();
                 itC != pData->m_mapContents.end(); ++itC)
            {
                sQuestContents* pContents = itC->second;
                QuestContents_Delete(&pContents);
            }
            pData->m_mapContents.clear();
            pData->m_vecNpcID.clear();
            ((CDBTable*)pTable)->FreeRecord((CDBRecord*)pData->m_pRecord);
            QuestManagerData_Delete(&pData);
        }
    }

    m_listQuest.clear();
    m_mapQuest.clear();
    m_mapInsDungeon.clear();

    if (m_mapEventResult.size())
    {
        for (CGObjPC_QuestManager::EventResultMap::iterator it = m_mapEventResult.begin();
             it != m_mapEventResult.end(); ++it)
        {
            sEventResult* pResult = it->second;
            EventResult_Delete(&pResult);
        }
    }
    m_mapEventResult.clear();
    m_mapNpcBlock.clear();
    m_pOwner = NULL;
}

// sub_56FDF0 (list in ecx, manager pushed; CGObjPC::vf320): per quest the quest data into the
// record, then the UPDATE of its dirty group 2 into the list (when one was built).
void CGObjPC_QuestManager::CollectUpdateQueries(std::list<std::string>* pList)
{
    for (CGObjPC_QuestManager::QuestMap::iterator it = m_mapQuest.begin();
         it != m_mapQuest.end(); ++it)
    {
        std::string strQuery;
        sQuestManagerData* pData = it->second;
        PCQuest_StoreQuestData((PC_QUEST_DATA_HEAD*)pData);
        ((CDBRecord*)pData->m_pRecord)->BuildUpdate(strQuery, 2);
        if (strQuery.size())
            pList->push_back(strQuery);
    }
}

// sub_56FF50 (manager in eax, ID pushed)
BYTE* QuestMgr_FindQuestData(CGObjPC_QuestManager* pMgr, DWORD dwQuestID)
{
    CGObjPC_QuestManager::QuestMap::iterator it = pMgr->m_mapQuest.find(dwQuestID);
    if (it == pMgr->m_mapQuest.end())
        return NULL;
    return (BYTE*)it->second;
}

// sub_56FFB0 (manager in eax, ID pushed)
BYTE* QuestMgr_FindVolatileEventData(CGObjPC_QuestManager* pMgr, DWORD dwID)
{
    CGObjPC_QuestManager::EventDataMap::iterator it = pMgr->m_mapEventData.find(dwID);
    if (it == pMgr->m_mapEventData.end())
        return NULL;
    return (BYTE*)it->second;
}

// sub_570010 (stream in eax, manager pushed; CGObjPC::vf294): the automatic quests added (0
// asserted), then WORD count + the IDs of the quests with status 4, 5 or 6, then BYTE count +
// per other quest {ID, the composite item max (or slot 10) << 4 | achievement count, sub_580AB0,
// the parts of the mask}; then the quest ID vectors of the owner refilled.
void CGObjPC_QuestManager::WriteToStream(CByteStream* pStream)
{
    int nDone = 0;
    BYTE byActive = 0;
    if (!AddAutoQuests())
        BSAssertFail();

    WORD wPosDone = (WORD)pStream->m_nWritePos;
    pStream->Write<WORD>(0);
    for (CGObjPC_QuestManager::QuestList::iterator it = m_listQuest.begin();
         it != m_listQuest.end(); ++it)
    {
        sQuestManagerData* pData = *it;
        BYTE byStatus = pData->m_pRecord->Status;
        if (byStatus == 5 || byStatus == 4 || byStatus == 6)
        {
            ++nDone;
            pStream->Write<DWORD>(QuestData_GetQuestID(pData));
        }
    }
    *(WORD*)(pStream->m_pBuffer + wPosDone) = (WORD)nDone;

    WORD wPosActive = (WORD)pStream->m_nWritePos;
    pStream->Write<BYTE>(0);
    for (CGObjPC_QuestManager::QuestList::iterator it = m_listQuest.begin();
         it != m_listQuest.end(); ++it)
    {
        sQuestManagerData* pData = *it;
        BYTE byStatus = pData->m_pRecord->Status;
        if (byStatus == 5 || byStatus == 4 || byStatus == 6)
            continue;

        ++byActive;
        BYTE byMask = 8;
        for (sQuestManagerData::ContentsMap::iterator itC = pData->m_mapContents.begin();
             itC != pData->m_mapContents.end(); ++itC)
        {
            if (itC->second->m_dwState == 1)
            {
                byMask = 0x18;
                break;
            }
        }
        if (pData->m_dwTimeLimit != (DWORD)-1)
            byMask |= 4;
        if (QuestData_HasNpcIDs(pData))
            byMask |= 0x40;

        pStream->Write<DWORD>(QuestData_GetQuestID(pData));
        CGObjPC* pOwner = m_pOwner;
        BYTE byMax;
        if (pOwner->IsQuestByCompositeItem(QuestData_GetQuestID(pData)))
            byMax = pOwner->GetMaxCountOfQuestByCompositeItem(QuestData_GetQuestID(pData));
        else
            byMax = GetSingleton_CQuestManager()->Sub580A90(QuestData_GetQuestID(pData));
        BYTE by = (BYTE)(QuestMgr_GetAchievementCount(QuestData_GetQuestID(pData), this) |
                         (byMax << 4));
        pStream->Write<BYTE>(by);
        by = GetSingleton_CQuestManager()->Sub580AB0(QuestData_GetQuestID(pData));
        pStream->Write<BYTE>(by);
        QuestData_WriteToStream(pStream, pData, byMask);
    }
    *(BYTE*)(pStream->m_pBuffer + wPosActive) = byActive;
    QuestMgr_FillQuestIDVectors(this);
}

// sub_5703B0 (__stdcall; manager and the nine arguments): the contents of the index (new from
// the pool or the existing one) get the text and the values, state 1; unless dwArg9 is set an
// active quest sends its update (mask 0x10, 0x50 with NPC IDs; dwArg9 is tested as a DWORD).
// eax: 0 without the quest; with dwArg9 the address of the insert's result (a stack address) or
// the existing contents; the status of an inactive quest (QuestStatusEax), else the send result.
BOOL QuestMgr_UpdateContentsString(CGObjPC_QuestManager* pMgr, DWORD dwQuestID, DWORD dwIndex,
                                   DWORD dwText, DWORD dwArg4, DWORD dwArg5, DWORD dwArg6,
                                   DWORD dwArg7, DWORD dwArg8, DWORD dwArg9)
{
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwQuestID);
    if (!pData)
        return FALSE;

    BYTE byIndex = (BYTE)dwIndex;
    const char* pszText = (const char*)dwText;
    BOOL nEax;
    sQuestManagerData::ContentsMap::iterator it = pData->m_mapContents.find(byIndex);
    if (it == pData->m_mapContents.end())
    {
        sQuestContents* pContents = QuestContents_New();
        pContents->m_by32 = (BYTE)dwArg8;
        pContents->m_strText.assign(pszText, strlen(pszText));
        pContents->m_by25 = (BYTE)dwArg4;
        pContents->m_dw2A = dwArg6;
        pContents->m_dw2E = dwArg7;
        pContents->m_dw26 = dwArg5;
        pContents->m_dwState = 1;
        std::pair<sQuestManagerData::ContentsMap::iterator, bool> res =
            pData->m_mapContents.insert(sQuestManagerData::ContentsMap::value_type(byIndex,
                                                                                   pContents));
        nEax = (BOOL)(INT_PTR)&res;
    }
    else
    {
        pData->m_mapContents[byIndex]->m_by32 = (BYTE)dwArg8;
        pData->m_mapContents[byIndex]->m_strText.assign(pszText, strlen(pszText));
        pData->m_mapContents[byIndex]->m_dwState = 1;
        pData->m_mapContents[byIndex]->m_by25 = (BYTE)dwArg4;
        pData->m_mapContents[byIndex]->m_dw26 = dwArg5;
        pData->m_mapContents[byIndex]->m_dw2A = dwArg6;
        sQuestContents* pContents = pData->m_mapContents[byIndex];
        pContents->m_dw2E = dwArg7;
        nEax = (BOOL)(INT_PTR)pContents;
    }

    if (dwArg9)
        return nEax;
    if (!IsActiveQuestStatus(pMgr, dwQuestID))
        return QuestStatusEax(pData);
    BYTE byMask = 0x10;
    if (QuestData_HasNpcIDs(pData))
        byMask = 0x50;
    return SendQuestUpdate(pMgr, pData, 2, byMask);
}

// sub_570650 (quest ID in ecx, month in eax; manager, hours, no-send flag pushed): the time
// limit of an active quest (or with the flag): -1, or bits 20..25 the month, 10..14 the day
// (hours / 24), 15..19 the hour (hours % 24); without the flag the update is sent (mask 4).
// eax: 0 without the quest, the status of an inactive quest without the flag (QuestStatusEax);
// with the flag the hour bits of the new limit (the status for -1), else the send result.
BOOL QuestMgr_UpdateTimeLimit(DWORD dwArg1, DWORD dwArg3, CGObjPC_QuestManager* pMgr,
                              DWORD dwArg2, DWORD dwArg4)
{
    DWORD dwQuestID = dwArg1;
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwQuestID);
    if (!pData)
        return FALSE;
    BYTE byNoSend = (BYTE)dwArg4;
    if (!IsActiveQuestStatus(pMgr, dwQuestID) && !byNoSend)
        return QuestStatusEax(pData);

    BOOL nEax;
    int nHours = (int)dwArg2;
    if (nHours == -1)
    {
        pData->m_dwTimeLimit = (DWORD)-1;
        nEax = QuestStatusEax(pData);
    }
    else
    {
        int nDays = nHours / 24;
        nEax = ((nHours + 8 * nDays) << 15) & 0xF8000;
        pData->m_dwTimeLimit = (DWORD)nEax |
                               (((nDays & 0x1F) | (((int)dwArg3 & 0x3F) << 10)) << 10);
    }
    if (byNoSend)
        return nEax;
    return SendQuestUpdate(pMgr, pData, 2, 4);
}

// sub_5707E0 (quest ID in eax, manager pushed): the start data of the quest (kind 1): mask 8,
// 0x18 when a contents of the indexes 1 .. count has state 1, | 4 with a time limit, | 0x40 with
// NPC IDs. The send result; FALSE without the quest or a message.
BOOL QuestMgr_UpdateStartDataAll(DWORD dwArg1, CGObjPC_QuestManager* pMgr)
{
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwArg1);
    if (!pData)
        return FALSE;

    BYTE byMask = 8;
    for (unsigned int i = 0; i < pData->m_mapContents.size(); ++i)
    {
        // BUG(GS-1110): the indexes 1 .. count through operator[]: a missing index inserts a
        // NULL contents and it is dereferenced.
        if (pData->m_mapContents[(BYTE)(i + 1)]->m_dwState == 1)
        {
            byMask = 0x18;
            break;
        }
    }
    if (pData->m_dwTimeLimit != (DWORD)-1)
        byMask |= 4;
    if (QuestData_HasNpcIDs(pData))
        byMask |= 0x40;
    return SendQuestUpdate(pMgr, pData, 1, byMask);
}

// sub_570960 (manager in eax, quest ID in esi, NPC ID pushed): a non-zero NPC ID is appended to
// an active quest. eax: 0 without the quest, the push's (VectorPushBackEax), else the status
// (QuestStatusEax).
BOOL QuestMgr_UpdateNpcID(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2)
{
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwArg1);
    if (!pData)
        return FALSE;
    if (IsActiveQuestStatus(pMgr, dwArg1) && dwArg2)
        return VectorPushBackEax(pData->m_vecNpcID, dwArg2);
    return QuestStatusEax(pData);
}

// sub_5709C0 (__stdcall manager, quest ID, status, notify, keep data): a new status into the
// record. With notify: 4 / 5 / 6 send {3, ID} (status 4 with dwArg4 also clears the quest
// data) and drop the ID from the owner's vectors; 1 / 8 move the ID and any other status sends
// the update (mask 8, 0x48 for 8 with NPC IDs). Without notify: 6 sends {4, ID}, clears the
// quest data and drops the ID; 1 / 8 move it. eax: the record for an unchanged status, the
// result of the last ID move, the send result (0 without a message), else the setter's.
BOOL QuestMgr_UpdateQuestStatus(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2,
                                DWORD dwArg3, DWORD dwArg4)
{
    DWORD dwQuestID = dwArg1;
    BYTE byStatus = (BYTE)dwArg2;
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwQuestID);
    // BUG(GS-1111): asserted only; a quest the player does not have is dereferenced (NULL).
    if (!pData)
        BSAssertFail();
    CInstanceQuest* pRecord = pData->m_pRecord;
    if (byStatus == pRecord->Status)
        return (BOOL)(INT_PTR)pRecord;
    BOOL nEax = QuestRecord_SetColumnEax(pRecord, &InstanceQuestData::Status, byStatus);

    BOOL bClearData = FALSE;
    if (dwArg3)
    {
        switch (byStatus)
        {
        case 5:
        case 4:
        case 6:
            SendQuestNotice(pMgr, pData, 3);
            bClearData = (byStatus == 4 && dwArg4);
            goto drop;
        case 1:
            QuestMgr_AddAcceptedQuestID(pMgr, dwQuestID);
            break;
        case 8:
            QuestMgr_RemoveAcceptedQuestID(dwQuestID, pMgr);
            QuestMgr_AddCompletedQuestID(pMgr, dwQuestID);
            byStatus = 8;
            break;
        }

        BYTE byMask = 8;
        if (pData->m_vecNpcID.size() && byStatus == 8)
            byMask = 0x48;
        return SendQuestUpdate(pMgr, pData, 2, byMask);
    }

    switch (byStatus)
    {
    case 6:
        SendQuestNotice(pMgr, pData, 4);
        bClearData = TRUE;
        goto drop;
    case 1:
        return QuestMgr_AddAcceptedQuestID(pMgr, dwQuestID);
    case 8:
        QuestMgr_RemoveAcceptedQuestID(dwQuestID, pMgr);
        return QuestMgr_AddCompletedQuestID(pMgr, dwQuestID);
    default:
        return nEax;
    }

drop:
    if (bClearData)
    {
        pData->m_pRecord->SetColumn(&InstanceQuestData::QuestData1, (__int64)0);
        pData->m_pRecord->SetColumn(&InstanceQuestData::QuestData2, (__int64)0);
        pData->m_nQuestData1 = 0;
        pData->m_nQuestData2 = 0;
    }
    QuestMgr_RemoveAcceptedQuestID(dwQuestID, pMgr);
    return QuestMgr_RemoveCompletedQuestID(pMgr, dwQuestID);
}

// sub_570C90 (quest ID in eax, manager pushed): the status of the record, 4 without the quest.
BYTE QuestMgr_GetQuestStatus(DWORD dwQuestID, CGObjPC_QuestManager* pMgr)
{
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwQuestID);
    if (!pData)
        return 4;
    return pData->m_pRecord->Status;
}

// ---------------------------------------------------------------------------------------------
// Part 57: the quest records of the manager (new quests, achievement counts, end dates, saving)
// and the quest ID vectors of the owner.

namespace
{

// What a vector find leaves in eax when the value is not there: the end pointer.
inline int VectorEndEax(std::vector<DWORD>& vec)
{
    return (int)(INT_PTR)StlEndPointer(vec);
}

// sub_570CB0 / sub_570F10 / sub_571170: 1 when the player has the quest. Else a new _CHARQUEST
// record of table 10 (InitData; the character ID (slot 224) and the quest ID, start and end time
// now, the achievement count, the quest data 0; the dirty bits reset, then the status), its quest
// data into the map and the list, and the AQ_QuestDataManager operation posted; 0.
int QuestMgr_AddNewQuest(CGObjPC_QuestManager* pMgr, DWORD dwQuestID, BYTE byOp, short nCount,
                         BYTE byStatus)
{
    if (QuestMgr_FindQuestData(pMgr, dwQuestID))
        return 1;

    CInstanceQuest* pRecord = (CInstanceQuest*)GetSingleton_CShardDB()->GetTable(10)->CreateRecord();
    pRecord->InitData();
    pRecord->SetColumn(&InstanceQuestData::CharID, (int)pMgr->m_pOwner->GetID64());
    pRecord->SetColumn(&InstanceQuestData::QuestID, (int)dwQuestID);
    GM_GetLocalTimestamp(&pRecord->StartTime);
    GM_GetLocalTimestamp(&pRecord->EndTime);
    pRecord->SetColumn(&InstanceQuestData::AchievementCount, nCount);
    pRecord->SetColumn(&InstanceQuestData::QuestData1, (__int64)0);
    pRecord->SetColumn(&InstanceQuestData::QuestData2, (__int64)0);
    pRecord->m_qwDirty = 0;
    pRecord->SetColumn(&InstanceQuestData::Status, byStatus);

    QuestRefMap& refs = GameRef_QuestMap();
    QuestRefMap::iterator itRef = refs.find(dwQuestID);
    const BYTE* pQuestRef = itRef == refs.end() ? NULL : itRef->second;   // sub_5793B0
    // BUG(GS-1132): a quest ID without a reference is only asserted; the quest data keeps NULL.
    if (!pQuestRef)
        BSAssertFail();

    sQuestManagerData* pData = QuestManagerData_New();
    pData->m_pOwner = pMgr->m_pOwner;
    pData->m_pRecord = pRecord;
    pData->m_nQuestData1 = pRecord->QuestData1;
    pData->m_nQuestData2 = pRecord->QuestData2;
    pData->m_pQuestRef = pQuestRef;
    pMgr->m_mapQuest.insert(CGObjPC_QuestManager::QuestMap::value_type(dwQuestID, pData));
    pMgr->m_listQuest.push_back(pData);

    AQ_QuestDataManager* pJob = AQ_QuestDataManager::Alloc();       // sub_455F10
    DWORD dwOwnerID = pMgr->m_pOwner->m_dwGameID;
    DWORD dwCharID = (DWORD)pMgr->m_pOwner->GetID64();
    pJob->Init(byOp, dwOwnerID, dwCharID, dwQuestID);
    GameDBJob_Post(pJob, 1);
    return 0;
}

} // namespace

// The pools, in the order of their dynamic initializers (0x572AE0, 0x572D60, 0x572FE0, 0x573260;
// the exit functions 0x572BA0, 0x572E20, 0x5730A0, 0x573320).
CChunkAllocatorST<sQuestManagerData> sQuestManagerData::s_Pool(NULL, 0, 500,
                                                               "sQuestManagerData");
CChunkAllocatorST<sEventData> sEventData::s_Pool(NULL, 0, 500, "sEventData");
CChunkAllocatorST<sQuestContents> sQuestContents::s_Pool(NULL, 0, 500, "sQuestContents");
CChunkAllocatorST<sEventResult> sEventResult::s_Pool(NULL, 0, 500, "sEventResult");

// sub_570CB0 (CGObjPC slot 98, AddAutoQuests, sub_4E4D90): operation 0, count 0, status 4.
int QuestMgr_PrepareQuestData(CGObjPC_QuestManager* pMgr, DWORD dwQuestID)
{
    return QuestMgr_AddNewQuest(pMgr, dwQuestID, QUEST_MANAGE_OP_0, 0, 4);
}

// sub_570F10 (slot 99): operation 1, count 0, status 5.
int QuestMgr_PrepareClosedQuestData(CGObjPC_QuestManager* pMgr, DWORD dwQuestID)
{
    return QuestMgr_AddNewQuest(pMgr, dwQuestID, QUEST_MANAGE_OP_1, 0, 5);
}

// sub_571170 (slot 100): operation 2, count 1, status 4.
int QuestMgr_SaveClearQuestNow(CGObjPC_QuestManager* pMgr, DWORD dwQuestID)
{
    return QuestMgr_AddNewQuest(pMgr, dwQuestID, QUEST_MANAGE_OP_2, 1, 4);
}

// sub_5713D0: the achievement count of the quest, 0 without it.
WORD QuestMgr_GetAchievementCount(DWORD dwQuestID, CGObjPC_QuestManager* pMgr)
{
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwQuestID);
    if (!pData)
        return 0;
    return (WORD)pData->m_pRecord->AchievementCount;
}

// sub_5713F0: the end time of the quest (zero without it) into pOut; pOut.
void* QuestMgr_GetQuestEndDate(DWORD dwQuestID, void* pOut, CGObjPC_QuestManager* pMgr)
{
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwQuestID);
    if (pData)
        memcpy(pOut, &pData->m_pRecord->EndTime, sizeof(TIMESTAMP_STRUCT));
    else
        memset(pOut, 0, sizeof(TIMESTAMP_STRUCT));
    return pOut;
}

// sub_571450: the achievement count of the quest of the code name; a code name the quest manager
// does not know is logged.
WORD QuestMgr_GetAchievementCountByName(DWORD dwName, CGObjPC_QuestManager* pMgr)
{
    const char* pszCodeName = (const char*)dwName;
    const BYTE* pQuest = GetSingleton_CQuestManager()->FindQuestByCodeName(pszCodeName);
    if (!pQuest)
    {
        LogPrintf(0x2000000, "QuestCodeName(%s) is not RefQuest in Database.", pszCodeName);
        return 0;
    }
    sQuestManagerData* pData =
        (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, *(const DWORD*)(pQuest + 4));
    if (!pData)
        return 0;
    return (WORD)pData->m_pRecord->AchievementCount;
}

// sub_5714B0 (manager in ecx): the quests of reference IDs up to 10000 whose status is not 4, 5
// or 6 (entries without a reference or record are skipped); 0xFF without an owner.
BYTE QuestMgr_GetRecvQuestCount(CGObjPC_QuestManager* pMgr)
{
    if (!pMgr->m_pOwner)
        return 0xFF;
    BYTE byCount = 0;
    for (CGObjPC_QuestManager::QuestList::iterator it = pMgr->m_listQuest.begin();
         it != pMgr->m_listQuest.end(); ++it)
    {
        sQuestManagerData* pData = *it;
        if (!pData || !pData->m_pQuestRef || QuestData_GetQuestID(pData) > 10000 ||
            !pData->m_pRecord)
        {
            continue;
        }
        BYTE byStatus = pData->m_pRecord->Status;
        if (byStatus != 5 && byStatus != 4 && byStatus != 6)
            ++byCount;
    }
    return byCount;
}

// sub_571520: the end time now, the achievement count + 1 (written without a compare). eax: the
// record, the assert's result when the table may not be updated.
BOOL QuestMgr_AddAchievementCount(DWORD dwQuestID, CGObjPC_QuestManager* pMgr)
{
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwQuestID);
    // BUG(GS-1130): a quest the player does not have is only asserted, then dereferenced.
    if (!pData)
        BSAssertFail();
    GM_GetLocalTimestamp(&pData->m_pRecord->EndTime);
    CInstanceQuest* pRecord = pData->m_pRecord;
    short nCount = (short)(pRecord->AchievementCount + 1);
    if (!(CInstanceQuest::s_TableInfo.m_dwFlags & DBTABLE_UPDATE))
        return BSAssertFail();
    pRecord->m_qwDirty |= 4;
    pRecord->AchievementCount = nCount;
    return (BOOL)(INT_PTR)pRecord;
}

// sub_571590: the end time now, the achievement count = byCount. eax as AddAchievementCount.
BOOL QuestMgr_SetAchievementCount(DWORD dwQuestID, CGObjPC_QuestManager* pMgr, BYTE byCount)
{
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwQuestID);
    // BUG(GS-1131): a quest the player does not have is only asserted, then dereferenced.
    if (!pData)
        BSAssertFail();
    GM_GetLocalTimestamp(&pData->m_pRecord->EndTime);
    return QuestRecord_SetColumnEax(pData->m_pRecord, &InstanceQuestData::AchievementCount,
                                    (short)byCount);
}

// sub_571600 (ID in ecx, manager pushed; CGObjPC slot 104, AddAutoQuests): the quest data into
// the record and the UPDATE of its dirty group 2 posted as a brutal query. eax: 0 without the
// quest, BuildUpdate's result for an empty statement, else the post's; a statement of 16
// characters or more is freed last and leaves free's undefined eax (the post's here).
BOOL QuestMgr_SaveQuestNow(DWORD dwQuestID, CGObjPC_QuestManager* pMgr)
{
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwQuestID);
    if (!pData)
        return FALSE;
    PCQuest_StoreQuestData((PC_QUEST_DATA_HEAD*)pData);
    std::string strQuery;
    int nResult = ((CDBRecord*)pData->m_pRecord)->BuildUpdate(strQuery, 2);
    if (!strQuery.size())
        return nResult;
    return AQ_BrutalQuery::Post(strQuery);                          // sub_442120
}

// sub_5716E0 (__stdcall): per quest of the list the ID into the accepted (status 1 / 7, +0x21F0)
// or completed (8, +0x2200) IDs of the owner, without a duplicate check. eax: the list's head
// node, the last data, or the last push's.
int QuestMgr_FillQuestIDVectors(CGObjPC_QuestManager* pMgr)
{
    int nEax = (int)(INT_PTR)StlNodePointer(pMgr->m_listQuest.end());
    for (CGObjPC_QuestManager::QuestList::iterator it = pMgr->m_listQuest.begin();
         it != pMgr->m_listQuest.end(); ++it)
    {
        sQuestManagerData* pData = *it;
        nEax = (int)(INT_PTR)pData;
        BYTE byStatus = pData->m_pRecord->Status;
        if (byStatus == 1 || byStatus == 7)
            nEax = VectorPushBackEax(pMgr->m_pOwner->m_vec21F0, QuestData_GetQuestID(pData));
        else if (byStatus == 8)
            nEax = VectorPushBackEax(pMgr->m_pOwner->m_vec2200, QuestData_GetQuestID(pData));
    }
    return nEax;
}

// sub_571770 (manager in esi, ID pushed): the ID into the accepted IDs unless it is there (eax:
// the vector), then the party hears it (eax: its result, the owner without a party).
int QuestMgr_AddAcceptedQuestID(CGObjPC_QuestManager* pMgr, DWORD dwQuestID)
{
    std::vector<DWORD>& vec = pMgr->m_pOwner->m_vec21F0;
    if (std::find(vec.begin(), vec.end(), dwQuestID) != vec.end())
        return (int)(INT_PTR)&vec;
    VectorPushBackEax(vec, dwQuestID);
    CGObjPC* pOwner = pMgr->m_pOwner;
    if (!pOwner->m_pParty)
        return (int)(INT_PTR)pOwner;
    return pOwner->m_pParty->OnMemberQuestAccepted(pOwner, dwQuestID);
}

// sub_5717F0 (ID in ebx, manager in edi): the ID out of the accepted IDs (eax: the end pointer
// when it is not there), then the party hears it (its result, the owner without a party).
int QuestMgr_RemoveAcceptedQuestID(DWORD dwQuestID, CGObjPC_QuestManager* pMgr)
{
    std::vector<DWORD>& vec = pMgr->m_pOwner->m_vec21F0;
    std::vector<DWORD>::iterator it = std::find(vec.begin(), vec.end(), dwQuestID);
    if (it == vec.end())
        return VectorEndEax(vec);
    vec.erase(it);
    CGObjPC* pOwner = pMgr->m_pOwner;
    if (!pOwner->m_pParty)
        return (int)(INT_PTR)pOwner;
    return pOwner->m_pParty->OnMemberQuestRemoved(pOwner, dwQuestID);
}

// sub_571880 (manager in eax, ID pushed): the ID into the completed IDs unless it is there.
// eax: the vector, else the push's.
int QuestMgr_AddCompletedQuestID(CGObjPC_QuestManager* pMgr, DWORD dwQuestID)
{
    std::vector<DWORD>& vec = pMgr->m_pOwner->m_vec2200;
    if (std::find(vec.begin(), vec.end(), dwQuestID) != vec.end())
        return (int)(INT_PTR)&vec;
    return VectorPushBackEax(vec, dwQuestID);
}

// sub_5718F0 (manager in eax, ID in edi): the ID out of the completed IDs. eax: the end pointer
// when it is not there, else 0 (memmove_s or the empty tail).
int QuestMgr_RemoveCompletedQuestID(CGObjPC_QuestManager* pMgr, DWORD dwQuestID)
{
    std::vector<DWORD>& vec = pMgr->m_pOwner->m_vec2200;
    std::vector<DWORD>::iterator it = std::find(vec.begin(), vec.end(), dwQuestID);
    if (it == vec.end())
        return VectorEndEax(vec);
    vec.erase(it);
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Part 57: the quest requests of the player, the NPC interaction blocks, the instance dungeon and
// event result infos.

namespace
{

// The raise of sub_5804B0 the quest requests make: no player in edi, 0 in ebx; the owner and the
// event pushed.
inline int QuestMgr_RaiseEvent(CGObjPC_QuestManager* pMgr, DWORD dwQuestID, int nEvent)
{
    return GetSingleton_CQuestManager()->OnQuestDataJob(dwQuestID, NULL, 0,
                                       pMgr->m_pOwner, nEvent, 0);
}

// The answer {by1, by2} of the quest requests.
int QuestMgr_SendAnswer(CGObjPC_QuestManager* pMgr, CMsg* pMsg, BYTE by1, BYTE by2)
{
    pMsg->WriteBytes(&by1, 1);
    pMsg->WriteBytes(&by2, 1);
    return pMgr->m_pOwner->SendMsgToPeer(pMsg);
}

// sub_571970 / sub_571A80: the answer (not checked for NULL) to the request of the quest:
// {2, 1} without it, {2, 2} when bAllowed is FALSE (the send result); else {1, ID} and the event
// raised (its result).
int QuestMgr_AnswerAndRaise(CGObjPC_QuestManager* pMgr, DWORD dwQuestID, WORD wOpcode,
                            BOOL (*pfnAllowed)(BYTE byStatus), int nEvent)
{
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwQuestID);
    CMsg* pMsg = pMgr->m_pOwner->AllocMsgForPeer(wOpcode);
    if (!pData)
        return QuestMgr_SendAnswer(pMgr, pMsg, 2, 1);
    if (!pfnAllowed(pData->m_pRecord->Status))
        return QuestMgr_SendAnswer(pMgr, pMsg, 2, 2);
    BYTE byOK = 1;
    pMsg->WriteBytes(&byOK, 1);
    pMsg->WriteBytes(&dwQuestID, 4);
    pMgr->m_pOwner->SendMsgToPeer(pMsg);
    return QuestMgr_RaiseEvent(pMgr, dwQuestID, nEvent);
}

BOOL IsActiveStatus(BYTE byStatus)
{
    return byStatus == 1 || byStatus == 7 || byStatus == 8;
}

BOOL IsStatus2(BYTE byStatus)
{
    return byStatus == 2;
}

// The first accepted / completed ID of the owner sub_580100 says yes to.
BOOL AnyQuestKeepsJob(std::vector<DWORD>& vec)
{
    for (std::vector<DWORD>::iterator it = vec.begin(); it != vec.end(); ++it)
    {
        if (GetSingleton_CQuestManager()->Sub580100(*it))
            return TRUE;
    }
    return FALSE;
}

} // namespace

// sub_571970 (no callers): 0xB0DB, an active quest (1 / 7 / 8) raises event 23.
int QuestMgr_RequestB0DB(CGObjPC_QuestManager* pMgr, DWORD dwQuestID)
{
    return QuestMgr_AnswerAndRaise(pMgr, dwQuestID, 0xB0DB, IsActiveStatus, 23);
}

// sub_571A80 (no callers): 0xB0D8, a quest of status 2 raises event 7.
int QuestMgr_RequestB0D8(CGObjPC_QuestManager* pMgr, DWORD dwQuestID)
{
    return QuestMgr_AnswerAndRaise(pMgr, dwQuestID, 0xB0D8, IsStatus2, 7);
}

// sub_571B80 (__thiscall manager, quest ID; sub_5167D0): the time limit of the quest goes; event
// 18 of kind 0 to the global handlers with (owner, ID) (3: taken, eax 3). Then 0xB0D9: {2, 2}
// for a quest that is not active, {2, 5} while the owner talks (the send result), else {1, ID},
// event 18 of kind 2 (3: eax 3) and event 8 raised (its result). 0 without the quest.
int QuestMgr_Sub571B80(CGObjPC_QuestManager* pMgr, DWORD dwQuestID)
{
    sQuestManagerData* pData = (sQuestManagerData*)QuestMgr_FindQuestData(pMgr, dwQuestID);
    if (!pData)
        return 0;
    if (pData->m_dwTimeLimit != (DWORD)-1)
        pData->m_dwTimeLimit = (DWORD)-1;

    {
        CGameEventArg arg;
        arg.WriteDWORD((DWORD)pMgr->m_pOwner);
        arg.WriteDWORD(dwQuestID);
        int nResult = g_pGlobalEventHandlers->FireChecked(0, 18, &arg);
        if (nResult == 3)
            return nResult;
    }

    CMsg* pMsg = pMgr->m_pOwner->AllocMsgForPeer(0xB0D9);
    if (!IsActiveStatus(pData->m_pRecord->Status))
        return QuestMgr_SendAnswer(pMgr, pMsg, 2, 2);
    if (pMgr->m_pOwner->m_bTalking)
        return QuestMgr_SendAnswer(pMgr, pMsg, 2, 5);

    QuestRefMap& refs = GameRef_QuestMap();
    refs.find(dwQuestID);                                           // sub_5793B0, unused
    BYTE byOK = 1;
    pMsg->WriteBytes(&byOK, 1);
    pMsg->WriteBytes(&dwQuestID, 4);
    pMgr->m_pOwner->SendMsgToPeer(pMsg);

    // memset_wrap: the argument made again in place.
    CGameEventArg arg;
    arg.WriteDWORD((DWORD)pMgr->m_pOwner);
    arg.WriteDWORD(dwQuestID);
    int nResult = g_pGlobalEventHandlers->FireChecked(2, 18, &arg);
    if (nResult == 3)
        return nResult;
    return QuestMgr_RaiseEvent(pMgr, dwQuestID, 8);
}

// sub_571F10 (__stdcall; CGObjPC slot 165): +0x217C of the owner 0, every active quest (1 / 7 /
// 8) raises event 20. eax: the address of the list.
int QuestMgr_ResetQuestBlock(CGObjPC_QuestManager* pMgr)
{
    pMgr->m_pOwner->m_dw217C = 0;
    for (CGObjPC_QuestManager::QuestList::iterator it = pMgr->m_listQuest.begin();
         it != pMgr->m_listQuest.end(); ++it)
    {
        sQuestManagerData* pData = *it;
        if (IsActiveStatus(pData->m_pRecord->Status))
            QuestMgr_RaiseEvent(pMgr, QuestData_GetQuestID(pData), 20);
    }
    return (int)(INT_PTR)&pMgr->m_listQuest;
}

// sub_571FB0 (name in ecx, manager in edx, value pushed; slot 166): the block of the name (a
// std::string) with its value; asserted and 0 when it is there already, else 1.
BYTE QuestMgr_RegisterNPCInteractionBlock(DWORD dwArg1, CGObjPC_QuestManager* pMgr, DWORD dwArg2)
{
    const std::string& strName = *(const std::string*)dwArg1;
    if (pMgr->m_mapNpcBlock.find(strName) != pMgr->m_mapNpcBlock.end())
    {
        BSAssertFail();
        return 0;
    }
    pMgr->m_mapNpcBlock.insert(CGObjPC_QuestManager::NpcBlockMap::value_type(strName, dwArg2));
    return 1;
}

// sub_572080 (name in ecx, manager in eax, value pushed; slot 167): the block of the name goes
// (another value is asserted); asserted and 0 without it, else 1.
BYTE QuestMgr_UnregisterNPCInteractionBlock(DWORD dwArg1, CGObjPC_QuestManager* pMgr,
                                            DWORD dwArg2)
{
    const std::string& strName = *(const std::string*)dwArg1;
    CGObjPC_QuestManager::NpcBlockMap::iterator it = pMgr->m_mapNpcBlock.find(strName);
    if (it == pMgr->m_mapNpcBlock.end())
    {
        BSAssertFail();
        return 0;
    }
    if (dwArg2 != it->second)
        BSAssertFail();
    pMgr->m_mapNpcBlock.erase(it);
    return 1;
}

// sub_572100 (manager in eax, name in edi; slot 168): 1 when the name has no block.
int QuestMgr_IsInteractionAble(CGObjPC_QuestManager* pMgr, DWORD dwArg1)
{
    const std::string& strName = *(const std::string*)dwArg1;
    return pMgr->m_mapNpcBlock.find(strName) == pMgr->m_mapNpcBlock.end();
}

// sub_572150 (manager in eax; key, value pushed; slot 126): the instance dungeon info of the key.
// eax: the address of the insert's result (a stack address) for a new key, else the value's.
BOOL QuestMgr_SetInsDungeonInfo(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2)
{
    CGObjPC_QuestManager::InsDungeonMap& mapInfo = pMgr->m_mapInsDungeon;
    if (mapInfo.find(dwArg1) == mapInfo.end())
    {
        std::pair<CGObjPC_QuestManager::InsDungeonMap::iterator, bool> res =
            mapInfo.insert(CGObjPC_QuestManager::InsDungeonMap::value_type(dwArg1, dwArg2));
        return (BOOL)(INT_PTR)&res;
    }
    DWORD& dwValue = mapInfo[dwArg1];
    dwValue = dwArg2;
    return (BOOL)(INT_PTR)&dwValue;
}

// sub_5721D0 (manager in eax, key pushed; slot 127): the info of the key, 0 without one.
int QuestMgr_GetInsDungeonInfo(CGObjPC_QuestManager* pMgr, DWORD dwArg1)
{
    CGObjPC_QuestManager::InsDungeonMap& mapInfo = pMgr->m_mapInsDungeon;
    if (mapInfo.find(dwArg1) == mapInfo.end())
        return 0;
    return (int)mapInfo[dwArg1];
}

// sub_572230 (manager in eax; event, kind, result pushed; slot 128): the result info of the event
// (new from the pool for a new event). eax: the address of the insert's result (a stack address)
// for a new event, else the info.
BOOL QuestMgr_SetEventResultInfo(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2,
                                 DWORD dwArg3)
{
    CGObjPC_QuestManager::EventResultMap& mapInfo = pMgr->m_mapEventResult;
    if (mapInfo.find(dwArg1) == mapInfo.end())
    {
        sEventResult* pResult = EventResult_New();
        pResult->m_byResult = (BYTE)dwArg3;
        pResult->m_byKind = (BYTE)dwArg2;
        std::pair<CGObjPC_QuestManager::EventResultMap::iterator, bool> res =
            mapInfo.insert(CGObjPC_QuestManager::EventResultMap::value_type(dwArg1, pResult));
        return (BOOL)(INT_PTR)&res;
    }
    mapInfo[dwArg1]->m_byKind = (BYTE)dwArg2;
    sEventResult* pResult = mapInfo[dwArg1];
    pResult->m_byResult = (BYTE)dwArg3;
    return (BOOL)(INT_PTR)pResult;
}

// sub_5722D0 (manager in eax; event, kind pushed; slot 129): the result of the event when its
// kind matches, else 0.
BYTE QuestMgr_GetEventResultInfo(CGObjPC_QuestManager* pMgr, DWORD dwArg1, DWORD dwArg2)
{
    CGObjPC_QuestManager::EventResultMap& mapInfo = pMgr->m_mapEventResult;
    if (mapInfo.find(dwArg1) == mapInfo.end())
        return 0;
    if (mapInfo[dwArg1]->m_byKind != (BYTE)dwArg2)
        return 0;
    return mapInfo[dwArg1]->m_byResult;
}

// sub_572340 (manager in ebx; CGObjPC slot 203, sub_5122B0): 1 when sub_580100 says yes to an
// accepted or completed quest ID of the owner (leaving the job is refused), else 0.
int CGObjPC_QuestManager::Sub572340()
{
    if (AnyQuestKeepsJob(m_pOwner->m_vec21F0))
        return 1;
    if (AnyQuestKeepsJob(m_pOwner->m_vec2200))
        return 1;
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Part 58: the quest data writers. The callers drop what they leave in eax (the last write's
// or the vector erase's internals), so they return nothing here.

namespace
{

// The contents whose state is set (written once, then the state is cleared).
BYTE QuestData_CountChangedContents(const sQuestManagerData* pData)
{
    BYTE byCount = 0;
    for (sQuestManagerData::ContentsMap::const_iterator it = pData->m_mapContents.begin();
         it != pData->m_mapContents.end(); ++it)
    {
        if (it->second->m_dwState)
            ++byCount;
    }
    return byCount;
}

// The DWORDs from +26 on; m_by25 is not checked against the three of the record (a larger
// count reads on past the end of the contents).
inline DWORD QuestContents_GetValue(const sQuestContents* pContents, int i)
{
    return (&pContents->m_dw26)[i];
}

}   // namespace

// sub_578140
void QuestData_WriteToStream(CByteStream* pStream, sQuestManagerData* pData, BYTE byMask)
{
    pStream->Write<BYTE>(byMask);
    if (byMask & 0x01)
        BSAssertFail();
    if (byMask & 0x04)
        pStream->Write<DWORD>(pData->m_dwTimeLimit);
    if (byMask & 0x08)
        pStream->Write<BYTE>(pData->m_pRecord->Status);
    if (byMask & 0x10)
    {
        pStream->Write<BYTE>(QuestData_CountChangedContents(pData));
        for (sQuestManagerData::ContentsMap::iterator it = pData->m_mapContents.begin();
             it != pData->m_mapContents.end(); ++it)
        {
            sQuestContents* pContents = it->second;
            if (!pContents->m_dwState)
                continue;
            pStream->Write<BYTE>(it->first);
            pStream->Write<BYTE>(pContents->m_by32);
            pStream->WriteString(pContents->m_strText.c_str());
            pStream->Write<BYTE>(pContents->m_by25);
            for (int i = 0; i < pContents->m_by25; ++i)
                pStream->Write<DWORD>(QuestContents_GetValue(pContents, i));
            it->second->m_dwState = 0;
        }
    }
    if (byMask & 0x40)
    {
        pStream->Write<BYTE>((BYTE)pData->m_vecNpcID.size());
        for (std::vector<DWORD>::iterator it = pData->m_vecNpcID.begin();
             it != pData->m_vecNpcID.end(); ++it)
        {
            pStream->Write<DWORD>(*it);
        }
        pData->m_vecNpcID.erase(pData->m_vecNpcID.begin(), pData->m_vecNpcID.end());
    }
}

// sub_5785E0: the same into a message (the contents text with CMsg's WORD-length string).
void __stdcall QuestData_WriteToMsg(sQuestManagerData* pData, CMsg* pMsg, BYTE byMask)
{
    pMsg->WriteBytes(&byMask, 1);
    if (byMask & 0x01)
        BSAssertFail();
    if (byMask & 0x04)
        pMsg->WriteBytes(&pData->m_dwTimeLimit, 4);
    if (byMask & 0x08)
        pMsg->WriteBytes(&pData->m_pRecord->Status, 1);
    if (byMask & 0x10)
    {
        BYTE byCount = QuestData_CountChangedContents(pData);
        pMsg->WriteBytes(&byCount, 1);
        for (sQuestManagerData::ContentsMap::iterator it = pData->m_mapContents.begin();
             it != pData->m_mapContents.end(); ++it)
        {
            sQuestContents* pContents = it->second;
            if (!pContents->m_dwState)
                continue;
            pMsg->WriteBytes(&it->first, 1);
            pMsg->WriteBytes(&pContents->m_by32, 1);
            *pMsg << pContents->m_strText;
            pMsg->WriteBytes(&pContents->m_by25, 1);
            for (int i = 0; i < pContents->m_by25; ++i)
                pMsg->WriteBytes(&pContents->m_dw26 + i, 4);
            it->second->m_dwState = 0;
        }
    }
    if (byMask & 0x40)
    {
        BYTE byCount = (BYTE)pData->m_vecNpcID.size();
        pMsg->WriteBytes(&byCount, 1);
        for (std::vector<DWORD>::iterator it = pData->m_vecNpcID.begin();
             it != pData->m_vecNpcID.end(); ++it)
        {
            DWORD dwNpcID = *it;
            pMsg->WriteBytes(&dwNpcID, 4);
        }
        pData->m_vecNpcID.erase(pData->m_vecNpcID.begin(), pData->m_vecNpcID.end());
    }
}
