#include "BuffCharacterStatus.h"

#include <time.h>
#include "BSLib/Util/TimeSpan.h"                 // CDateTime
#include "BSNet/Msg/Msg.h"
#include "ServerCommon/RefData/InstanceRecords.h"        // ITimedJobCommonData
#include "SR_GameServer/Object/GObj.h"
#include "SR_GameServer/TimedJob/TJ_PenaltyKeeper.h"     // CTimedJob

// BuffCharacterStatus.cpp: CBuffCharacterStatus (chunk 67). The messages 0x325C (start),
// 0x325D (every period of m_f04) and 0x325E (end) carry the owner's game ID, the job ID, the
// seconds left (start / update) and Data2 as a BYTE. Unlike CBuffItem nothing is sent when no
// message was allocated.

namespace
{

const WORD MSG_BUFF_STATUS_START        = 0x325C;

const WORD MSG_BUFF_STATUS_UPDATE       = 0x325D;

const WORD MSG_BUFF_STATUS_END          = 0x325E;

inline ITimedJobCommonData* JobRecord(CTimedJob* pJob)
{
    return (ITimedJobCommonData*)pJob->m_pRecord;
}

inline DWORD OwnerGameID(CTimedJob* pJob)
{
    return ((CGObj*)pJob->m_pOwner)->GetGameID();
}

} // namespace

// CBuffCharacterStatus::ctor (0x6548B0): the base's constructor, then the vftable.
CBuffCharacterStatus::CBuffCharacterStatus()
{
}

// CBuffCharacterStatus::dtor (0x654930, scalar deleting vf00 0x654910): the vftable only.
CBuffCharacterStatus::~CBuffCharacterStatus()
{
}

// CBuffCharacterStatus::vf01: the seconds left are taken from CDateTime::GetCurrent before the
// message. eax: NULL without a message, else the send's result (the callers ignore it).
int CBuffCharacterStatus::Slot01()
{
    ITimedJobCommonData* pRecord = JobRecord(m_pJob);
    int nRemain = CTimedJob::GetRemainSeconds(pRecord->GetTimeToKeep(),
                                              (int)CDateTime::GetCurrent().GetTime());
    CMsg* pMsg = AllocMsg(MSG_BUFF_STATUS_START);
    if (!pMsg)
        return 0;
    BYTE byData2 = (BYTE)JobRecord(m_pJob)->GetData2();
    int nJobID = JobRecord(m_pJob)->GetJobID();
    DWORD dwGameID = OwnerGameID(m_pJob);
    pMsg->WriteBytes(&dwGameID, 4);
    pMsg->WriteBytes(&nJobID, 4);
    pMsg->WriteBytes(&nRemain, 4);
    pMsg->WriteBytes(&byData2, 1);
    SendMsg(pMsg);
    return 0;
}

// CBuffCharacterStatus::vf02 (inherited by CBuffCharacterStatusForPet): as CBuffItem::AddValue
// with the time of time(0).
void CBuffCharacterStatus::AddValue(float fValue)
{
    CCompositeItemWork::AddValue(fValue);
    if (m_f04 <= m_fValue)
    {
        m_fValue = m_fValue - m_f04;
        CMsg* pMsg = AllocMsg(MSG_BUFF_STATUS_UPDATE);
        if (!pMsg)
            return;
        ITimedJobCommonData* pRecord = JobRecord(m_pJob);
        BYTE byData2 = (BYTE)pRecord->GetData2();
        int nRemain = CTimedJob::GetRemainSeconds(pRecord->GetTimeToKeep(), (int)time(NULL));
        int nJobID = pRecord->GetJobID();
        DWORD dwGameID = OwnerGameID(m_pJob);
        pMsg->WriteBytes(&dwGameID, 4);
        pMsg->WriteBytes(&nJobID, 4);
        pMsg->WriteBytes(&nRemain, 4);
        pMsg->WriteBytes(&byData2, 1);
        SendMsg(pMsg);
    }
}

// CBuffCharacterStatus::vf03 (a thunk to the base's slot 3).
void CBuffCharacterStatus::Reset()
{
    CCompositeItemWork::Reset();
}

// CBuffCharacterStatus::vf04: {owner game ID, job ID, Data2 BYTE}.
int CBuffCharacterStatus::Slot04()
{
    CMsg* pMsg = AllocMsg(MSG_BUFF_STATUS_END);
    if (!pMsg)
        return 0;
    BYTE byData2 = (BYTE)JobRecord(m_pJob)->GetData2();
    int nJobID = JobRecord(m_pJob)->GetJobID();
    DWORD dwGameID = OwnerGameID(m_pJob);
    pMsg->WriteBytes(&dwGameID, 4);
    pMsg->WriteBytes(&nJobID, 4);
    pMsg->WriteBytes(&byData2, 1);
    SendMsg(pMsg);
    return 0;
}
