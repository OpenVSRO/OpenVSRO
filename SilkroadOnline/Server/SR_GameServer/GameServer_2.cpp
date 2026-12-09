#include "SR_GameServer/QuestManager.h"

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefRecords.h"            // RefQuest
#include "ServerCommon/ReferenceData.h"         // CReferenceData::m_mapQuest
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameEventArg.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/QuestGameServer.h"
#include "SR_GameServer/Quest/NormalEvent.h"
#include "BSLib/StlInternals.h"

// ---------------------------------------------------------------------------------------------
// Defined elsewhere

// 0xD6A9F0: the event handlers of the game (provided by GS88).
extern CEventHandlers* g_pGlobalEventHandlers;

// sub_915470 (GS189): the quest scripts set up with g_pQuestGameServer. Returns 1.
BYTE QuestScripts_Initialize();

namespace
{

// What push_back leaves in eax when it does not grow the vector: the new end. A push_back that
// reallocates leaves the result of its insert helper instead (library internals).
template <class V>
inline int VectorEnd(V& vec)
{
    return (int)(INT_PTR)StlEndPointer(vec);
}

}  // namespace

Quest::CQuestManager g_QuestManager;

// ---------------------------------------------------------------------------------------------
// The functions of the manager

BYTE Quest::CQuestManager::Initialize()
{
    CReferenceData::RefQuestMap& map =
        ((CReferenceData*)GetSingleton_CGameReferenceData())->m_mapQuest;
    size_t nCount = map.size();
    CReferenceData::RefQuestMap::iterator it = map.begin();
    for (size_t i = 0; i < nCount; ++i, ++it)
    {
        const RefQuest* pRef = it->second;
        m_mapCodeName.insert(
            Quest::CQuestManager::CodeNameMap::value_type(pRef->CodeName, pRef));
    }
    QuestScripts_Initialize();
    return 1;
}

int Quest::CQuestManager::Sub57FFE0(DWORD dwArg1, DWORD dwArg2)
{
    CQuestBase* pQuest = (CQuestBase*)(DWORD_PTR)dwArg2;
    if (pQuest->IsEvent())
    {
        g_vecEventObject.push_back(pQuest);
    }
    else
    {
        Quest::CQuestManager::QuestMap::iterator it = m_mapQuest.find(dwArg1);
        if (it != m_mapQuest.end())
        {
            // "RegisterQuest error: the quest is not registered or a duplicate quest"
            return LogPrintf(0x1000000,
                             "RegisterQuest\xBF\xA1\xB7\xAF : \xC4\xF9\xBD\xBA\xC6\xAE \xB5\xEE"
                             "\xB7\xCF \xC0\xCC \xBE\xC8\xB5\xC7\xBE\xFA\xB0\xC5\xB3\xAA \xC1\xDF"
                             "\xBA\xB9 \xC4\xF9\xBD\xBA\xC6\xAE  [%d][%s]",
                             dwArg1, pQuest->GetName());
        }
        m_mapQuest.insert(Quest::CQuestManager::QuestMap::value_type(dwArg1, pQuest));
        if (pQuest->IsAutoQuest())
            g_vecAutoQuest.push_back(pQuest);
    }
    // eax: the BYTE of slot 12 over what the call left in the upper bytes.
    int nGlobal = pQuest->IsGlobalEvent();
    if ((BYTE)nGlobal != 1)
        return nGlobal;
    g_vecGlobalEventID.push_back(dwArg1);
    return VectorEnd(g_vecGlobalEventID);
}

int Quest::CQuestManager::CheckEventSlot0(DWORD dwID, DWORD dwArg)
{
    return m_pEventHandler->CheckEvent0(dwID, dwArg);
}

BOOL Quest::CQuestManager::GetObjEventIDs(CGObjChar* pObj, std::vector<DWORD>* pvecID)
{
    return m_pEventHandler->GetObjEventIDs(pObj, pvecID);
}

int Quest::CQuestManager::CheckEventSlot2(DWORD dwID, CGObj* pObj)
{
    return m_pEventHandler->CheckEvent2(dwID, pObj);
}

int Quest::CQuestManager::CheckEventSlot3(DWORD dwID, int nEvent, DWORD dwArg)
{
    return m_pEventHandler->CheckEvent3(dwID, nEvent, dwArg);
}

BOOL Quest::CQuestManager::GetKind53EventIDs(std::vector<DWORD>* pvecID)
{
    return m_pEventHandler->GetKind53EventIDs(pvecID);
}

int Quest::CQuestManager::Sub580100(DWORD dwQuestID)
{
    return m_pEventHandler->CheckQuest5(dwQuestID);
}

