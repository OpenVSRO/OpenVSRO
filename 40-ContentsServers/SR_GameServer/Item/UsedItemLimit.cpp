#include "UsedItemLimit.h"

#include <time.h>
#include "BSNet/Msg/Msg.h"
#include "ServerCommon/RefData/InstanceRecords.h"        // ITimedJobCommonData
#include "SR_GameServer/TimedJob/TJ_PenaltyKeeper.h"
#include "SR_GameServer/TimedJob/TJ_PremiumKeeper.h"
#include "SR_GameServer/TimedJob/TJ_CharParamKeeper.h"
#include "BSLib/BSDebug.h"
#include "ServerCommon/RefData/RefDataObj.h"            // RefObjItem, RefTypeID_Is
#include "ServerCommon/RefData/ReferenceData.h"         // CReferenceData::FindRefObj
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/GameServerExtern.h"     // GetSingleton_CGameReferenceData
#include "GItemExpendable.h"      // CGItemExpendable::Use*
#include "SR_GameServer/Object/GObjPC.h"
#include "BSLib/Util/TimeSpan.h"            // CDateTime, CTimeSpan
#include "SR_GameServer/AsyncQuery/AsyncQuery.h"       // AQ_BrutalQuery::Post

// 0x653890: the derived constructors call it with the work in eax.
CCompositeItemWork::CCompositeItemWork()
{
    CCompositeItemWork::Reset();
}

// CCompositeItemWork::vf02
void CCompositeItemWork::AddValue(float fValue)
{
    m_fValue = fValue + m_fValue;
}

// CCompositeItemWork::vf03
void CCompositeItemWork::Reset()
{
    m_pJob = NULL;
    m_fValue = 0.0f;
    m_dw0C = 1;
    m_f04 = 3600.0f;                                        // flt_B45BA8
}

// sub_653920
CMsg* CCompositeItemWork::AllocMsg(WORD wOpcode)
{
    return m_pJob->m_pPeer->AllocMsg(wOpcode);
}

// sub_653930
void CCompositeItemWork::SendMsg(CMsg* pMsg)
{
    m_pJob->m_pPeer->SendMsg(pMsg);
}

namespace
{

inline ITimedJobCommonData* WorkRecord(CTimedJob* pJob)
{
    return (ITimedJobCommonData*)pJob->m_pRecord;
}

} // namespace

// sub_653F70
DWORD CCompositeItemWork::GetRemainCount()
{
    return (DWORD)WorkRecord(m_pJob)->GetData5() >> 16;
}

// sub_653F90
DWORD CCompositeItemWork::GetMaxCount()
{
    return (DWORD)WorkRecord(m_pJob)->GetData5();
}

// sub_653F20
void CCompositeItemWork::UseOnce()
{
    ITimedJobCommonData* pRecord = WorkRecord(m_pJob);
    WORD wRemain = (WORD)((DWORD)pRecord->GetData5() >> 16);
    WORD wMax = (WORD)pRecord->GetData5();
    if (wRemain)
        --wRemain;
    pRecord->SetData5((int)(wMax | ((DWORD)wRemain << 16)));
}

// ---------------------------------------------------------------------------------------------
// CUsedObjectLimit (chunk 70; slots 1 / 2 chunk 110)

// CUsedObjectLimit::ctor (0x653940): the base (Reset of CCompositeItemWork), then Reset.
CUsedObjectLimit::CUsedObjectLimit()
{
    CUsedObjectLimit::Reset();
}

// sub_653A10
int CUsedObjectLimit::GetRemainSeconds()
{
    ITimedJobCommonData* pRecord = WorkRecord(m_pJob);
    int nNow = (int)time(NULL);
    return CTimedJob::GetRemainSeconds(pRecord->GetData4(), nNow);
}

