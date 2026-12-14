#include "SR_GameServer/AsyncQuery_GDBSelector.h"

#include "ServerCommon/CgiCallForMuiltiFarmMgr.h"
#include "ServerCommon/BillingDatabase.h"
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GObjPC.h"                // CGObjPC::OnAsyncQueryResult
#include "ServerFramework/ServerDataExtern.h"

AQ_JOB_POOL(AQ_GDBSelector);

AQ_GDBSelector::AQ_GDBSelector()
{
    m_nType = AQ_TYPE_GDB_SELECTOR;
    m_dwJID = 0;
    m_nSilk = 0;
    m_nSilkGift = 0;
    m_nSilkPoint = 0;
}

void AQ_GDBSelector::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_dwJID = 0;
    m_nSilk = 0;
    m_nSilkGift = 0;
    m_nSilkPoint = 0;
}

BOOL AQ_GDBSelector::Init(DWORD dwJID)
{
    if (!dwJID)
    {
        BSAssertFail();
        return FALSE;
    }
    InitOwner();
    m_dwJID = dwJID;
    m_nSilk = 0;
    m_nSilkGift = 0;
    m_nSilkPoint = 0;
    return TRUE;
}

bool AQ_GDBSelector::Execute()
{
    if (!m_dwJID)
        return false;
    InterlockedIncrement(&g_lQueryCount);
    return BillingDatabase::Read(m_dwJID, &m_nSilk, &m_nSilkGift, &m_nSilkPoint);
}

bool AQ_GDBSelector::OnComplete()
{
    CGObjPC* pPC = CGame::FindPCByJID(m_dwJID);
    if (pPC)
        pPC->OnAsyncQueryResult(this, TRUE);
    return true;
}

bool AQ_GDBSelector::OnFail()
{
    LogPrintf(0x1000000, "Silk Data Loading Failed [JID: %d]", m_dwJID);
    CGObjPC* pPC = CGame::FindPCByJID(m_dwJID);
    if (pPC)
        pPC->OnAsyncQueryResult(this, FALSE);
    return true;
}
