#include "AsyncQuery_TimedJob.h"

#include "BSLib/DB/Database.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/RefData/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "AsyncQuery_CharDataLoader.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorld/GameWorldExtern.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/TimedJob/TJ_PenaltyKeeper.h"
#include "SR_GameServer/Object/GObjPC.h"

// ---------------------------------------------------------------------------------------------
// AQ_TimedJobForPet

AQ_TimedJobForPet::AQ_TimedJobForPet()
{
    m_dwCOSID = 0;
}

void AQ_TimedJobForPet::ReleaseId()
{
    AQ_TimedJob::ReleaseId();
    m_dwCOSID = 0;
    m_by64 = 0;
}

BOOL AQ_TimedJobForPet::Init(CGObj* pObj, CTimedJob* pTimedJob)
{
    if (!GObj_Cast(pObj)->IsPet())
    {
        BSAssertFail();
        return FALSE;
    }
    // m_dwReleaseIfNoPC is left as it is: only AQ_TimedJob's answer reads it.
    if (((CGObjPC*)pObj)->GetCharID64() && pTimedJob && pTimedJob->GetRecord() &&
        !pTimedJob->GetRecordID())
    {
        m_dwCOSID = GObjCOS_GetRecord(pObj)->ID;
        InitOwner();
        if (pTimedJob->BuildInsertQuery(&m_strQuery) && m_strQuery.size())
        {
            m_dwJID = GObj_Cast((CGObjPC*)pObj)->GetJID();
            m_pTimedJob = pTimedJob;
            return TRUE;
        }
    }
    BSAssertFail();
    return FALSE;
}

bool AQ_TimedJobForPet::Answer(BOOL bSucceeded)
{
    CGObjPC* pPC = CGame::FindPCByJID(m_dwJID);
    if (pPC)
    {
        CGObjPC* pCOS = ((CGObjPC*)pPC->vf375(m_dwCOSID));
        if (!pCOS)
            return false;
        pCOS->OnAsyncQueryResult((DWORD)this, bSucceeded);
    }
    return true;
}

bool AQ_TimedJobForPet::OnComplete()
{
    return Answer(TRUE);
}

bool AQ_TimedJobForPet::OnFail()
{
    return Answer(FALSE);
}