// sub_653A40. The period count is an unsigned division truncated to a BYTE.
void CUsedObjectLimit::RenewPeriod(int nRemainSeconds)
{
    if (nRemainSeconds > 0)
    {
        BSAssertFail();
        return;
    }
    ITimedJobCommonData* pRecord = WorkRecord(m_pJob);
    BYTE byPeriods = (BYTE)((DWORD)-nRemainSeconds / (DWORD)pRecord->GetData3());
    CDateTime dtEnd((__time32_t)pRecord->GetData4());
    CTimeSpan span((LONG)((byPeriods + 1) * pRecord->GetData3()));
    pRecord->SetData4((int)(dtEnd + span).GetTime());
    WORD wMax = (WORD)pRecord->GetData5();
    pRecord->SetData5((int)(wMax | ((DWORD)wMax << 16)));
    ITimedJobCommonData* pLogRecord = WorkRecord(m_pJob);
    int nData2 = pLogRecord->GetData2();
    int nData1 = pLogRecord->GetData1();
    int nJobID = pLogRecord->GetJobID();
    LogUse(2, (BYTE)GetRemainCount(), nJobID, nData1, nData2, pRecord);
}

// CUsedObjectLimit::vf01
int CUsedObjectLimit::Slot01()
{
    ITimedJobCommonData* pRecord = WorkRecord(m_pJob);
    int nRemain = GetRemainSeconds();
    if (nRemain <= 0)
    {
        RenewPeriod(nRemain);
        nRemain = 0;                // the binary: RenewPeriod's leftover
    }
    if (!m_dw0C)
        return nRemain;
    CMsg* pMsg = AllocMsg(m_awOpcode[0]);
    if (pMsg)
    {
        BYTE byRemain = (BYTE)GetRemainCount();
        int nData2 = WorkRecord(m_pJob)->GetData2();
        int nNow = (int)time(NULL);
        int nLeft = CTimedJob::GetRemainSeconds(pRecord->GetTimeToKeep(), nNow);
        int nJobID = WorkRecord(m_pJob)->GetJobID();
        pMsg->WriteBytes(&nJobID, 4);
        pMsg->WriteBytes(&nLeft, 4);
        pMsg->WriteBytes(&nData2, 4);
        pMsg->WriteBytes(&byRemain, 1);
    }
    SendMsg(pMsg);                                          // BUG(GS-3392)
    return 0;
}

// CUsedObjectLimit::vf02. x87: m_f04 <= m_fValue (fcompp, a NaN fails), then m_fValue - m_f04.
void CUsedObjectLimit::AddValue(float fValue)
{
    CCompositeItemWork::AddValue(fValue);
    ITimedJobCommonData* pRecord = WorkRecord(m_pJob);
    int nNow = (int)time(NULL);
    int nRemain = CTimedJob::GetRemainSeconds(pRecord->GetData4(), nNow);
    if (nRemain <= 0)
    {
        RenewPeriod(nRemain);
        std::string strQuery;
        m_pJob->BuildSaveQuery(&strQuery);
        AQ_BrutalQuery::Post(strQuery.c_str());
        if (m_dw0C)
        {
            CMsg* pMsg = AllocMsg(m_awOpcode[3]);
            if (pMsg)
            {
                int nData2 = WorkRecord(m_pJob)->GetData2();
                int nJobID = WorkRecord(m_pJob)->GetJobID();
                pMsg->WriteBytes(&nJobID, 4);
                pMsg->WriteBytes(&nData2, 4);
            }
            SendMsg(pMsg);                                  // BUG(GS-3392)
        }
    }
    if (m_f04 <= m_fValue)
    {
        BOOL bNotify = m_dw0C != 0;
        m_fValue = m_fValue - m_f04;
        ITimedJobCommonData* pNowRecord = WorkRecord(m_pJob);
        if (bNotify)
        {
            CMsg* pMsg = AllocMsg(m_awOpcode[2]);
            if (pMsg)
            {
                BYTE byRemain = (BYTE)GetRemainCount();
                int nData2 = WorkRecord(m_pJob)->GetData2();
                int nTime = (int)time(NULL);
                int nLeft = CTimedJob::GetRemainSeconds(pNowRecord->GetTimeToKeep(), nTime);
                int nJobID = WorkRecord(m_pJob)->GetJobID();
                pMsg->WriteBytes(&nJobID, 4);
                pMsg->WriteBytes(&nLeft, 4);
                pMsg->WriteBytes(&nData2, 4);
                pMsg->WriteBytes(&byRemain, 1);
                SendMsg(pMsg);
            }
        }
    }
}

