#include "AIStateManager.h"

#include <utility>

#include "ServerCommon/RefData/ReferenceData.h"         // RefTacticsRow
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "AITactics.h"

// 0xC66BD8: the reference tactics whose SPAWN state is CAISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN.
#define AI_CUSTOM_SPAWN_SHYTAN(TACTICS_ID)                                              \
    { TACTICS_ID, { AI_STATE_CUSTOM_SPAWN_SUMMON_SHYTAN, -1, -1, -1, -1, -1, -1, -1, -1, \
                    -1, -1, -1, -1, -1, -1, -1 } }

const AI_CUSTOM_STATE_ROW g_aAICustomStateRow[] =
{
    AI_CUSTOM_SPAWN_SHYTAN(241),  AI_CUSTOM_SPAWN_SHYTAN(2550), AI_CUSTOM_SPAWN_SHYTAN(2710),
    AI_CUSTOM_SPAWN_SHYTAN(2660), AI_CUSTOM_SPAWN_SHYTAN(2740), AI_CUSTOM_SPAWN_SHYTAN(2750),
    AI_CUSTOM_SPAWN_SHYTAN(2760), AI_CUSTOM_SPAWN_SHYTAN(2770), AI_CUSTOM_SPAWN_SHYTAN(2780),
    AI_CUSTOM_SPAWN_SHYTAN(2790), AI_CUSTOM_SPAWN_SHYTAN(2800), AI_CUSTOM_SPAWN_SHYTAN(2810),
    AI_CUSTOM_SPAWN_SHYTAN(2820), AI_CUSTOM_SPAWN_SHYTAN(2830), AI_CUSTOM_SPAWN_SHYTAN(2840),
    AI_CUSTOM_SPAWN_SHYTAN(2850), AI_CUSTOM_SPAWN_SHYTAN(2860), AI_CUSTOM_SPAWN_SHYTAN(2872),
    AI_CUSTOM_SPAWN_SHYTAN(2880), AI_CUSTOM_SPAWN_SHYTAN(2890), AI_CUSTOM_SPAWN_SHYTAN(2910),
    AI_CUSTOM_SPAWN_SHYTAN(2912), AI_CUSTOM_SPAWN_SHYTAN(2914), AI_CUSTOM_SPAWN_SHYTAN(2916),
    AI_CUSTOM_SPAWN_SHYTAN(2918), AI_CUSTOM_SPAWN_SHYTAN(2920), AI_CUSTOM_SPAWN_SHYTAN(2922),
    AI_CUSTOM_SPAWN_SHYTAN(2924), AI_CUSTOM_SPAWN_SHYTAN(2927), AI_CUSTOM_SPAWN_SHYTAN(2928),
    { 0, { 0 } },
};

#undef AI_CUSTOM_SPAWN_SHYTAN

AICustomStateMap* g_pAICustomStateMap = NULL;

CAIStateManager g_AIStateManager;

CAIStateManager::CAIStateManager()
{
}

CAIStateManager::~CAIStateManager()
{
    Release();
    // The vector frees its buffer next; the singleton is cleared after it (the original clears
    // the vector fields first, then 0xD6A978).
    std::vector<CAIStateAllocator*>().swap(m_vecAllocator);
}

int CAIStateManager::Initialize()
{
    BuildCustomStateMap();
    m_vecAllocator.resize(2, NULL);
    CAIStateAllocator* pAllocator = new CAllocator_CAISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN(
        "CAISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN");
    m_vecAllocator.at(AI_STATE_CUSTOM_SPAWN_SUMMON_SHYTAN - AI_STATE_CUSTOM_FIRST) = pAllocator;
    return 1;
}

void CAIStateManager::Release()
{
    ReleaseCustomStateMap();
    if (m_vecAllocator.empty())
        return;
    for (BYTE i = 0; i < 2; ++i)
    {
        CAIStateAllocator* pAllocator = m_vecAllocator.at(i);
        if (pAllocator)
            delete pAllocator;
    }
    m_vecAllocator.clear();
}

int CAIStateManager::InstallCustomStates(AI::CTactics* pTactics, AIStateVector* pStates,
                                         AIStateVector* pSaved)
{
    const AI_CUSTOM_STATE_ROW* pRow = FindCustomStates(pTactics->m_pRef->TacticsID);
    if (!pRow)
        return 1;
    for (BYTE i = 0; i < AI_STATE_COUNT; ++i)
    {
        int nStateID = pRow->anStateID[i];
        if (nStateID < 0)
            continue;
        CAIState* pState = pStates->at(i);
        pSaved->at(i) = pState;
        CAIStateAllocator* pAllocator = m_vecAllocator.at(nStateID - AI_STATE_CUSTOM_FIRST);
        if (!pAllocator)
        {
            LogPrintf(0x2000001, "Customize AIStateAllocator is not exist!!! STATEID[%d]",
                      nStateID);
            continue;
        }
        CAIState*& rState = pStates->at(i);
        rState = pAllocator->Alloc();
        pStates->at(i)->m_pTactics = pTactics;
    }
    return 1;
}

int CAIStateManager::RestoreStates(AI::CTactics* pTactics, AIStateVector* pStates,
                                   AIStateVector* pSaved)
{
    if (!FindCustomStates(pTactics->m_pRef->TacticsID))
        return 1;
    for (BYTE i = 0; i < AI_STATE_COUNT; ++i)
    {
        CAIState* pSavedState = pSaved->at(i);
        if (!pSavedState)
            continue;
        CAIState* pCustom = pStates->at(i);
        pStates->at(i) = pSavedState;
        pSaved->at(i) = NULL;
        CAIStateAllocator* pAllocator =
            m_vecAllocator.at((DWORD)pCustom->m_wStateID - AI_STATE_CUSTOM_FIRST);
        if (pAllocator)
        {
            pAllocator->Free(pCustom);
        }
        else
        {
            BSAssertFail();
            LogPrintf(0x2000001, "Oops!!! Allocator is not exist!! FreeItem Failed!! STATEID[%d]",
                      (DWORD)pCustom->m_wStateID);
        }
    }
    return 1;
}

void CAIStateManager::BuildCustomStateMap()
{
    g_pAICustomStateMap = new AICustomStateMap;
    for (const AI_CUSTOM_STATE_ROW* pRow = g_aAICustomStateRow; pRow->dwTacticsID; ++pRow)
        g_pAICustomStateMap->insert(std::make_pair(pRow->dwTacticsID, pRow));
}

void CAIStateManager::ReleaseCustomStateMap()
{
    if (!g_pAICustomStateMap)
        return;
    g_pAICustomStateMap->clear();
    if (g_pAICustomStateMap)
    {
        delete g_pAICustomStateMap;
        g_pAICustomStateMap = NULL;
    }
}

const AI_CUSTOM_STATE_ROW* CAIStateManager::FindCustomStates(DWORD dwTacticsID)
{
    AICustomStateMap::const_iterator it = g_pAICustomStateMap->find(dwTacticsID);
    if (it == g_pAICustomStateMap->end())
        return NULL;
    return it->second;
}
