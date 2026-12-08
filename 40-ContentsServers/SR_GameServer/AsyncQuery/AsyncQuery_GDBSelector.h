#pragma once
#include "AsyncQuery_LogWriter.h"


// AQ_GDBSelector (vftable 0xAE3AD8, 0x38 bytes): the silk of a player read from the billing
// pages of the multi farm manager (billing_silkdatacall.asp) instead of the database; the answer
// (slot 373) takes the three values.
class AQ_GDBSelector : public AQ_Base
{
    AQ_JOB_PARTS(AQ_GDBSelector)
public:
    // AQ_GDBSelector::ctor (0x4500e0)
    AQ_GDBSelector();
    // sub_450150 (deleting vf00 0x450ad0): only the base destructors.
    virtual ~AQ_GDBSelector() {}                                            // 0

    // AQ_GDBSelector::vf02 (0x450270)
    virtual void ReleaseId();                                               // 2
    // AQ_GDBSelector::vf06 (0x450290): the silk of m_dwJID; false without a JID or when the
    // billing call fails.
    virtual bool Execute();                                                 // 6
    // sub_450320 (shared with AQ_StorageExpander slot 7): the player of the JID gets the
    // answer (slot 373). Always true.
    virtual bool OnComplete();                                              // 7
    // AQ_GDBSelector::vf08 (0x450350): logged, then the same with FALSE. Always true.
    virtual bool OnFail();                                                  // 8
    // nullsub_1 (0x66b100)
    virtual void OnPost() {}                                                // 9
    virtual void OnUnpost() {}                                              // 10

    // sub_4501E0 (job in esi, __stdcall; CGObjPC slot 391): FALSE for JID 0 (asserted) or when
    // the billing server is not ready; otherwise the owner task and the JID.
    BOOL Init(DWORD dwJID);

public:
    DWORD   m_dwJID;        // +28
    int     m_nSilk;        // +2C the first value of the billing answer
    int     m_nSilkGift;    // +30 the second
    int     m_nSilkPoint;   // +34 the third
};

C_ASSERT(FIELD_OFFSET(AQ_GDBSelector, m_dwJID) == 0x28);

C_ASSERT(FIELD_OFFSET(AQ_GDBSelector, m_nSilkPoint) == 0x34);

C_ASSERT(sizeof(AQ_GDBSelector) == 0x38);

AQ_JOB_POOL_DECL(AQ_GDBSelector);

// The billing calls (sub_6A11E0 / sub_6A1750, chunk 65): CCgiCallForMuiltiFarmMgr::
// CheckBillingServerState / GetSilkData (ServerCommon\CgiCallForMuiltiFarmMgr.h).
