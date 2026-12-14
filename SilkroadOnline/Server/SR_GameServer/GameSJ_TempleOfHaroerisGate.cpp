#include "SR_GameServer/GameSJ_TempleOfSelkisAndNeithGate.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/RefRecords.h"               // RefGameWorld

#include <string>

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/EventArg.h"            // CGameWorldMgr::FindByCodeName
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGameWorldMgr
#include "SR_GameServer/GameWorld.h"           // CGameWorld::SendToInstance
#include "SR_GameServer/GameWorldExtern.h"     // GetSingleton_CPublicInstanceWorldMgr
#include "SR_GameServer/GObj.h"                // CReferenceData::FindWorldRef
#include "SR_GameServer/PublicInstance.h"      // CPublicInstanceWorldMgr::UnbindWorldLayer
#include "BSLib/BSDebug.h"
#include "NavMesh_new/RegionManagerBody.h"     // IRegionManager::ResolveCell
#include "SR_GameServer/DataDrivenGameWorld.h" // CDataDrivenGameWorld::AddLayerObject
#include "SR_GameServer/Game.h"                // GAME_GATE
#include "SR_GameServer/GObjChar.h"            // CGObjChar (AddLayerObject takes a CGObj)
#include "SR_GameServer/MainProcess.h"         // GetSingleton_CMainProcess (m_ShardInfo)
#include "SR_GameServer/TriggeredActor.h"      // CTriggeredActorMgr


// GameSJ_TempleOfHaroerisGate.cpp: CGameSJ_TempleOfHaroerisGate (0x67C1E0 .. 0x67D0C0; the
// class is declared in GameSJ_TempleOfSelkisAndNeithGate.h, its slot 2 and the gate bytes live
// in GameSJ_TempleOfSelkisAndNeithGate.cpp by their addresses). Chunk 81; slot 7: chunk 95;
// slot 9 and sub_67C800 (OpenGates): chunk 111.

namespace
{

const WORD MSG_TEMPLE_WORLD_NOTIFY  = 0x300C;

const WORD TEMPLE_WORLD_NOTIFY_KIND = 0x0C17;

}  // namespace

// CGameSJ_TempleOfHaroerisGate::vf05
BOOL CGameSJ_TempleOfHaroerisGate::OnBegin()
{
    LogPrintf(GameSJ_ScheduleLogLevel(), "Scheduleing : CGameSJ_TempleOfHaroerisGate is Start !");
    GameSJ_LogSchedule(this);
    return TRUE;
}

// CGameSJ_TempleOfHaroerisGate::vf10. CMsg::Read returns the message in the rewrite; the binary
// returns the last read's al (1 here).
BOOL CGameSJ_TempleOfHaroerisGate::OnEndMsg(CMsg* pMsg, DWORD /*dwArg2*/)
{
    if (!pMsg)
    {
        return LogPrintf(0x2000001, "ScheduleJob : Msg is NULL - End(State) %s(Define)",
                         m_Info.strDefine.c_str());
    }
    BYTE byUnused;
    pMsg->Read(byUnused);
    pMsg->Read(m_wWorld);
    pMsg->Read(m_wLayer);
    pMsg->Read(m_by71);
    pMsg->Read(m_by73);
    return TRUE;
}

// sub_67C6E0 (the twin of CGameSJ_TempleOfSelkisAndNeithGate::NotifyTempleWorld). The message
// from the pool (slot 18) is not checked for NULL.
void CGameSJ_TempleOfHaroerisGate::NotifyTempleWorld()
{
    CGameWorld* pWorld =
        GetSingleton_CGameWorldMgr()->FindByCodeName(std::string("INS_TEMPLE_DEFAULT", 18));
    if (!pWorld || !pWorld->GetRefRow())
        return;
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(MSG_TEMPLE_WORLD_NOTIFY);
    WORD wKind = TEMPLE_WORLD_NOTIFY_KIND;
    pMsg->WriteBytes(&wKind, 2);
    pMsg->WriteBytes(&m_by71, 1);
    pMsg->WriteBytes(&m_by72, 1);
    pWorld->SendToInstance(1, pMsg);
}

// ---------------------------------------------------------------------------------------------
// Chunk 95: the end of the job

// CGameSJ_TempleOfHaroerisGate::vf07. The binary returns 1.
void CGameSJ_TempleOfHaroerisGate::OnEnd(CDateTime& /*now*/)
{
    CloseGates();
    LogPrintf(GameSJ_ScheduleLogLevel(), "Scheduleing : CGameSJ_TempleOfHaroerisGate is End !");
    GameSJ_LogSchedule(this);
}

