#include "SR_GameServer/GameAI.h"

#include <math.h>

#include <list>
#include <stdlib.h>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefDataObj.h"            // RefObjCommon
#include "ServerCommon/ReferenceData.h"         // RefTacticsRow, RefHiveRow
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/AINavDataManager.h"
#include "SR_GameServer/AIStateManager.h"
#include "SR_GameServer/GameExtern.h"              // g_pGameAI
#include "SR_GameServer/GameTime.h"                // GameConfig_GetValue
#include "EngineCommon/EngineMath.h"                // RegionID::GetOffset, Vector3::Normalize
#include "SR_GameServer/GameServerExtern.h"        // GetSingleton_CGameWorldMgr
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GameWorldExtern.h"         // CGObj::GetPlace
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameEventArg.h"
#include "SR_GameServer/EventArg.h"

// ---------------------------------------------------------------------------------------------
// AI::CSquad

// ---------------------------------------------------------------------------------------------
// Provided by GS76: what CGameAI calls.

// The game worlds and their layers: CGameWorld::GetID / GetLayers / GetLayerList,
// CGameWorldLayer::GetHiveSlots / GetLayerID (GameWorld.h).
// The worlds of the manager (+04; the size +0C is read as a WORD).
typedef CGameWorldMgr::WorldMap GameWorldMap;                   // CGameWorldMgr::GetWorlds

namespace
{

// ---------------------------------------------------------------------------------------------
// The direction tables


// Inlined by sub_54A990 / sub_54AB10: +X turned by nDegree around Y ((cos, 0, -sin) as the
// rotation of (1, 0, 0) about the origin), normalised. The factor is the float of pi / 180.
void MakeYawDirection(int nDegree, Vector3* pvOut)
{
    float fOne = 1.0f - 0.0f;
    float fZero = 0.0f - 0.0f;
    float fRadian = (float)((double)nDegree * EngineAngle::RadiansPerDegree);
    float fSin = (float)sin((double)fRadian);
    float fCos = (float)cos((double)fRadian);
    Vector3 v;
    v.x = fOne * fCos + fZero * fSin + 0.0f;
    v.z = fCos * fZero - fSin * fOne + 0.0f;
    v.x = v.x - 0.0f;
    v.z = v.z - 0.0f;
    v.y = 0.0f;
    v.Normalize();
    pvOut->x = v.x;
    pvOut->y = v.y;
    pvOut->z = v.z;
}

// sub_54BBF0 (instance in eax; hives pushed): one spawn slot per hive (the vector is resized to
// the hive count), each with one nest slot per nest of the hive. Returns 1.
int GameWorldInstance_BuildHiveSlots(CGameWorldLayer* pInstance, CGameAI::HiveMap* pHives)
{
    std::vector<AI::AI_HIVE_SLOT>* pSlots = pInstance->GetHiveSlots();
    pSlots->resize(pHives->size());
    for (CGameAI::HiveMap::iterator it = pHives->begin(); it != pHives->end(); ++it)
    {
        AI::CAIHive* pHive = it->second;
        AI::AI_HIVE_SLOT& slot = pSlots->at(pHive->m_dwIndex);
        AI::AI_NEST_SLOT init;
        // The original stores +04 .. +0C as the float 0.
        init.dwDelay = 0;
        init.dwCount = 0;
        init.fRate = 0.0f;
        init.dwLastTime = 0;
        init.dwRateDelay = 0;
        init.bNoRespawnType = 1;
        init.dwRespawn = 1;
        init.dwMaxTotalCount = 0;
        slot.dw34 = 0;
        slot.vecNest.resize(pHive->m_mapNest.size(), init);

        std::vector<AI::CNest*>::iterator itNest = pHive->m_vecNest.begin();
        DWORD dwCount = (DWORD)pHive->m_mapNest.size();
        for (DWORD i = 0; i < dwCount; ++i, ++itNest)
        {
            AI::CNest* pNest = *itNest;
            AI::AI_NEST_SLOT& nest = slot.vecNest.at(i);
            nest.dwLastTime = 0;
            const RefNestRow* pRef = pNest->m_pRef;
            nest.bNoRespawnType = pRef->Type == 0;
            nest.dwRespawn = pRef->Respawn;
            nest.dwMaxTotalCount = pRef->MaxTotalCount;
            pNest->BindSlot(&nest);
        }
        slot.pSpawnNest = pHive->GetSlotValue();
    }
    return 1;
}

}  // namespace