int Quest::CQuestManager::Sub580130(DWORD dwArg1)
{
    CQuestBase* pQuest = FindQuest(dwArg1);
    if (!pQuest)
        return 0;
    return pQuest->GetMinLevel();
}

int Quest::CQuestManager::Sub580150(DWORD dwArg1, DWORD dwArg2)
{
    Quest::CQuestManager::ValueMap& map = m_mapValue;
    if (map.find(dwArg1) == map.end())
    {
        if ((int)dwArg2 <= 0)
            return BSAssertFail();
        std::pair<Quest::CQuestManager::ValueMap::iterator, bool> result =
            map.insert(Quest::CQuestManager::ValueMap::value_type(dwArg1, dwArg2));
        return (int)(INT_PTR)&result;
    }
    DWORD& dwValue = map[dwArg1];
    dwValue += dwArg2;
    return (int)(INT_PTR)&dwValue;
}

int Quest::CQuestManager::Sub5801E0(DWORD dwArg1)
{
    Quest::CQuestManager::ValueMap::iterator it = m_mapValue.find(dwArg1);
    if (it == m_mapValue.end())
        return 0;
    return (int)it->second;
}

int Quest::CQuestManager::Sub580240(DWORD dwArg2, DWORD dwArg1)
{
    std::vector<DWORD>& vec = m_vecValue;
    for (std::vector<DWORD>::iterator it = vec.begin(); it != vec.end(); ++it)
    {
        if (dwArg1 != *it)
            continue;
        if (dwArg2)
            BSAssertFail();
        else
            // BUG(GS-1171): the loop goes on with ++ after the erase: the next value is skipped
            // and erasing the last one steps past the end (std::out_of_range).
            vec.erase(it);
    }
    if (dwArg2)
    {
        vec.push_back(dwArg1);
        return VectorEnd(vec);
    }
    return (int)(INT_PTR)&vec;
}

int Quest::CQuestManager::Sub5802D0(DWORD dwArg1)
{
    for (std::vector<DWORD>::iterator it = m_vecValue.begin();
         it != m_vecValue.end(); ++it)
    {
        if (dwArg1 == *it)
            return 0;
    }
    return 1;
}

CQuestBase* Quest::CQuestManager::FindQuest(DWORD dwQuestID)
{
    Quest::CQuestManager::QuestMap::iterator it = m_mapQuest.find(dwQuestID);
    if (it == m_mapQuest.end())
        return NULL;
    return it->second;
}

BOOL Quest::CQuestManager::RaiseUseItemEvent(CGObjPC* pPC, CGItem* pItem)
{
    for (Quest::CQuestManager::QuestMap::iterator it = m_mapQuest.begin();
         it != m_mapQuest.end(); ++it)
    {
        DWORD dwID = it->first;
        if (!CheckEventSlot3(dwID, 22, (DWORD)(DWORD_PTR)pItem))
            continue;
        CQuestBase* pQuest = it->second;
        if (!pQuest)
        {
            // "RaiseEvent error: the quest cannot be found"
            LogPrintf(0x1000000,
                      "RaiseEvent\xBF\xA1\xB7\xAF : \xC7\xD8\xB4\xE7 \xC4\xF9\xBD\xBA\xC6\xAE"
                      "\xB8\xA6 \xC3\xA3\xC0\xBB \xBC\xF6 \xBE\xF8\xB4\xD9 [%d]",
                      dwID);
            return FALSE;
        }
        if (pQuest->CheckRaise((DWORD)(DWORD_PTR)pPC, (DWORD)(DWORD_PTR)pItem))
            return TRUE;
    }
    for (std::vector<CQuestBase*>::iterator it = g_vecEventObject.begin();
         it != g_vecEventObject.end(); ++it)
    {
        CQuestBase* pEvent = *it;
        if (!pEvent)
            return FALSE;
        if (CheckEventSlot3(pEvent->GetID(), 22, (DWORD)(DWORD_PTR)pItem) &&
            pEvent->CheckRaise((DWORD)(DWORD_PTR)pPC, (DWORD)(DWORD_PTR)pItem))
            return TRUE;
    }
    return FALSE;
}