// sub_67CF10. The notice is allocated first.
int CGameSJ_TempleOfHaroerisGate::CloseGates()
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(MSG_TEMPLE_WORLD_NOTIFY);
    WORD wWorld = m_wWorld;
    WORD wLayer = m_wLayer;
    GetSingleton_CGameReferenceData()->FindWorldRef(wWorld);
    GetSingleton_CPublicInstanceWorldMgr()->UnbindWorldLayer(wWorld, wLayer);
    std::string strName("Haroeris", 8);
    BYTE by71 = m_by71;
    BYTE by73 = m_by73;
    LogPrintf(GameSJ_ScheduleLogLevel(), "[%s] Temple gate is now closed!!", strName.c_str());
    WORD wKind = 0x0C19;
    pMsg->WriteBytes(&wKind, 2);
    pMsg->WriteBytes(&by71, 1);
    pMsg->WriteBytes(&by73, 1);
    GetSingleton_CGameWorldMgr()->Broadcast(pMsg);
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Chunk 111: the update message and the opening of the gates

// CGameSJ_TempleOfHaroerisGate::vf09. The binary keeps no result.
void CGameSJ_TempleOfHaroerisGate::OnUpdateMsg(CMsg* pMsg, DWORD /*dwArg2*/)
{
    if (!pMsg)
    {
        LogPrintf(0x2000001, "ScheduleJob : Msg is NULL - Update(State) %s(Define)",
                  m_Info.strDefine.c_str());
        return;
    }
    pMsg->Read(m_by70);
    if (m_by70 == 1)
    {
        pMsg->Read(m_by71);
        pMsg->Read(m_by72);
        NotifyTempleWorld();
    }
    else if (m_by70 == 2)
    {
        pMsg->Read(m_dwGateWorld);
        pMsg->Read(m_wGateLayer);
        pMsg->Read(m_by73);
        for (int nRow = 0; nRow < 2; ++nRow)
        {
            for (int i = 0; i < 4; ++i)
                pMsg->Read(m_abGate[nRow][i]);
        }
        OpenGates();
    }
}