DWORD g_dwAITick;

Vector3 g_avAIDirection[36];

DWORD AI_InitDirections()
{
    DWORD dwResult = 0;
    for (int nDegree = 5; nDegree < 365; nDegree += 10)
    {
        Vector3* pvDir = &g_avAIDirection[(nDegree - 5) / 10];
        MakeYawDirection(nDegree, pvDir);
        dwResult = *(DWORD*)&pvDir->x;
    }
    return dwResult;
}

// ---------------------------------------------------------------------------------------------
// CGameAI: life time


CGameAI g_GameAI;

// The pool's constructor is sub_54C950 (CChunkAllocatorST<CMsg>, called with no init function and
// the name; parameter 0 and 500 items per block are folded into that copy).
CGameAI::CGameAI()
    : m_MsgPool(NULL, 0, 500, "AI::CMsg")
{
    m_pSquadManager = NULL;
    m_dwLastUpdate = 0;
}

CGameAI::~CGameAI()
{
    Release();
}

// Not in the original: the size of the tactics pool and the part of it kept for the objects of the players
// (server.cfg AITacticsCount, AITacticsReserve).
static DWORD s_dwTacticsReserve = 1000;

static DWORD GameAI_ReadCount(const char* pszName, DWORD dwDefault, DWORD dwMin, DWORD dwMax)
{
    const char* pszValue = GameConfig_GetValue(pszName);
    if (!pszValue)
        return dwDefault;
    long nValue = atol(pszValue);
    if (nValue < (long)dwMin)
        return dwMin;
    if ((DWORD)nValue > dwMax)
        return dwMax;
    return (DWORD)nValue;
}

BOOL CGameAI::CanAllocTactics(BOOL bOwned) const
{
    DWORD dwFree = m_TacticsPool.GetFreeCount();
    if (dwFree && (bOwned || dwFree > s_dwTacticsReserve))
        return TRUE;
    // One line a minute at most: a full pool refuses many spawns a second.
    static DWORD s_dwLastLog = 0;
    DWORD dwNow = GetTickCount();
    if (!s_dwLastLog || dwNow - s_dwLastLog > 60000)
    {
        s_dwLastLog = dwNow;
        LogPrintf(0x2000001,
                  "AI tactics pool is full: %u of %u free (reserve %u), %s refused. "
                  "Raise AITacticsCount or lower the nests.",
                  dwFree, m_TacticsPool.m_dwCount, s_dwTacticsReserve,
                  bOwned ? "a player's object" : "monster spawns");
    }
    return FALSE;
}

BOOL CGameAI::Initialize()
{
    g_dwAITick = GetTickCount();
    BuildTacticsGroups();
    if (!BuildWorldHives() || !m_AIMsgFactory.Initialize(10000))
        return FALSE;
    m_pSquadManager = new AI::CSquadManager;
    m_pSquadManager->InitPlaceDirections();
    DWORD dwTactics = GameAI_ReadCount("AITacticsCount",
                                       AI::CInstancePool<AI::CTactics>::INSTANCE_COUNT,
                                       AI::CInstancePool<AI::CTactics>::INSTANCE_COUNT, 500000);
    s_dwTacticsReserve = GameAI_ReadCount("AITacticsReserve", 1000, 0, dwTactics / 2);
    LogPrintf(0x2000001, "AI tactics pool: %u (reserve %u for the players' objects)", dwTactics,
              s_dwTacticsReserve);
    m_TacticsPool.Initialize(dwTactics);
    if (!g_pAINavDataManager)
        BSAssertFail();
    g_pAINavDataManager->LoadNavData();
    GetSingleton_CAIStateManager()->Initialize();
    m_Scheduler.Register(30.0f, this, &CGameAI::OnSchedule);
    m_dwLastUpdate = 0;
    AI_InitDirections();
    return StartHives() != 0;
}