int Quest::CQuestManager::OnQuestDataJob(DWORD dwQuestID, CGObjPC* pPC, int nKind, CGObjPC* pPC2,
                                         int nFive, int nZero)
{
    DWORD dwArg1 = (DWORD)(DWORD_PTR)pPC2;
    DWORD dwPlayer = (DWORD)(DWORD_PTR)pPC;
    if (!nZero)
    {
        CQuestBase* pObj;
        if (dwQuestID >= 10000)
        {
            pObj = Quest::CQuestManager::FindEventObject(dwQuestID);
            if (!pObj)
            {
                // "Event:RaiseEvent error: the event cannot be found"
                return LogPrintf(0x1000000,
                                 "Event:RaiseEvent\xBF\xA1\xB7\xAF : \xC7\xD8\xB4\xE7 Event"
                                 "\xB8\xA6 \xC3\xA3\xC0\xBB \xBC\xF6 \xBE\xF8\xB4\xD9 [%d]",
                                 dwQuestID);
            }
        }
        else
        {
            pObj = FindQuest(dwQuestID);
            if (!pObj)
            {
                // "Quest:RaiseEvent error: the quest cannot be found"
                return LogPrintf(0x1000000,
                                 "Quest:RaiseEvent\xBF\xA1\xB7\xAF : \xC7\xD8\xB4\xE7 \xC4\xF9"
                                 "\xBD\xBA\xC6\xAE\xB8\xA6 \xC3\xA3\xC0\xBB \xBC\xF6 \xBE\xF8"
                                 "\xB4\xD9 [%d]",
                                 dwQuestID);
            }
        }
        return pObj->RaiseEvent(dwArg1, nFive, nKind, dwPlayer);
    }

    for (Quest::CQuestManager::QuestMap::iterator it = m_mapQuest.begin();
         it != m_mapQuest.end(); ++it)
    {
        CQuestBase* pQuest = it->second;
        if (!pQuest)
        {
            // "All RaiseEvent error: a missing quest is in there"
            return LogPrintf(0x1000000,
                             "All RaiseEvent\xBF\xA1\xB7\xAF : \xBE\xF8\xB4\xC2 \xC4\xF9\xBD\xBA"
                             "\xC6\xAE\xB0\xA1 \xB5\xE9\xBE\xEE\xB0\xA1 \xC0\xD6\xB1\xB8\xB8\xB8");
        }
        pQuest->RaiseEvent(dwArg1, nFive, nKind, dwPlayer);
    }
    for (std::vector<CQuestBase*>::iterator it = g_vecEventObject.begin();
         it != g_vecEventObject.end(); ++it)
    {
        if (!*it)
        {
            // "All RaiseEvent error: a missing event is in there"
            return LogPrintf(0x1000000,
                             "All RaiseEvent\xBF\xA1\xB7\xAF : \xBE\xF8\xB4\xC2 \xC0\xCC\xBA\xA5"
                             "\xC6\xAE\xB0\xA1 \xB5\xE9\xBE\xEE\xB0\xA1 \xC0\xD6\xB3\xD7");
        }
        (*it)->RaiseEvent(dwArg1, nFive, nKind, dwPlayer);
    }
    return VectorEnd(g_vecEventObject);
}

int Quest::CQuestManager::OnQuestAdded(DWORD dwQuestID, CGObjPC* pPC)
{
    int nResult;
    {
        CGameEventArg arg;
        arg.WriteDWORD((DWORD)(DWORD_PTR)pPC);
        arg.WriteDWORD(dwQuestID);
        nResult = g_pGlobalEventHandlers->FireChecked(0, 17, &arg);
    }
    if (nResult == 3)
        return nResult;
    CQuestBase* pQuest = FindQuest(dwQuestID);
    if (!pQuest)
        return 0;
    pQuest->OnAccepted(pPC);
    CGameEventArg arg;
    arg.WriteDWORD((DWORD)(DWORD_PTR)pPC);
    arg.WriteDWORD(dwQuestID);
    return g_pGlobalEventHandlers->FireChecked(2, 17, &arg);
}

const BYTE* Quest::CQuestManager::FindQuestByCodeName(const char* pszCodeName)
{
    Quest::CQuestManager::CodeNameMap::iterator it =
        m_mapCodeName.find(std::string(pszCodeName));
    if (it == m_mapCodeName.end())
        return NULL;
    return (const BYTE*)it->second;
}

// The same function (0x580900) under the name of GItemExpendableUse.h.
const BYTE* Quest::CQuestManager::FindQuestByName(const char* pszName)
{
    return FindQuestByCodeName(pszName);
}

CQuestBase* __stdcall Quest::CQuestManager::FindEventObject(DWORD dwEventID)
{
    for (std::vector<CQuestBase*>::iterator it = g_vecEventObject.begin();
         it != g_vecEventObject.end(); ++it)
    {
        CQuestBase* pEvent = *it;
        if (pEvent->GetID() == dwEventID)
            return pEvent;
    }
    BSAssertFail();
    return NULL;
}

int Quest::CQuestManager::OnEventAdded(DWORD dwEventID, CGObjPC* pPC)
{
    CQuestBase* pEvent = Quest::CQuestManager::FindEventObject(dwEventID);
    if (!pEvent)
        return 0;
    return pEvent->OnAccepted(pPC);
}

int Quest::CQuestManager::Update()
{
    return g_pQuestGameServer->UpdateTimers();
}