// sub_654790 (UsedItemLimit.cpp by the address). The item ID is Data2 of the record (the whole
// DWORD is pushed).
WORD CUsedObjectLimit::UseAvatarNotice()
{
    WORD wResult = 2;
    if (!((CGObj*)m_pJob->m_pOwner)->IsPC())
    {
        BSAssertFail();
        return 2;
    }
    CGObjPC* pPC = (CGObjPC*)m_pJob->m_pOwner;
    int nItemID = WorkRecord(m_pJob)->GetData2();
    const RefObjCommon* pRef = reinterpret_cast<CReferenceData*>(
        GetSingleton_CGameReferenceData())->FindRefObj(nItemID);
    if (!pRef)
    {
        BSAssertFail();
        return 2;
    }
    if (RefTypeID_Is(pRef->TypeID, 0, 3, 3, 3, 4))
    {
        pPC->SetField21D4((DWORD)WorkRecord(m_pJob)->GetData2());
        ITimedJobCommonData* pRecord = WorkRecord(m_pJob);
        wResult = 1;
        int nData2 = pRecord->GetData2();
        int nData1 = WorkRecord(m_pJob)->GetData1();
        int nJobID = WorkRecord(m_pJob)->GetJobID();
        LogUse(1, 0xFF, nJobID, nData1, nData2, pRecord);
    }
    return wResult;
}

// CUsedObjectLimit::vf03
void CUsedObjectLimit::Reset()
{
    CCompositeItemWork::Reset();
    m_awOpcode[3] = 0;
    m_awOpcode[2] = 0;
    m_awOpcode[1] = 0;
    m_awOpcode[0] = 0;
}

// CUsedObjectLimit::vf04
int CUsedObjectLimit::Slot04()
{
    if (!m_dw0C)
        return 0;
    CMsg* pMsg = AllocMsg(m_awOpcode[1]);
    if (pMsg)
    {
        ITimedJobCommonData* pRecord = WorkRecord(m_pJob);
        int nData2 = pRecord->GetData2();
        int nJobID = pRecord->GetJobID();
        pMsg->WriteBytes(&nJobID, 4);
        pMsg->WriteBytes(&nData2, 4);
    }
    SendMsg(pMsg);                                          // BUG(GS-2530)
    return 0;
}

// ---------------------------------------------------------------------------------------------
// CUsedItemLimit (chunk 81)

// CUsedItemLimit::ctor (m_awOpcode[1] is the message of CUsedObjectLimit::Slot04)
CUsedItemLimit::CUsedItemLimit()
{
    m_awOpcode[0] = 0x3159;
    m_awOpcode[1] = 0x315B;
    m_awOpcode[2] = 0x315A;
    m_awOpcode[3] = 0x3161;
}

// 0x654030
CUsedItemLimit::~CUsedItemLimit()
{
}

// sub_6538D0. The data DWORD is passed where the log takes the item pointer (the timed job
// manager's slot 5 signature), the record where it takes the parameter.
void CUsedObjectLimit::LogUse(BYTE byFrom, BYTE byTo, int nJobID, int nData1, int nData2,
                              ITimedJobCommonData* pRecord)
{
    if (!((CGObj*)m_pJob->m_pOwner)->IsPC())
    {
        BSAssertFail();
        return;
    }
    m_pJob->m_pPeer->LogItem(122, byFrom, byTo, (DWORD)nJobID, nData1, NULL,
                             (CGItem*)(INT_PTR)nData2, pRecord);
}