int CGameAI::Release()
{
    for (WorldHiveMap::iterator it = m_mapWorldHive.begin(); it != m_mapWorldHive.end(); ++it)
    {
        HiveMap* pHives = it->second;
        for (HiveMap::iterator itHive = pHives->begin(); itHive != pHives->end(); ++itHive)
        {
            if (itHive->second)
                delete itHive->second;
        }
        delete pHives;
    }
    m_mapWorldHive.clear();
    m_AIMsgFactory.Clear();
    m_TacticsPool.Clear();
    if (m_pSquadManager)
    {
        delete m_pSquadManager;
        m_pSquadManager = NULL;
    }
    ReleaseTacticsGroups();
    return 1;
}

// ---------------------------------------------------------------------------------------------
// CGameAI: the pass

BOOL GameAI_Initialize()
{
    return g_pGameAI->Initialize();
}

DWORD CGameAI::Update()
{
    static BYTE s_bNullLogged = 0;                                  // 0xD6A970

    g_dwAITick = GetTickCount();
    float fElapsed = (float)((double)(g_dwAITick - m_dwLastUpdate) / 1000.0);
    if (fElapsed < 0.0f)
        fElapsed = 0.0f;
    else if (fElapsed >= 0.2f)
        fElapsed = (float)0.2;

    for (WorldHiveMap::iterator it = m_mapWorldHive.begin(); it != m_mapWorldHive.end(); ++it)
    {
        WORD wWorldID = it->first;
        HiveMap* pHives = it->second;
        CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld(wWorldID);
        if (!pWorld)
        {
            BSAssertFail();
            continue;
        }
        for (HiveMap::iterator itHive = pHives->begin(); itHive != pHives->end(); ++itHive)
        {
            AI::CAIHive* pHive = itHive->second;
            if (pHive->m_pRef->HatchObjType == 2)
                continue;
            DWORD dwIndex = pHive->m_dwIndex;
            std::vector<CGameWorldLayer*>* pInstances = pWorld->GetLayers();
            WORD wCount = (WORD)pInstances->size();
            for (WORD i = 1; i < wCount; ++i)
            {
                CGameWorldLayer* pInstance = pInstances->at(i);
                if (!pInstance)
                    continue;
                std::vector<AI::AI_HIVE_SLOT>* pSlots = pInstance->GetHiveSlots();
                if (dwIndex >= pSlots->size())
                    BSAssertFail();
                pHive->Update(&pSlots->at(dwIndex), wWorldID,
                              pInstance->GetLayerID());
            }
        }
    }

    for (std::vector<DWORD>::iterator it = m_vecDeleteTactics.begin();
         it != m_vecDeleteTactics.end(); ++it)
    {
        std::map<DWORD, AI::CTactics*>::iterator itTactics = m_mapTactics.find(*it);
        if (itTactics == m_mapTactics.end())
        {
            BSAssertFail();
            continue;
        }
        AI::CTactics* pTactics = itTactics->second;
        m_mapTactics.erase(itTactics);
        m_TacticsPool.Free(pTactics);
    }
    m_vecDeleteTactics.erase(m_vecDeleteTactics.begin(), m_vecDeleteTactics.end());

    std::map<DWORD, AI::CTactics*>::iterator it = m_mapTactics.begin();
    while (it != m_mapTactics.end())
    {
        AI::CTactics* pTactics = it->second;
        if (pTactics)
        {
            pTactics->Update();
            ++it;
            continue;
        }
        if (!s_bNullLogged)
        {
            LogPrintf(0x2000001, "update tactics::tactics is null!! active tactics count(%d)",
                      m_mapTactics.size());
            s_bNullLogged = 1;
        }
        m_mapTactics.erase(it++);
    }

    m_Scheduler.Tick(fElapsed);
    m_dwLastUpdate = g_dwAITick;
    return g_dwAITick;
}