// sub_67C800. The gate arrays are four entries long on the stack (only two are used).
void CGameSJ_TempleOfHaroerisGate::OpenGates()
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(MSG_TEMPLE_WORLD_NOTIFY);
    WORD wKind = 0x0C18;
    pMsg->WriteBytes(&wKind, 2);
    // Every early return below releases the notice (the binary leaks it).
    CGameWorld* pTemplate =
        GetSingleton_CGameWorldMgr()->FindByCodeName(std::string("INS_TEMPLE_DEFAULT", 18));
    if (!pTemplate || !pTemplate->GetRefRow())
    {
        g_pBSNet->ReleaseMsg(pMsg);
        return;
    }
    WORD wTemplateWorld = pTemplate->GetID();
    GAME_GATE aGate[4];
    GAME_POINT aTarget[4];
    for (int i = 0; i < 4; ++i)
        aTarget[i].InitTarget();
    DWORD dwWorld = m_dwGateWorld;
    WORD wLayer = m_wGateLayer;
    const BYTE* pRef = GetSingleton_CGameReferenceData()->FindWorldRef(dwWorld);
    BYTE byGateKind = m_by73;
    int nKind = -1;
    switch (byGateKind)
    {
    case 1:
        nKind = GOBJ_SPAWN_TRADER_THIEF;
        break;
    case 2:
        nKind = GOBJ_SPAWN_HUNTER;
        break;
    case 3:
        if (GetSingleton_CMainProcess()->m_ShardInfo.bTeenage != 1)
        {
            BSAssertFail();
            g_pBSNet->ReleaseMsg(pMsg);
            return;
        }
        nKind = GOBJ_SPAWN_NOT_IN_SET;
        break;
    }
    if (nKind != -1)
    {
        aGate[0].info.x.nKind = nKind;
        aGate[1].info.x.nKind = nKind;
    }
    if (byGateKind)
    {
        GetSingleton_CGame();
        if (!aGate[0].point.ReadEnterGate(&aTarget[0], pRef))
        {
            BSAssertFail();
            g_pBSNet->ReleaseMsg(pMsg);
            return;
        }
        aGate[0].point.dw00 = GameWorld_MakeKey(wTemplateWorld, 1);
        aTarget[0].dw00 = 2;
        aTarget[0].dw08 = GameWorld_MakeKey((WORD)dwWorld, wLayer);
        aGate[0].info.vecPoint.push_back(aTarget[0]);
        GetSingleton_CGame();
        if (!aGate[1].point.ReadLeaveGate(&aTarget[1], pRef))
        {
            BSAssertFail();
            g_pBSNet->ReleaseMsg(pMsg);
            return;
        }
        aGate[1].point.dw00 = GameWorld_MakeKey((WORD)dwWorld, wLayer);
        aTarget[1].dw00 = 2;
        aTarget[1].dw08 = GameWorld_MakeKey(wTemplateWorld, 1);
        aGate[1].info.vecPoint.push_back(aTarget[1]);
    }
    BYTE byNotifyKind = 1;
    pMsg->WriteBytes(&byNotifyKind, 1);
    pMsg->WriteBytes(&byGateKind, 1);
    WriteGateStates(pMsg);
    DWORD dwKey = GameWorld_MakeKey((WORD)dwWorld, wLayer);
    CPublicInstance* pInstance = GetSingleton_CPublicInstanceWorldMgr()->Find(&dwKey);
    if (!pInstance)
    {
        BSAssertFail();
        g_pBSNet->ReleaseMsg(pMsg);
        return;
    }
    if (pInstance != GetSingleton_CPublicInstanceWorldMgr()->BindWorldLayer(LOWORD(dwKey),
                                                                              HIWORD(dwKey)))
        BSAssertFail();
    CDataDrivenGameWorld* pWorld = static_cast<CDataDrivenGameWorld*>(pInstance->m_pWorld);
    if (pWorld)
    {
        if (byGateKind)
        {
            for (int i = 0; i < 2; ++i)
            {
                // The place of a gate point starts at its +4.
                if (!g_pRegionManager->ResolveCell((NavPlace*)&aGate[i].point.dw04, NULL))
                    continue;
                CGObjChar* pTeleport = GetSingleton_CGameWorldMgr()->CreateTeleport(
                    "INS_TEMPLE_TELEPORT", &aGate[i]);
                if (GameWorld_MakeKey(wTemplateWorld, 1) == aGate[i].point.dw00)
                    pWorld->AddLayerObject(HIWORD(dwKey), pTeleport);
            }
        }
        if (pWorld->IsOnThisServer() == 1)
            pWorld->CheckWorldLayer((const WORD*)&dwKey);
    }
    // Without a world object there is no layer (the binary does not check it again and crashes in
    // GetLayer).
    CGameWorldLayer* pLayer = pWorld ? pWorld->GetLayer(wLayer) : NULL;
    if (pLayer)
    {
        CTriggeredActorMgr* pMgr = &pLayer->m_ActorMgr;
        CTriggeredActor* pSpawner = pMgr->CreateActor(dwKey, "WaveSpawner", "Temple_Of_Haroeris");
        if (!pSpawner)
        {
            BSAssertFail();
            g_pBSNet->ReleaseMsg(pMsg);
            return;
        }
        TriggeredActorStep* pStep = pSpawner->AddStep();
        pStep->SetParam("MobShower", "Type");
        pStep->SetParam("MOB_SD_HAROERIS", "CodeName");
        pStep->SetParam("1", "Count");
        pStep->SetParam("-32754", "Pos_RegionID");
        pStep->SetParam("9919.0", "Pos_X");
        pStep->SetParam("100.0", "Pos_Y");
        pStep->SetParam("24.0", "Pos_Z");
        pStep->SetParam("Temple_Of_Seth_Create_Msg", "Trigger");
        CTriggeredActor* pSender =
            pMgr->CreateActor(dwKey, "MsgSender", "Temple_Of_Seth_Create_Msg");
        if (!pSender)
        {
            BSAssertFail();
            g_pBSNet->ReleaseMsg(pMsg);
            return;
        }
        CMsg* pCreateMsg = g_pBSNet->AllocMsg(FALSE);
        pCreateMsg->SetOpcode(0x7CE6);
        BYTE byOne = 1;
        pCreateMsg->WriteBytes(&byOne, 1);
        DWORD dwWorldID = (WORD)dwWorld;
        pCreateMsg->WriteBytes(&dwWorldID, 2);
        pCreateMsg->WriteBytes(&wLayer, 2);
        // The 8 bytes of the value: the message pointer, then the 0.0f left in the next slot.
        __int64 nMsgPtr = (__int64)(DWORD_PTR)pCreateMsg;
        TriggeredActorStep* pSendStep = pSender->AddStep();
        pSendStep->SetParam("SendMsg", "Type");
        pSendStep->SetParam("ShardManager", "Target");
        pSendStep->SetMsgPtr(&nMsgPtr);
        pMgr->PushCommand(new TriggeredActorCommand("Initialize", "Temple_Of_Haroeris"));
    }
    LogPrintf(GameSJ_ScheduleLogLevel(), "[%s]  Temple gate is now Opened!!",
              reinterpret_cast<const RefGameWorld*>(pRef)->WorldCodeName128.c_str());
    GetSingleton_CGameWorldMgr()->Broadcast(pMsg);
}

namespace
{

void WriteTempleGateRows(const BYTE (*pabGate)[4], CMsg* pMsg)
{
    if (!pMsg)
        return;
    for (int nRow = 0; nRow < 2; ++nRow)
    {
        for (int i = 0; i < 4; ++i)
            pMsg->WriteBytes(&pabGate[nRow][i], 1);
    }
}

}  // namespace

// 0x67D0C0
void CGameSJ_TempleOfHaroerisGate::WriteGateStates(CMsg* pMsg)
{
    WriteTempleGateRows(m_abGate, pMsg);
}
