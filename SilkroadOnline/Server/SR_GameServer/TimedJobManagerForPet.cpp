#include "SR_GameServer/TimedJobManagerForPet.h"

#include "ServerCommon/ShardDB.h"               // g_pShardDB
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/AsyncQuery.h"             // AQ_BrutalQuery
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GObjPC.h"

#include "SR_GameServer/TJ_SkillKeeperForPet.h"
#include "SR_GameServer/TJ_CompositeItemKeeperForPet.h"

// CTimedJobManagerForPet (0x6603A0 .. 0x660740, TJ_CompositeItemKeeperForPet.cpp of the binary).

namespace
{

// The instance table of the pet timed jobs (_TimedJobForPet).
const unsigned int TABLE_TIMEDJOB_FOR_PET = 0x12;

// 0xB04DAC (CP949: "Oops, there is an unknown TimedJob!!! [Job Category: %d]").
const char s_szUnknownTimedJob[] =
    "\xBF\xC0\xC0\xD7 \xBE\xCB \xBC\xF6 \xBE\xF8\xB4\xC2 TimedJob \xC0\xCC \xC0\xD6\xB4\xD9"
    "!!! [Job Category: %d]";

// The owner of the pet (CGObjCOS +0x1CD8), NULL without one.
inline CGObjChar* PetOwner(CGObjChar* pPet)
{
    return ((CGObjCOS*)pPet)->m_pOwner;
}

}  // namespace

// 0x6603A0
CTimedJobManagerForPet::CTimedJobManagerForPet()
{
}

// sub_660420 (chunk 95): the vftable, then the base destructor (sub_655A50).
CTimedJobManagerForPet::~CTimedJobManagerForPet()
{
}

// CTimedJobManagerForPet::vf04 (0x660530, chunk 95): for a job with a record ID its delete
// statement (slot 7) is posted.
void CTimedJobManagerForPet::DeleteJobRecord(CTimedJob* pJob)
{
    if (!pJob->GetRecordID())
        return;
    std::string strQuery;
    if (!pJob->BuildDeleteQuery(&strQuery))
        return;
    AQ_BrutalQuery::Post(strQuery.c_str());
}

// CTimedJobManagerForPet::vf01 (0x660470)
CTimedJob* CTimedJobManagerForPet::CreateJob(BYTE byCategory, int nJobID)
{
    if (byCategory == 0)
    {
        if (!CTJ_SkillKeeper::CanEngage((DWORD)nJobID, m_pOwner))
            return NULL;
        return g_TJSkillKeeperForPetPool.Alloc();                       // 0x65FE60
    }
    if (byCategory != 5)
    {
        BSAssertFail();
        LogPrintf(0x2000001, s_szUnknownTimedJob, byCategory);
        return NULL;
    }
    return g_TJCompositeItemKeeperForPetPool.Alloc();                   // 0x65FF60
}

// CTimedJobManagerForPet::vf02 (0x6604D0)
void* CTimedJobManagerForPet::CreateRecord()
{
    if (!g_pShardDB)
        BSAssertFail();
    return g_pShardDB->GetTable(TABLE_TIMEDJOB_FOR_PET)->CreateRecord();
}

// CTimedJobManagerForPet::vf03 (0x660700 -> 0x463330)
AQ_TimedJob* CTimedJobManagerForPet::CreateInsertJob()
{
    return AQ_TimedJobForPet::Alloc();
}

// CTimedJobManagerForPet::vf05 (0x660660): the arguments are passed on in the binary's order
// (the other character goes in edx, the int as a sign-extended 64-bit value).
void CTimedJobManagerForPet::LogItem(BYTE byOperation, BYTE byFrom, BYTE byTo, DWORD dw64,
                                     int n68, CGObjChar* pOther, CGItem* pItem,
                                     const void* pParam)
{
    CGObjChar* pOwner = PetOwner(m_pOwner);
    if (!pOwner)
        return;
    GetSingleton_CLogBuilder()->LogItem(pOwner, pOther, byOperation, byFrom, byTo, dw64,
                                        (__int64)n68, pItem, pParam, 0);
}

// CTimedJobManagerForPet::vf06 (0x6606C0)
void CTimedJobManagerForPet::LogChar(BYTE byOperation, DWORD dw10, DWORD dw14,
                                     const char* pszDesc)
{
    CGObjChar* pOwner = PetOwner(m_pOwner);
    if (!pOwner)
        return;
    GetSingleton_CLogBuilder()->LogChar(pszDesc, (CGObjPC*)pOwner, byOperation, dw10, dw14);
}

// CTimedJobManagerForPet::vf07 (0x660620)
CMsg* CTimedJobManagerForPet::AllocMsg(WORD wOpcode)
{
    CGObjChar* pOwner = PetOwner(m_pOwner);
    if (!pOwner)
        return NULL;
    return pOwner->AllocMsgForPeer(wOpcode);
}

// CTimedJobManagerForPet::vf08 (0x660640)
void CTimedJobManagerForPet::SendMsg(CMsg* pMsg)
{
    CGObjChar* pOwner = PetOwner(m_pOwner);
    if (pOwner)
        pOwner->SendMsgToPeer(pMsg);
}

// CTimedJobManagerForPet::vf09 (0x660710). Like GameDBJob_Post, a FALSE result leaves no job
// to the caller: without the pet's owner the job goes back to its pool here (the original
// leaves it to the caller, which also returns a job GameDBJob_Post has given back already).
BOOL CTimedJobManagerForPet::PostInsertJob(AQ_TimedJob* pJob, int nArg2)
{
    if (!PetOwner(m_pOwner))
    {
        pJob->ReturnToPool();
        return FALSE;
    }
    return GameDBJob_Post(pJob, nArg2);
}