// CUsedItemLimit::vf07 (asm; the decompiler lost the message argument). The remaining count
// is read as a BYTE.
WORD CUsedItemLimit::Use(CMsg* pMsg)
{
    WORD wResult = 2;
    CGObj* pOwner = (CGObj*)m_pJob->m_pOwner;
    if (!pOwner->IsPC())
    {
        BSAssertFail();
        return 2;
    }
    CGObjPC* pPC = static_cast<CGObjPC*>(pOwner);
    int nRefItemID = WorkRecord(m_pJob)->GetData2();
    const RefObjItem* pRef = (const RefObjItem*)reinterpret_cast<CReferenceData*>(
        GetSingleton_CGameReferenceData())->FindRefObj(nRefItemID);
    if (!pRef)
    {
        BSAssertFail();
        return 2;
    }
    WORD wTypeID = pRef->GetTypeID();
    if (!RefTypeID_Is(wTypeID, 0, 3, 3))
        return 2;
    if (pPC->GetLifeState() == 2 &&
        ((pRef->GetTypeID() & 0x780) != 0x680 || (pRef->GetTypeID() & 0xF800) != 0x3000))
        return 0x1889;
    wTypeID = pRef->GetTypeID();
    switch ((wTypeID >> 7) & 0x0F)
    {
    case 1:
        if ((wTypeID & 0xF800) != 0x4000)
            return wResult;
        wResult = CGItemExpendable::CheckHwanItem((CGObjChar*)pPC);
        if (wResult != 1)
            return wResult;
        {
            ITimedJobCommonData* pRecord = WorkRecord(m_pJob);
            if (!pRecord)
            {
                BSAssertFail();
                return 2;
            }
            if ((int)(BYTE)GetRemainCount() - 1 <= 0)
            {
                if (pPC->HasServiceKind5('UIL1', pRecord->GetData2()))
                    pRecord->SetTimeToKeep((int)time(NULL));
                if (pPC->HasServiceKind10(0x706874))
                {
                    // The kind 10 service is a timed job (its slot 11).
                    CTimedJob* pJob = reinterpret_cast<CTimedJob*>(pPC->FindKind10Service());
                    if (!pJob)
                    {
                        LogPrintf(0x2000001, "pTimedJob has NULL Pointer!");
                        BSAssertFail();
                        return 2;
                    }
                    if (!pJob->Slot11())
                    {
                        BSAssertFail();
                        return 2;
                    }
                }
                if ((DWORD)pRef->CoolTime)
                    pPC->m_Block1F40.StartItemCoolTime((DWORD)pRef->ID, pRef->CoolTimeID,
                                                       pRef->CoolTime, 0);
            }
        }
        wResult = CGItemExpendable::UseHwanItem((CGObjChar*)pPC, (BYTE)pRef->Params[0].Param);
        break;
    case 3:
        if ((wTypeID >> 11) == 1)
        {
            wResult = CGItemExpendable::UseResurrectScroll(pPC, pRef->Params[0].Param,
                                                           pRef->Params[1].Param,
                                                           &pRef->Params[2].Desc,
                                                           &pRef->Params[3].Desc);
        }
        else if ((wTypeID >> 11) == 3)
        {
            wResult = CGItemExpendable::UseReturnScroll(pMsg, pPC, pRef->Params[0].Param,
                                                        pRef->Params[1].Param);
        }
        else
        {
            return wResult;
        }
        break;
    case 13:
        if ((wTypeID & 0xF800) != 0x3000)
            return wResult;
        wResult = CGItemExpendable::UseResurrection((DWORD)pRef->Params[0].Param,
                                                    (CGObjChar*)pPC,
                                                    (DWORD)pRef->Params[2].Param,
                                                    (DWORD)pRef->Params[1].Param);
        break;
    default:
        return wResult;
    }
    if (wResult == 1)
    {
        ITimedJobCommonData* pRecord = WorkRecord(m_pJob);
        int nData2 = pRecord->GetData2();
        int nData1 = WorkRecord(m_pJob)->GetData1();
        int nJobID = WorkRecord(m_pJob)->GetJobID();
        LogUse(1, (BYTE)(GetRemainCount() - 1), nJobID, nData1, nData2, pRecord);
    }
    return wResult;
}

