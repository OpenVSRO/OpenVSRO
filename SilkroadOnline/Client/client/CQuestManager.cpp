#include "CQuestManager.h"

#include <stdlib.h>                 // free (operator new is malloc in this CRT)
#include <new>
#include "BSLib/BSDebug.h"          // BSDebugOutput (0x49D640)
#include "SQuest.h"
#include "SQuestStateRecord.h"

// 0x8BA070
CQuestManager::CQuestManager()
{
}

// 0x8B9E80 (scalar deleting destructor 0x8BA160)
CQuestManager::~CQuestManager()
{
}

// 0x8B8F00
void CQuestManager::ClearQuests()
{
    for ( StateMap::iterator it = m_mapStates.begin(); it != m_mapStates.end(); ++it )
        free(it->second);
    m_mapStates.clear();
    m_mapNpcQuests.clear();     // its states are gone (the original keeps the pointers)

    for ( QuestList::iterator it = m_listQuests.begin(); it != m_listQuests.end(); ++it )
    {
        if ( *it )
            delete *it;     // slot 0, flags 1
    }
    m_listQuests.clear();

    m_mapQuests.clear();
}

// 0x8B9070
void CQuestManager::RebuildActiveQuestIndex()
{
    m_mapNpcQuests.clear();
    for ( StateMap::iterator it = m_mapStates.begin(); it != m_mapStates.end(); ++it )
    {
        SQuestStateRecord* pState = it->second;
        if ( pState->byFlags & SQuestStateRecord::FLAG_HAS_EXTRA )
        {
            if ( m_mapNpcQuests.find(pState->dwExtra) == m_mapNpcQuests.end() )
                m_mapNpcQuests.insert(std::make_pair(pState->dwExtra, pState));
        }
    }
}

// 0x8B9150
SQuestStateRecord* CQuestManager::FindActiveQuest(DWORD dwNpcGID)
{
    NpcMap::iterator it = m_mapNpcQuests.find(dwNpcGID);
    if ( it == m_mapNpcQuests.end() )
        return NULL;
    return it->second;
}

// 0x8B91B0
void CQuestManager::RemoveQuestEntry(DWORD dwQuestId)
{
    QuestMap::iterator it = m_mapQuests.find(dwQuestId);
    if ( it == m_mapQuests.end() )
    {
        // CP949: "a quest that does not exist (remove) : %d".
        BSDebugOutput("CQuestManager:\xc1\xb8\xc0\xe7\xc7\xcf\xc1\xf6 \xbe\xca\xb4\xc2 \xc4\xf9\xbd\xba\xc6\xae(\xc1\xa6\xb0\xc5) : %d",
                      dwQuestId);
        BSDebugOutput("CQuestManager: Skip and return");
        return;
    }
    SQuest* pQuest = it->second;
    for ( QuestList::iterator itList = m_listQuests.begin(); itList != m_listQuests.end(); ++itList )
    {
        if ( *itList == it->second )
        {
            m_listQuests.erase(itList);
            break;
        }
    }
    m_mapQuests.erase(it);
    delete pQuest;      // the record AddQuest allocated; nothing owns it after the erases
}

// 0x8B9290
SQuest* CQuestManager::FindQuest(DWORD dwQuestId)
{
    QuestMap::iterator it = m_mapQuests.find(dwQuestId);
    if ( it == m_mapQuests.end() )
        return NULL;
    return it->second;
}

// 0x8B9820
void CQuestManager::AddQuestState(DWORD dwQuestId, const SQuestStateRecord* pRecord)
{
    // A raw operator new block (ClearQuests / RemoveQuestState free it with free).
    SQuestStateRecord* pState = static_cast<SQuestStateRecord*>(::operator new(sizeof(SQuestStateRecord)));
    *pState = *pRecord;
    m_mapStates.insert(std::make_pair(dwQuestId, pState));
    RebuildActiveQuestIndex();
}

// 0x8B98A0
void CQuestManager::RemoveQuestState(DWORD dwQuestId)
{
    StateMap::iterator it = m_mapStates.find(dwQuestId);
    if ( it == m_mapStates.end() )
        return;                 // an unknown id (the original frees the end node's value)
    free(it->second);
    m_mapStates.erase(it);
    RebuildActiveQuestIndex();
}

// 0x8B9B00
void CQuestManager::UpdateQuestState(BYTE byKind, DWORD dwQuestId, const SQuestStateRecord* pRecord)
{
    if ( byKind == 0 )
        AddQuestState(dwQuestId, pRecord);
    else if ( byKind == 1 )
        RemoveQuestState(dwQuestId);
}

// 0x8B9910
void CQuestManager::AddObjectiveId(DWORD dwId)
{
    m_listObjectiveIds.push_back(dwId);
}

// 0x8BA1F0
void CQuestManager::AddQuest(const SQuestInfo* pInfo)
{
    SQuest* pQuest = new SQuest;
    pQuest->Assign(*pInfo);             // 0x8B9680
    pQuest->ResolveQuestData();         // 0x8B5DB0
    if ( m_mapQuests.find(pQuest->m_questId) == m_mapQuests.end() )
    {
        m_mapQuests.insert(std::make_pair(pQuest->m_questId, pQuest));
        m_listQuests.push_back(pQuest);
    }
    else
    {
        delete pQuest;
    }
}