// ---------------------------------------------------------------------------------------------
// CGameAI: the hives

int CGameAI::BuildWorldHives()
{
    HiveMap mapFirst;
    const GameWorldMap* pWorlds = &GetSingleton_CGameWorldMgr()->GetWorlds();
    WORD wCount = (WORD)pWorlds->size();
    GameWorldMap::const_iterator it = pWorlds->begin();
    if (wCount)
    {
        WORD i = 0;
        do
        {
            CGameWorld* pWorld = it->second;
            if (pWorld)
            {
                WORD wWorldID = pWorld->GetID();
                mapFirst.clear();
                HiveMap* pAll = new HiveMap;
                CreateHives(wWorldID, &mapFirst, pAll);
                CreateHiveSlots(wWorldID, &mapFirst, pAll);
                if (m_mapWorldHive.find(wWorldID) != m_mapWorldHive.end())
                    BSAssertFail();
                m_mapWorldHive.insert(WorldHiveMap::value_type(wWorldID, pAll));
            }
            ++i;
            ++it;
        }
        while (i < wCount);
    }
    return 1;
}

int CGameAI::CreateHives(WORD wWorldID, HiveMap* pFirstMap, HiveMap* pAllMap)
{
    CReferenceData::RefHiveMap& mapHive =
        GetSingleton_CGameReferenceData()->m_mapHive;
    CReferenceData::RefHiveMap::iterator itEnd =
        GetSingleton_CGameReferenceData()->m_mapHive.end();

    for (CReferenceData::RefHiveMap::iterator it = mapHive.begin(); it != itEnd; ++it)
    {
        RefHiveRow* pRef = it->second;
        if (pRef->GameWorldID != wWorldID || pRef->HatchObjType != 2)
            continue;
        AI::CAIHive* pHive = new AI::CAIHive;
        pHive->Init(pRef, wWorldID, (DWORD)pFirstMap->size());
        if (!pHive->m_mapNest.size())
        {
            delete pHive;
            continue;
        }
        pFirstMap->insert(HiveMap::value_type(pHive->m_pRef->HiveID, pHive));
        pAllMap->insert(HiveMap::value_type(pHive->m_pRef->HiveID, pHive));
    }

    for (CReferenceData::RefHiveMap::iterator it =
             GetSingleton_CGameReferenceData()
                 ->m_mapHive.begin();
         it != itEnd; ++it)
    {
        RefHiveRow* pRef = it->second;
        if (pRef->GameWorldID != wWorldID || pRef->HatchObjType != 1)
            continue;
        AI::CAIHive* pHive = new AI::CAIHive;
        pHive->Init(pRef, wWorldID, (DWORD)pAllMap->size());
        if (!pHive->m_mapNest.size())
        {
            delete pHive;
            continue;
        }
        pAllMap->insert(HiveMap::value_type(pHive->m_pRef->HiveID, pHive));
    }
    return 1;
}

int CGameAI::CreateHiveSlots(WORD wWorldID, HiveMap* pFirstMap, HiveMap* pAllMap)
{
    CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld(wWorldID);
    if (!pWorld)
        return 0;
    CGameWorldLayer* pFirst = pWorld->GetLayers()->at(0);
    if (!pFirst)
        return 0;
    GameWorldInstance_BuildHiveSlots(pFirst, pFirstMap);
    std::list<CGameWorldLayer*>* pList = pWorld->GetLayerList();
    for (std::list<CGameWorldLayer*>::iterator it = pList->begin(); it != pList->end(); ++it)
        GameWorldInstance_BuildHiveSlots(*it, pAllMap);
    return 1;
}

BYTE CGameAI::StartHives()
{
    for (WorldHiveMap::iterator it = m_mapWorldHive.begin(); it != m_mapWorldHive.end(); ++it)
    {
        HiveMap* pHives = it->second;
        for (HiveMap::iterator itHive = pHives->begin(); itHive != pHives->end(); ++itHive)
        {
            if (!itHive->second->Start(it->first))
                return 0;
        }
    }
    return 1;
}

