#include "AsyncQuery_QuestDataManager.h"

#include "BSLib/DB/Database.h"
#include "ServerCommon/ShardDB.h"
#include "AsyncQuery_CharDataLoader.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/Object/GObjChar.h"

#include <strsafe.h>
#include "SR_GameServer/Object/GObjPC.h"                // CGObjPC::OnAsyncQueryResult
#include "ServerFramework/ServerDataExtern.h"

AQ_JOB_POOL(AQ_QuestDataManager);

void AQ_QuestDataManager::Init(BYTE byOp, DWORD dwOwnerID, DWORD dwCharID, DWORD dwQuestID)
{
    InitOwner();
    m_dwOwnerID = dwOwnerID;
    m_dwCharID = dwCharID;
    m_dwQuestID = dwQuestID;
    m_byOp = byOp;
    if (byOp > QUEST_MANAGE_OP_2)
    {
        BSAssertFail();
        return;
    }
    // BUG(GS-230): the first argument of _quest_manage is always 0, not the operation.
    if (StringCchPrintfA(m_szQuery, sizeof(m_szQuery), "exec _quest_manage %d,%d,%d", 0,
                         m_dwCharID, m_dwQuestID) != S_OK)
        BSAssertFail();
}

bool AQ_QuestDataManager::Execute()
{
    InterlockedIncrement(&g_lQueryCount);
    if (!g_pShardDB)
        BSAssertFail();
    int nResult = CDatabase::ExecDirectWithReturnValue(g_pShardDB->GetSession(), 0, m_szQuery,
                                                       1, NULL);
    if ((nResult & ~1) == 0)
        return true;
    LogPrintf(0x2000000, "DB Query Error(%d): %s", nResult, m_szQuery);
    return false;
}

bool AQ_QuestDataManager::OnComplete()
{
    CGObjChar* pChar = CGame::FindObjectByID(m_dwOwnerID);
    if (pChar && GObj_Cast(pChar)->IsPC())
        ((CGObjPC*)pChar)->OnAsyncQueryResult((DWORD)this, TRUE);
    return true;
}

bool AQ_QuestDataManager::OnFail()
{
    CGObjChar* pChar = CGame::FindObjectByID(m_dwOwnerID);
    if (pChar && GObj_Cast(pChar)->IsPC())
        ((CGObjPC*)pChar)->OnAsyncQueryResult((DWORD)this, FALSE);
    return true;
}
