#include "TJ_PenaltyKeeper.h"

#include <string.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefData/InstanceRecords.h"       // ITimedJobCommonData
#include "SR_GameServer/Object/GObj.h"
#include "TJ_CompositeItemKeeperForPet.h"   // CTJ_SkillKeeperForPet

// TJ_SkillKeeperForPet.cpp (0x65F300 .. 0x65FF70): the pet's timed skill job (the class is
// declared in TJ_CompositeItemKeeperForPet.h, its pool defined in TJ_CompositeItemKeeperForPet.cpp).

// sub_65FC60: the getters run from Serial64 back to CharID (the push order of the format).
// DB_Delete_TIMEDJOBFORPET (chunk 95). The record test is the owner's slot 14 (IsPet).
BOOL CTimedJob::BuildPetDeleteQuery(CTimedJob* pJob, std::string* pstrQuery)
{
    if (!pJob || !((CGObj*)pJob->m_pOwner)->IsPet())
    {
        BSAssertFail();
        return FALSE;
    }
    if (!pJob->GetRecordID())
        return FALSE;
    char szQuery[0xC00];
    if (StringCchPrintfA(szQuery, 0xC00, "DELETE _TIMEDJOBFORPET WHERE ID = %d",
                         pJob->GetRecordID()))
    {
        BSAssertFail();
        return FALSE;
    }
    pstrQuery->assign(szQuery);
    return TRUE;
}

// sub_65FC60: the getters run from Serial64 back to CharID (the push order of the format).
BOOL CTimedJob::BuildPetInsertQuery(CTimedJob* pJob, std::string* pstrQuery)
{
    if (!pJob || !((CGObj*)pJob->m_pOwner)->IsPet())
    {
        BSAssertFail();
        return FALSE;
    }
    ITimedJobCommonData* pRecord = pJob->GetRecord();
    char szQuery[0xC00];
    memset(szQuery, 0, sizeof(szQuery));
    __int64 nSerial64 = pRecord->GetSerial64();
    int nData8 = pRecord->GetData8();
    int nData7 = pRecord->GetData7();
    int nData6 = pRecord->GetData6();
    int nData5 = pRecord->GetData5();
    int nData4 = pRecord->GetData4();
    int nData3 = pRecord->GetData3();
    int nData2 = pRecord->GetData2();
    int nData1 = pRecord->GetData1();
    int nTimeToKeep = pRecord->GetTimeToKeep();
    int nJobID = pRecord->GetJobID();
    BYTE byCategory = pRecord->GetCategory();
    int nCharID = pRecord->GetCharID();
    if (StringCchPrintfA(szQuery, 0xC00,
                         "{?=CALL _ADDTIMEDJOBFORPET (%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%I64d)}",
                         nCharID, byCategory, nJobID, nTimeToKeep, nData1, nData2, nData3,
                         nData4, nData5, nData6, nData7, nData8, nSerial64))
    {
        BSAssertFail();
        return FALSE;
    }
    pstrQuery->assign(szQuery, strlen(szQuery));
    return TRUE;
}

// CTJ_SkillKeeperForPet::vf10
void CTJ_SkillKeeperForPet::ReturnToPool()
{
    Slot09();
    g_TJSkillKeeperForPetPool.Free(this);
}