AI::CNest* CGameAI::FindNest(WORD wWorldID, DWORD dwHiveID, DWORD dwNestID)
{
    WorldHiveMap::iterator it = m_mapWorldHive.find(wWorldID);
    if (it == m_mapWorldHive.end())
        return NULL;
    HiveMap* pHives = it->second;
    HiveMap::iterator itHive = pHives->find(dwHiveID);
    if (itHive == pHives->end())
        return NULL;
    return itHive->second->FindNest(dwNestID);
}

AI::CNest* CGameAI::FindNestInWorld(WORD wWorldID, DWORD dwNestID)
{
    WorldHiveMap::iterator it = m_mapWorldHive.find(wWorldID);
    if (it == m_mapWorldHive.end())
        return NULL;
    HiveMap* pHives = it->second;
    if (!pHives)
    {
        BSAssertFail();
        return NULL;
    }
    for (HiveMap::iterator itHive = pHives->begin(); itHive != pHives->end(); ++itHive)
    {
        AI::CAIHive* pHive = itHive->second;
        if (!pHive)
        {
            BSAssertFail();
            continue;
        }
        AI::CNest* pNest = pHive->FindNest(dwNestID);
        if (pNest)
            return pNest;
    }
    return NULL;
}

AI::CAIHive* CGameAI::FindHive(WORD wWorldID, DWORD dwHiveID)
{
    WorldHiveMap::iterator it = m_mapWorldHive.find(wWorldID);
    if (it == m_mapWorldHive.end())
        return NULL;
    HiveMap* pHives = it->second;
    HiveMap::iterator itHive = pHives->find(dwHiveID);
    if (itHive == pHives->end())
        return NULL;
    return itHive->second;
}

int CGameAI::CreateInstanceHiveSlots(CGameWorldLayer* pInstance, WORD wWorldID)
{
    WorldHiveMap::iterator it = m_mapWorldHive.find(wWorldID);
    if (it == m_mapWorldHive.end())
        return 0;
    int nResult = GameWorldInstance_BuildHiveSlots(pInstance, it->second);
    if (nResult != 1)
        return 0;
    return nResult;
}

