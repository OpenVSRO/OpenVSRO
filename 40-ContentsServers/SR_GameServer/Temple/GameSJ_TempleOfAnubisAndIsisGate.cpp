#include "GameSJ_TempleOfSelkisAndNeithGate.h"

#include <string>

#include "BSNet/IBSNet.h"
#include "BSNet/Msg/Msg.h"
#include "ClientNet/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/Event/EventArg.h"            // CGameWorldMgr::FindByCodeName
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGameWorldMgr
#include "SR_GameServer/GameWorld/GameWorld.h"           // CGameWorld::SendToInstance
#include "SR_GameServer/GameWorld/GameWorldExtern.h"     // GetSingleton_CPublicInstanceWorldMgr
#include "SR_GameServer/Object/GObj.h"                // GameReferenceData_FindWorldRef
#include "SR_GameServer/GameWorld/PublicInstance.h"      // CPublicInstanceWorldMgr::UnbindWorldLayer
#include "SR_GameServer/SiegeFortress/SiegeFortressMgr.h"    // CSiegeFortressMgr::Broadcast

// GameSJ_TempleOfAnubisAndIsisGate.cpp: CGameSJ_TempleOfAnubisAndIsisGate (0x67B140 ..
// 0x67C1A0; the class is declared in GameSJ_TempleOfSelkisAndNeithGate.h, its slot 2 lives in
// GameSJ_TempleOfSelkisAndNeithGate.cpp by the address). Chunk 87; slots 7 / 9 come with chunk 95.

namespace
{

const WORD MSG_TEMPLE_WORLD_NOTIFY  = 0x300C;

const WORD TEMPLE_WORLD_NOTIFY_KIND = 0x0C17;

}  // namespace

// CGameSJ_TempleOfAnubisAndIsisGate::vf05
BOOL CGameSJ_TempleOfAnubisAndIsisGate::OnBegin()
{
    LogPrintf(GameSJ_ScheduleLogLevel(),
              "Scheduleing : CGameSJ_TempleOfAnubisAndIsisGate is Start !");
    GameSJ_LogSchedule(this);
    return TRUE;
}

// 0x67B5B0 (the body of CGameSJ_TempleOfSelkisAndNeithGate::OnEndMsg). CMsg::Read returns the
// message in the rewrite; the binary returns the last read's al (1 here).
BOOL CGameSJ_TempleOfAnubisAndIsisGate::OnEndMsg(CMsg* pMsg, DWORD /*dwArg2*/)
{
    if (!pMsg)
    {
        return LogPrintf(0x2000001, "ScheduleJob : Msg is NULL - End(State) %s(Define)",
                         m_Info.strDefine.c_str());
    }
    BYTE byUnused;
    pMsg->Read(byUnused);
    pMsg->Read(m_awWorld[0]);
    pMsg->Read(m_awLayer[0]);
    pMsg->Read(m_awWorld[1]);
    pMsg->Read(m_awLayer[1]);
    pMsg->Read(m_by71);
    pMsg->Read(m_by73);
    return TRUE;
}

// sub_67B6C0. The message from the pool (slot 18) is not checked for NULL.
void CGameSJ_TempleOfAnubisAndIsisGate::NotifyTempleWorld()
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

// CGameSJ_TempleOfAnubisAndIsisGate::vf09 (chunk 96). The binary keeps no result.
void CGameSJ_TempleOfAnubisAndIsisGate::OnUpdateMsg(CMsg* pMsg, DWORD /*dwArg2*/)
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
        pMsg->Read(m_Gate.dwWorldA);
        pMsg->Read(m_Gate.wLayerA);
        pMsg->Read(m_Gate.dwWorldB);
        pMsg->Read(m_Gate.wLayerB);
        pMsg->Read(m_by73);
        for (int nRow = 0; nRow < 2; ++nRow)
        {
            for (int i = 0; i < 4; ++i)
                pMsg->Read(m_abGate[nRow][i]);
        }
        OpenGates();
    }
}

// sub_67B7E0 (chunk 96)
void CGameSJ_TempleOfAnubisAndIsisGate::OpenGates()
{
    GameSJ_OpenTempleGates(&m_Gate, m_by73, 0, this, GameSJ_ScheduleLogLevel());
}

// ---------------------------------------------------------------------------------------------
// Chunk 95: the end of the job

// CGameSJ_TempleOfAnubisAndIsisGate::vf07. The binary returns 1.
void CGameSJ_TempleOfAnubisAndIsisGate::OnEnd(CDateTime& /*now*/)
{
    CloseGates();
    LogPrintf(GameSJ_ScheduleLogLevel(),
              "Scheduleing : CGameSJ_TempleOfAnubisAndIsisGate is End !");
    GameSJ_LogSchedule(this);
}

// sub_67BF90. The notice is allocated first.
int CGameSJ_TempleOfAnubisAndIsisGate::CloseGates()
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(MSG_TEMPLE_WORLD_NOTIFY);
    for (int i = 0; i < 2; ++i)
    {
        WORD wWorld = m_awWorld[i];
        WORD wLayer = m_awLayer[i];
        GameReferenceData_FindWorldRef(GetSingleton_CGameReferenceData(), wWorld);
        GetSingleton_CPublicInstanceWorldMgr()->UnbindWorldLayer(wWorld, wLayer);
    }
    std::string strName("Anubis And Isis", 0x0F);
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

// 0x67C1A0
void CGameSJ_TempleOfAnubisAndIsisGate::WriteGateStates(CMsg* pMsg)
{
    WriteTempleGateRows(m_abGate, pMsg);
}
