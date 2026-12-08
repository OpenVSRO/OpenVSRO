#include "TJ_CompositeItemKeeperForPet.h"

#include "BSLib/BSDebug.h"
#include "BSLib/DB/Database.h"
#include "ServerCommon/ShardDB.h"               // g_pShardDB
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include <string>
#include "SR_GameServer/AsyncQuery/AsyncQuery.h"             // AQ_BrutalQuery
#include "SR_GameServer/AsyncQuery/AsyncQuery_TimedJob.h"  // AQ_TimedJobForPet
#include "SR_GameServer/GameExtern.h"           // DBTable_CreateBoundHelper
#include "SR_GameServer/Object/GObjCOS.h"
#include "SR_GameServer/Object/GObjPC.h"
#include "SR_GameServer/Item/InstanceItem.h"         // GameDBJob_Post
#include "TJ_CharParamKeeper.h"
#include "SR_GameServer/Transaction.h"          // CLogBuilder
#include "SR_GameServer/Storage/GStorage.h"             // CGStorage::SetSize / WriteRangeToPCData
#include "SR_GameServer/Char/PCClientConfig.h"       // g_PCDataStream
#include "ServerCommon/RefData/InstanceRecords.h"        // ITimedJobCommonData
#include "BSNet/Msg/Msg.h"
#include <new>

// TJ_CompositeItemKeeperForPet.cpp (0x65FF70 .. 0x661D40): the timed job manager of a pet and
// the pet's composite item keeper (chunk 87; the skill keeper's slot 10 is in
// TJ_SkillKeeperForPet.cpp).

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

// ---------------------------------------------------------------------------------------------
// The pools and CTJ_CompositeItemKeeperForPet

// sub_660740 / sub_660980
CChunkAllocatorST<CTJ_SkillKeeperForPet> g_TJSkillKeeperForPetPool(NULL, 0, 500,
                                                                  "CTJ_SkillKeeperForPet");
CChunkAllocatorST<CTJ_CompositeItemKeeperForPet> g_TJCompositeItemKeeperForPetPool(
    NULL, 0, 500, "CTJ_CompositeItemKeeperForPet");

// CTJ_CompositeItemKeeperForPet::vf10
void CTJ_CompositeItemKeeperForPet::ReturnToPool()
{
    Slot09();
    g_TJCompositeItemKeeperForPetPool.Free(this);
}

// CTJ_CompositeItemKeeperForPet::vf15
CCompositeItemWork* CTJ_CompositeItemKeeperForPet::CreateWork(DWORD dwKind)
{
    if (dwKind != COMPOSITE_WORK_BUFF_CHAR_STATUS)
    {
        BSAssertFail();
        return NULL;
    }
    return new CBuffCharacterStatusForPet;          // 0x14
}

// sub_6600F0 (slot 6 of both pet keepers)
BOOL CTJ_SkillKeeperForPet::BuildInsertQuery(std::string* pstrQuery)
{
    return BuildPetInsertQuery(this, pstrQuery);
}

// sub_6600F0
BOOL CTJ_CompositeItemKeeperForPet::BuildInsertQuery(std::string* pstrQuery)
{
    return BuildPetInsertQuery(this, pstrQuery);
}

// DB_Delete_TIMEDJOBFORPET_wrap (0x660100, slot 7 of both pet keepers; chunk 110): the
// _TIMEDJOBFORPET delete statement (CTimedJob::BuildPetDeleteQuery, job in esi).
BOOL CTJ_SkillKeeperForPet::BuildDeleteQuery(std::string* pstrQuery)
{
    return BuildPetDeleteQuery(this, pstrQuery);
}

// DB_Delete_TIMEDJOBFORPET_wrap (0x660100)
BOOL CTJ_CompositeItemKeeperForPet::BuildDeleteQuery(std::string* pstrQuery)
{
    return BuildPetDeleteQuery(this, pstrQuery);
}

// ---------------------------------------------------------------------------------------------
// CTimedJobManagerForPet

// 0x6603A0
CTimedJobManagerForPet::CTimedJobManagerForPet()
{
}

// sub_660420 (chunk 95): the vftable, then the base destructor (sub_655A50).
CTimedJobManagerForPet::~CTimedJobManagerForPet()
{
}