// ---------------------------------------------------------------------------------------------
// CUsedQuestLimit (chunk 87)

// CUsedQuestLimit::ctor (0x6543D0, __stdcall): the base, then m_dw0C 0.
CUsedQuestLimit::CUsedQuestLimit()
{
    m_dw0C = 0;
}

// sub_654450 (the vector deleting slot 0 0x654430): the base's destructor only.
CUsedQuestLimit::~CUsedQuestLimit()
{
}

// CUsedQuestLimit::vf07: nothing is used; 1.
WORD CUsedQuestLimit::Use(CMsg* /*pMsg*/)
{
    return 1;
}

// ---------------------------------------------------------------------------------------------
// CBuffItem (chunk 67): the messages 0x315C (start), 0x315D (every period of m_f04) and 0x315E
// (end) carry the job ID, the seconds left (CTimedJob::GetRemainSeconds) and Data2.

namespace
{

const WORD MSG_BUFF_ITEM_START          = 0x315C;

const WORD MSG_BUFF_ITEM_UPDATE         = 0x315D;

const WORD MSG_BUFF_ITEM_END            = 0x315E;

// {job ID, seconds left, Data2} of a buff item message.
void WriteBuffItemState(CMsg* pMsg, ITimedJobCommonData* pRecord)
{
    int nData2 = pRecord->GetData2();
    int nRemain = CTimedJob::GetRemainSeconds(pRecord->GetTimeToKeep(), (int)time(NULL));
    int nJobID = pRecord->GetJobID();
    pMsg->WriteBytes(&nJobID, 4);
    pMsg->WriteBytes(&nRemain, 4);
    pMsg->WriteBytes(&nData2, 4);
}

} // namespace

// CBuffItem::ctor (0x6544B0): the base's constructor, then the vftable.
CBuffItem::CBuffItem()
{
}

// CBuffItem::dtor (0x654530, scalar deleting vf00 0x654510): the vftable only.
CBuffItem::~CBuffItem()
{
}

// CBuffItem::vf01. The message is sent also when none was allocated (BUG(GS-2530)). eax: the
// send's result in the binary (the callers ignore it).
int CBuffItem::Slot01()
{
    CMsg* pMsg = AllocMsg(MSG_BUFF_ITEM_START);
    if (pMsg)
        WriteBuffItemState(pMsg, WorkRecord(m_pJob));
    SendMsg(pMsg);
    return 0;
}

// CBuffItem::vf02: the base adds the time; a full period of m_f04 is taken off and reported.
void CBuffItem::AddValue(float fValue)
{
    CCompositeItemWork::AddValue(fValue);
    if (m_f04 <= m_fValue)
    {
        m_fValue = m_fValue - m_f04;
        CMsg* pMsg = AllocMsg(MSG_BUFF_ITEM_UPDATE);
        if (pMsg)
            WriteBuffItemState(pMsg, WorkRecord(m_pJob));
        SendMsg(pMsg);                                      // BUG(GS-2530)
    }
}

// CBuffItem::vf03: the base's Reset, then m_fValue 0.
void CBuffItem::Reset()
{
    CCompositeItemWork::Reset();
    m_fValue = 0.0f;
}

// CBuffItem::vf04: {job ID, Data2}; sent also when none was allocated (BUG(GS-2530)).
int CBuffItem::Slot04()
{
    CMsg* pMsg = AllocMsg(MSG_BUFF_ITEM_END);
    if (pMsg)
    {
        ITimedJobCommonData* pRecord = WorkRecord(m_pJob);
        int nData2 = pRecord->GetData2();
        int nJobID = pRecord->GetJobID();
        pMsg->WriteBytes(&nJobID, 4);
        pMsg->WriteBytes(&nData2, 4);
    }
    SendMsg(pMsg);
    return 0;
}
