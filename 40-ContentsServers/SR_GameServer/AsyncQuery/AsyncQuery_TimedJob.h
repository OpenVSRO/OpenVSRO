#pragma once

#include <string>

#include "SR_GameServer/Object/GObj.h"
#include "AsyncQuery_LogWriter.h"   // AQ_JOB_PARTS

class CGObj;

class CGObjPC;

class CTimedJob;

class CInstanceCOS;

struct ITimedJobCommonData;

// AQ_TimedJob (vftable 0xAE580C, 0x60 bytes): inserts a new timed job (CTimedJob) of a player:
// the timed job builds the statement, the answer goes to the player (slot 373).
class AQ_TimedJob : public AQ_Base
{
    AQ_JOB_PARTS(AQ_TimedJob)
public:
    // AQ_TimedJob::ctor (0x463030)
    AQ_TimedJob();
    // AQ_TimedJob::dtor (0x4630b0, deleting vf00 0x4643f0): the members only.
    virtual ~AQ_TimedJob() {}                                               // 0

    // AQ_TimedJob::vf02 (0x463130)
    virtual void ReleaseId();                                               // 2
    // AQ_TimedJob::vf06 (0x463200, also AQ_TimedJobForPet's): m_strQuery on connection 0 with
    // the return value; true when it is above 0. False without a JID or a statement.
    virtual bool Execute();                                                 // 6
    // AQ_TimedJob::vf07 (0x4632b0) / vf08 (0x4632f0): the player of the JID gets the answer
    // (slot 373); without the player the timed job goes back to its pool when m_dwReleaseIfNoPC is 1.
    // Always true.
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    // sub_44E370 / sub_44E390 (shared with AQ_WhisperBlockingJob): slot 342 of the player of
    // the JID (1 / 0), nothing without one.
    virtual void OnPost();                                                  // 9
    virtual void OnUnpost();                                                // 10
    // AQ_TimedJob::vf12 (0x463150): the job of a player for a timed job without a record ID
    // (both asserted); FALSE when the timed job builds no statement.
    virtual BOOL Init(CGObj* pObj, CTimedJob* pTimedJob);                   // 12

public:
    __int64         m_nResult;      // +28 the return value of the statement
    DWORD           m_dwJID;        // +30 slot 2 of the object
    DWORD           m_dw34;         // +34 not used
    CTimedJob*      m_pTimedJob;    // +38
    std::string     m_strQuery;     // +3C
    DWORD           m_dwReleaseIfNoPC; // +58 1: the timed job goes back to its pool without the
                                    //     player (0 after Init; set by no code of this part)
    DWORD           m_dw5C;         // +5C not used
};

C_ASSERT(FIELD_OFFSET(AQ_TimedJob, m_nResult) == 0x28);

C_ASSERT(FIELD_OFFSET(AQ_TimedJob, m_dwJID) == 0x30);

C_ASSERT(FIELD_OFFSET(AQ_TimedJob, m_pTimedJob) == 0x38);

C_ASSERT(FIELD_OFFSET(AQ_TimedJob, m_strQuery) == 0x3C);

C_ASSERT(FIELD_OFFSET(AQ_TimedJob, m_dwReleaseIfNoPC) == 0x58);

C_ASSERT(sizeof(AQ_TimedJob) == 0x60);

AQ_JOB_POOL_DECL(AQ_TimedJob);

// AQ_TimedJobForPet (vftable 0xAE5844, 0x68 bytes): the same for a timed job of a pet; the
// answer goes to the pet (slot 375 of the owner with the COS ID, then slot 373).
class AQ_TimedJobForPet : public AQ_TimedJob
{
    AQ_JOB_PARTS(AQ_TimedJobForPet)
public:
    // AQ_TimedJobForPet::ctor (0x463370)
    AQ_TimedJobForPet();
    // sub_4633D0 (deleting vf00 0x464450)
    virtual ~AQ_TimedJobForPet() {}                                         // 0

    // AQ_TimedJobForPet::vf02 (0x463420)
    virtual void ReleaseId();                                               // 2
    // AQ_TimedJobForPet::vf07 (0x4634f0) / vf08 (0x463530): false when the owner has no such
    // pet; true otherwise (also without the owner).
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    // AQ_TimedJobForPet::vf12 (0x463440): the job of a pet for a timed job without a record
    // ID; every failure is asserted.
    virtual BOOL Init(CGObj* pObj, CTimedJob* pTimedJob);                   // 12

private:
    bool Answer(BOOL bSucceeded);

public:
    DWORD           m_dwCOSID;      // +60 the ID of the pet's record
    BYTE            m_by64;         // +64 cleared by ReleaseId only
};

C_ASSERT(FIELD_OFFSET(AQ_TimedJobForPet, m_dwCOSID) == 0x60);

C_ASSERT(FIELD_OFFSET(AQ_TimedJobForPet, m_by64) == 0x64);

C_ASSERT(sizeof(AQ_TimedJobForPet) == 0x68);

AQ_JOB_POOL_DECL_EX(AQ_TimedJobForPet, AQ_TimedJob);

// ---------------------------------------------------------------------------------------------
// CTimedJob (TJ_PenaltyKeeper.h): GetRecord, GetRecordID (sub_650C00), BuildInsertQuery
// (slot 6) and ReturnToPool (slot 10).

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS36 (CGObj, CGObjPC, CGObjCOS)

// The record of a pet (+0x34).
inline CInstanceCOS* GObjCOS_GetRecord(CGObj* pObj)
{
    return (CInstanceCOS*)pObj->m_pRecord;
}

// slot 375 (+0x5DC): the pet of the player with the COS ID, NULL without one. Slot 373 of the
// result takes the answer.
// GObjPC_FindCOS: CGObjPC::vf375 (slot 375, 0x4DDBA0; LINKGAP pass 3).