// CTimedJobManagerForPet::vf04 (0x660530, chunk 95): for a job with a record ID its delete
// statement (slot 7) is posted. al: a leftover in the binary; the post's result or 0 here.
BYTE CTimedJobManagerForPet::DeleteJobRecord(CTimedJob* pJob)
{
    if (!pJob->GetRecordID())
        return 0;
    std::string strQuery;
    if (!pJob->BuildDeleteQuery(&strQuery))
        return 0;
    return (BYTE)AQ_BrutalQuery::Post(strQuery.c_str());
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

// CTimedJobManagerForPet::vf09 (0x660710)
BOOL CTimedJobManagerForPet::PostInsertJob(AQ_TimedJob* pJob, int nArg2)
{
    if (!PetOwner(m_pOwner))
        return FALSE;
    return GameDBJob_Post(pJob, nArg2);
}

// ---------------------------------------------------------------------------------------------
// CBuffCharacterStatusForPet (chunk 76)

namespace
{

const WORD MSG_PET_INVENTORY_SIZE   = 0x30C9;

inline ITimedJobCommonData* BuffJobRecord(CTimedJob* pJob)
{
    return (ITimedJobCommonData*)pJob->m_pRecord;
}

} // namespace

// CBuffCharacterStatusForPet::vf01. The old size (the int at the storage's +0x20) is read
// before Data3; the slots from it to the new size follow the header through g_PCDataStream.
int CBuffCharacterStatusForPet::Slot01()
{
    int nResult = CBuffCharacterStatus::Slot01();
    nResult = BuffJobRecord(m_pJob)->GetData2() - 1;
    if (nResult)
        return nResult;
    CGObjChar* pPet = static_cast<CGObjChar*>(m_pJob->m_pOwner);
    CGStorage* pInventory = &pPet->m_Inventory;
    int nOldSize = pInventory->m_nSize;
    BYTE byAdd = (BYTE)BuffJobRecord(m_pJob)->GetData3();
    pInventory->SetSize((BYTE)(nOldSize + byAdd));
    CTimedJobManager* pMgr =
        reinterpret_cast<CTimedJobManager*>(static_cast<CGObjChar*>(m_pJob->m_pOwner)->vf374());
    CMsg* pMsg = pMgr->AllocMsg(MSG_PET_INVENTORY_SIZE);
    if (!pMsg)
        return 0;
    BYTE bySize = (BYTE)pInventory->m_nSize;
    BYTE byKind = 2;
    DWORD dwGameID = static_cast<CGObj*>(m_pJob->m_pOwner)->GetGameID();
    pMsg->WriteBytes(&dwGameID, 4);
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&bySize, 1);
    CMsgStream& stream = g_PCDataStream;
    new (&stream) CMsgStream(pMsg);
    pInventory->WriteRangeToPCData(nOldSize, pInventory->m_nSize);
    stream.Detach(pMsg);
    pMgr->SendMsg(pMsg);
    return 0;
}

// CBuffCharacterStatusForPet::vf04. The difference is a BYTE; the size compare is signed.
int CBuffCharacterStatusForPet::Slot04()
{
    CBuffCharacterStatus::Slot04();
    if (BuffJobRecord(m_pJob)->GetData2() != 1)
        return 0;
    CGObjChar* pPet = static_cast<CGObjChar*>(m_pJob->m_pOwner);
    CGStorage* pInventory = &pPet->m_Inventory;
    BYTE bySize = (BYTE)pInventory->m_nSize;
    BYTE bySub = (BYTE)BuffJobRecord(m_pJob)->GetData3();
    if (bySize <= bySub)
    {
        BSAssertFail();
        return 0;
    }
    BYTE byDiff = (BYTE)(bySize - bySub);
    if (pInventory->m_nSize >= (int)byDiff)
        pInventory->m_nSize -= byDiff;
    else
        pInventory->m_nSize = 0;
    return 0;
}

// CBuffCharacterStatusForPet::vf05
BOOL CBuffCharacterStatusForPet::BuildInsertQuery(std::string* pstrQuery)
{
    return CTimedJob::BuildPetInsertQuery(m_pJob, pstrQuery);
}

// CBuffCharacterStatusForPet::vf06 (chunk 110): CTimedJob::BuildPetDeleteQuery of the job.
BOOL CBuffCharacterStatusForPet::BuildDeleteQuery(std::string* pstrQuery)
{
    return CTimedJob::BuildPetDeleteQuery(m_pJob, pstrQuery);
}