void CGameAI::OnSchedule()
{
    // The world ID and the instance ID, passed to the hives by address.
    WORD awID[2];
    awID[0] = 1;
    awID[1] = 1;
    for (WorldHiveMap::iterator it = m_mapWorldHive.begin(); it != m_mapWorldHive.end(); ++it)
    {
        WORD wWorldID = it->first;
        HiveMap* pHives = it->second;
        awID[0] = wWorldID;
        CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld(wWorldID);
        if (!pWorld)
        {
            BSAssertFail();
            continue;
        }
        std::vector<CGameWorldLayer*>* pInstances = pWorld->GetLayers();
        WORD wCount = (WORD)pInstances->size();
        for (WORD i = 1; i < wCount; ++i)
        {
            CGameWorldLayer* pInstance = pInstances->at(i);
            if (!pInstance)
                continue;
            awID[1] = pInstance->GetLayerID();
            for (HiveMap::iterator itHive = pHives->begin(); itHive != pHives->end(); ++itHive)
            {
                AI::CAIHive* pHive = itHive->second;
                if (pHive->m_pRef->HatchObjType == 2)
                    continue;
                std::vector<AI::AI_HIVE_SLOT>* pSlots = pInstance->GetHiveSlots();
                pHive->OnSchedule(awID, &pSlots->at(pHive->m_dwIndex));
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------
// CGameAI: the tactics groups

BYTE CGameAI::BuildTacticsGroups()
{
    CReferenceData::RefTacticsMap& mapTactics =
        GetSingleton_CGameReferenceData()->m_mapTactics;
    CReferenceData::RefTacticsMap::iterator itEnd =
        GetSingleton_CGameReferenceData()->m_mapTactics.end();

    for (CReferenceData::RefTacticsMap::iterator it = mapTactics.begin(); it != itEnd; ++it)
    {
        RefTacticsRow* pRef = it->second;
        if (!pRef->dw04 && pRef->TacticsID != 3000)
            continue;
        AI_TACTICS_GROUP* pGroup;
        TacticsGroupMap::iterator itGroup = m_mapTacticsGroup.find(pRef->dw04);
        if (itGroup == m_mapTacticsGroup.end())
        {
            pGroup = new AI_TACTICS_GROUP;
            m_mapTacticsGroup.insert(TacticsGroupMap::value_type(pRef->dw04, pGroup));
        }
        else
        {
            pGroup = itGroup->second;
        }
        if (pRef->dw8C)
            pGroup->vecWithFlag.push_back(pRef);
        else
            pGroup->vecWithoutFlag.push_back(pRef);
    }
    return 1;
}

int CGameAI::ReleaseTacticsGroups()
{
    for (TacticsGroupMap::iterator it = m_mapTacticsGroup.begin();
         it != m_mapTacticsGroup.end(); ++it)
    {
        if (it->second)
            delete it->second;
    }
    m_mapTacticsGroup.clear();
    return 1;
}

AI_TACTICS_GROUP* CGameAI::FindTacticsGroup(DWORD dwKey)
{
    TacticsGroupMap::iterator it = m_mapTacticsGroup.find(dwKey);
    if (it == m_mapTacticsGroup.end())
        return NULL;
    return it->second;
}

RefTacticsRow* AI_TACTICS_GROUP::Pick(BYTE bWithoutFlag) const
{
    int nWithFlag = (int)vecWithFlag.size();
    int nWithoutFlag = (int)vecWithoutFlag.size();
    if (!bWithoutFlag)
    {
        if (!nWithFlag)
            return NULL;
        if (nWithFlag == 1)
            return vecWithFlag.at(0);
        return vecWithFlag.at((unsigned)(abs(rand()) % nWithFlag));
    }
    if (!nWithoutFlag)
        return NULL;
    if (nWithoutFlag != 1)
        return vecWithoutFlag.at((unsigned)(abs(rand()) % nWithoutFlag));
    return vecWithoutFlag.at(0);
}

// sub_54C0E0 (reference in eax, CGameAI in ecx, bWithoutFlag pushed): the tactics of the group
// of the reference's ID, else of its OrgObjID (from the other vector when the first is empty);
// without a reference the first row of the group 0 without the flag. NULL without one.
void* CGameAI::FindForRef(const RefObjCommon* pRef, int nZero)
{
    BYTE bWithoutFlag = (BYTE)nZero;
    if (!pRef)
    {
        AI_TACTICS_GROUP* pGroup = FindTacticsGroup(0);
        if (!pGroup)
            return NULL;
        return pGroup->vecWithoutFlag.at(0);
    }
    AI_TACTICS_GROUP* pGroup = FindTacticsGroup((DWORD)pRef->ID);
    if (!pGroup)
    {
        pGroup = FindTacticsGroup((DWORD)pRef->OrgObjID);
        if (!pGroup)
            return NULL;
    }
    RefTacticsRow* pTactics = pGroup->Pick(bWithoutFlag);
    if (!pTactics)
        return pGroup->Pick(bWithoutFlag == 0);
    return pTactics;
}

// ---------------------------------------------------------------------------------------------
// CGameAI: the message pools

CMsg* CGameAI::AllocCmdMsg()
{
    CMsg* pMsg = m_MsgPool.Alloc();
    pMsg->Reset(0);
    return pMsg;
}

LONG CGameAI::ReleaseCmdMsg(CMsg* pMsg)
{
    if (!pMsg)
    {
        BSAssertFail();
        return 0;
    }
    pMsg->Reset(0);
    m_MsgPool.Free(pMsg);
    return 0;
}

AI::CAIMsg* CGameAI::AllocAIMsg(WORD wType)
{
    AI::CAIMsg* pMsg = m_AIMsgFactory.Alloc();
    if (!pMsg)
    {
        BSAssertFail();
        return NULL;
    }
    pMsg->m_wType = wType;
    pMsg->Reset();
    return pMsg;
}
