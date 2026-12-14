#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "BSLib/Util/TimeSpan.h"
#include "ServerCommon/GuildCommon.h"
#include "ServerCommon/PartyInfo.h"

class CMsg;
class CUser;

// Transactions: a request of a user that needs the answer of other users (friend request,
// party match join, mentor application, guild war, call user). COverlappedJobMgr (SM_main3)
// registers the job, sends the request as 0x7C00 to the other users' game servers (SendRequest),
// passes their answers (0xBC00, OnAnswer) and times the job out (OnTimeout).

// transaction (vftable 0x78361c, 0x3C bytes).
class transaction
{
public:
    // transaction::ctor (0x420670): a job ID from the overlapped job manager's ID pool, reset.
    transaction();
    // transaction::dtor (0x41fcc0, deleting destructor vf00 0x41fd30): the participant list.
    virtual ~transaction() {}                                                   // 0
    // transaction::vf01 (0x4206f0)
    virtual void Init(DWORD dwRequesterJID, WORD wOpcode, DWORD dwTargetJID, float fTimeout,
                      DWORD dwData1, DWORD dwData2);                            // 1
    // transaction::vf02 (0x420720): every value cleared, the participant list emptied.
    virtual void Reset();                                                       // 2
    // trs_*_job::vf03: back to the pool of the job class.
    virtual void Release() = 0;                                                 // 3
    // No answer in time (nullsub 0x409e10 here).
    virtual void OnTimeout() {}                                                 // 4
    // The answer of dwAnswerJID (0xBC00).
    virtual void OnAnswer(CMsg* pMsg, DWORD dwAnswerJID) = 0;                   // 5
    // The 0x7C00 request to the other users; pMsg holds the request data of the requester.
    virtual bool SendRequest(CMsg* pMsg) = 0;                                   // 6
    // The job is noted in the pending list of pUser (COverlappedJobMgr::TryRegisterJob).
    virtual bool AddPending(CUser* pUser) = 0;                                  // 7
    // The job leaves the pending list of the requester.
    virtual void RemovePending() = 0;                                           // 8

    // transaction::AddParticipantJID (0x420750): asserts when the JID is in the list.
    void AddParticipantJID(DWORD dwJID);
    // transaction::RemoveParticipantJID (0x4207c0)
    void RemoveParticipantJID(DWORD dwJID);
    // transaction::HasParticipantJID (0x420850)
    BOOL HasParticipantJID(DWORD dwJID) const;
    // OverlappedJob_VecCount_420830
    size_t GetParticipantCount() const     { return m_vecParticipantJID.size(); }

public:
    DWORD               m_dwJobID;              // +00 (after the vftable: +04)
    DWORD               m_dwRequesterJID;       // +08
    WORD                m_wOpcode;              // +0C
    DWORD               m_dwTargetJID;          // +10
    std::vector<DWORD>  m_vecParticipantJID;    // +14
    DWORD               m_dwData1;              // +24
    DWORD               m_dwData2;              // +28
    float               m_fTimeout;             // +2C seconds
    float               m_fElapsed;             // +30
    BYTE                m_bInUse;               // +34 handed out by the pool
    DWORD               m_dwTargetSessionID;    // +38 game server of the target
};

C_ASSERT(FIELD_OFFSET(transaction, m_dwJobID) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(transaction, m_wOpcode) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(FIELD_OFFSET(transaction, m_vecParticipantJID) == (sizeof(void*) == 8 ? 24 : 0x14));
C_ASSERT(FIELD_OFFSET(transaction, m_fTimeout) == (sizeof(void*) == 8 ? 56 : 0x2C));
C_ASSERT(FIELD_OFFSET(transaction, m_bInUse) == (sizeof(void*) == 8 ? 64 : 0x34));
C_ASSERT(FIELD_OFFSET(transaction, m_dwTargetSessionID) == (sizeof(void*) == 8 ? 68 : 0x38));
C_ASSERT(sizeof(transaction) == (sizeof(void*) == 8 ? 72 : 0x3C));

// "why do you about to delete already deleted !!! [%s]" and an assert.
void Transaction_LogDoubleRelease(const char* pszName);

// The shape every trs_*_job shares: a CChunkAllocatorST pool of the class (500 per block, named
// after it), the in-use byte, Release (vf03: T::ResetJobData, then the pool), the static
// release of a job pointer (trs_*_job_Pool_Release) and Delete (vf09, the double release log).
#define TRANSACTION_JOB_PARTS(T)                                                            \
public:                                                                                     \
    /* trs_*_job_PoolAlloc (0x4203b0, 0x420430, 0x4204b0, 0x420530, 0x4205b0) */            \
    static T* Alloc()                                                                       \
    {                                                                                       \
        T* p = s_Pool.Alloc();                                                              \
        if (p)                                                                              \
            p->m_bInUse = 1;                                                                \
        return p;                                                                           \
    }                                                                                       \
                                                                                            \
    /* trs_*_job_Pool_Release (0x4203c0, 0x420440, 0x4204c0, 0x420540, 0x4205c0) */         \
    static void FreePtr(T*& p)                                                              \
    {                                                                                       \
        if (p)                                                                              \
        {                                                                                   \
            if (p->m_bInUse)                                                                \
            {                                                                               \
                p->m_bInUse = 0;                                                            \
                p->Reset();                                                                 \
                s_Pool.Free(p);                                                             \
            }                                                                               \
            p = NULL;                                                                       \
        }                                                                                   \
    }                                                                                       \
                                                                                            \
    /* vf03 (0x41fe20, 0x41fda0, 0x4202e0, 0x4201c0, 0x420360) */                           \
    virtual void Release()  /* 3 */                                                         \
    {                                                                                       \
        T* p = this;                                                                        \
        p->ResetJobData();                                                                  \
        FreePtr(p);                                                                         \
    }                                                                                       \
                                                                                            \
    /* vf09 (0x4203f0, 0x420470, 0x4204f0, 0x420570, 0x4205f0) */                           \
    virtual void Delete()  /* 9 */                                                          \
    {                                                                                       \
        if (!m_bInUse)                                                                      \
        {                                                                                   \
            Transaction_LogDoubleRelease(T::s_pszPoolName);                                 \
            return;                                                                         \
        }                                                                                   \
        m_bInUse = 0;                                                                       \
        Reset();                                                                            \
        s_Pool.Free(this);                                                                  \
    }                                                                                       \
                                                                                            \
public:                                                                                     \
    static CChunkAllocatorST<T> s_Pool;                                                     \
    static const char* const s_pszPoolName;

#define TRANSACTION_JOB_POOL_IMPLEMENT(class_name)                                          \
    CChunkAllocatorST<class_name> class_name::s_Pool(NULL, 0, 500, #class_name);            \
    const char* const class_name::s_pszPoolName = #class_name;

// ---------------------------------------------------------------------------------------------
// trs_messenger_job (vftable 0x783644): the friend request 0x7302.

class trs_messenger_job : public transaction
{
    TRANSACTION_JOB_PARTS(trs_messenger_job)
public:
    // trs_messenger_job::ctor (0x4208a0) / dtor (0x41fd50)
    trs_messenger_job();

    virtual void OnTimeout();                                       // 4 (0x420a00)
    virtual void OnAnswer(CMsg* pMsg, DWORD dwAnswerJID);           // 5 (0x420900)
    virtual bool SendRequest(CMsg* pMsg);                           // 6 (0x420950)
    virtual bool AddPending(CUser* pUser);                          // 7 (0x420a40)
    virtual void RemovePending();                                   // 8 (0x420a80)

    void ResetJobData() {}
};

C_ASSERT(sizeof(trs_messenger_job) == (sizeof(void*) == 8 ? 72 : 0x3C));

// ---------------------------------------------------------------------------------------------
// trs_mentor_job (vftable 0x783670): the training camp application 0x747E.

// The application of a character (0x2C bytes). Same as sm-party TrainingCamp.h (plus the
// constructor); keep one at merge.
struct TrainingCampApplyReq
{
    // 0x4285b0 (sMentorJobData_ctor) clears the values; 0x41fe50 is the string destructor.
    TrainingCampApplyReq() : m_dwRegID(0), m_dw04(0), m_by08(0), m_byLevel(0), m_dw0C(0) {}

    // 0x45d530: entry ID, DWORD, two BYTEs (the second is the level), DWORD, text.
    void ReadFromMsg(CMsg* pMsg);

    DWORD       m_dwRegID;      // +00
    DWORD       m_dw04;         // +04
    BYTE        m_by08;         // +08
    BYTE        m_byLevel;      // +09
    DWORD       m_dw0C;         // +0C
    std::string m_strText;      // +10

    // Former free functions (R4b, TrainingCampApplyReq placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // sMentorJobData_Write (0x427ae0): the application into the 0x7C00 request.
    void Write(CMsg* pMsg) const;                           // 0x427AE0
};

C_ASSERT(sizeof(TrainingCampApplyReq) == (sizeof(void*) == 8 ? 48 : 0x2C));

class trs_mentor_job : public transaction
{
    TRANSACTION_JOB_PARTS(trs_mentor_job)
public:
    // trs_mentor_job::ctor (0x420ad0) / dtor (0x41fdc0)
    trs_mentor_job();

    virtual void OnTimeout();                                       // 4 (0x420b40)
    virtual void OnAnswer(CMsg* pMsg, DWORD dwAnswerJID);           // 5 (0x420b70)
    virtual bool SendRequest(CMsg* pMsg);                           // 6 (0x420be0)
    virtual bool AddPending(CUser* pUser);                          // 7 (0x420ca0)
    virtual void RemovePending();                                   // 8 (0x420ce0)

    // trs_mentor_job::vf03 (0x41fe20): the application cleared.
    void ResetJobData();

public:
    TrainingCampApplyReq    m_Req;      // +3C
};

C_ASSERT(FIELD_OFFSET(trs_mentor_job, m_Req) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(sizeof(trs_mentor_job) == (sizeof(void*) == 8 ? 120 : 0x68));

// ---------------------------------------------------------------------------------------------
// trs_party_job (vftable 0x7836a4): the party match join 0x706D and the party member summon
// 0x7D1B.

// The answers of a party member summon (0x48 bytes, vftable; pooled like the jobs).
struct sSummonPartyMemberData
{
public:
    // sSummonPartyMemberData::ctor (0x41fec0)
    sSummonPartyMemberData();

    // sSummonPartyMemberData::vf00 (0x420630): the double release log, or reset and back to the
    // pool.
    virtual void Release();                                                     // 0
    // sSummonPartyMemberData::dtor (0x41ff30, vector deleting destructor 0x425cb0)
    virtual ~sSummonPartyMemberData();                                          // 1

    // sSummonPartyMemberData::Reset (0x41ffa0): the values cleared, the time stamped, the
    // answers freed.
    void Reset();
    // sSummonPartyMemberData::AddMember (0x420070): 1 when the answer of the member (key
    // m_dw00) was added, 0 (asserted) for NULL or a member that answered before.
    int AddMember(sPartySetting* pSetting);

public:
    BYTE                                m_bInUse;           // +04
    DWORD                               m_dwRequesterJID;   // +08
    DWORD                               m_dwWorldLayer;     // +0C world ID, layer ID
    BYTE                                m_bySent;           // +10 requests sent
    BYTE                                m_byAnswered;       // +11
    CDateTime                           m_Time;             // +14
    std::map<DWORD, sPartySetting*>     m_mapAnswer;        // +3C

    static CChunkAllocatorST<sSummonPartyMemberData> s_Pool;
};

C_ASSERT(FIELD_OFFSET(sSummonPartyMemberData, m_dwRequesterJID) == (sizeof(void*) == 8 ? 12 : 0x08));
C_ASSERT(FIELD_OFFSET(sSummonPartyMemberData, m_Time) == (sizeof(void*) == 8 ? 24 : 0x14));
C_ASSERT(FIELD_OFFSET(sSummonPartyMemberData, m_mapAnswer) == (sizeof(void*) == 8 ? 64 : 0x3C));
C_ASSERT(sizeof(sSummonPartyMemberData) == (sizeof(void*) == 8 ? 80 : 0x48));

class trs_party_job : public transaction
{
    TRANSACTION_JOB_PARTS(trs_party_job)
public:
    // trs_party_job::ctor (0x420d30) / dtor (0x420130)
    trs_party_job();

    // trs_party_job::vf01 (0x420dc0): the summon data reset and the requester noted.
    virtual void Init(DWORD dwRequesterJID, WORD wOpcode, DWORD dwTargetJID, float fTimeout,
                      DWORD dwData1, DWORD dwData2);                    // 1
    // trs_party_job::vf02 (0x421500): the target session, the party info, the master's answer
    // and the summon data cleared.
    virtual void Reset();                                               // 2
    virtual void OnTimeout();                                           // 4 (0x420e10)
    virtual void OnAnswer(CMsg* pMsg, DWORD dwAnswerJID);               // 5 (0x420e50)
    virtual bool SendRequest(CMsg* pMsg);                               // 6 (0x421120)
    virtual bool AddPending(CUser* pUser);                              // 7 (0x421370)
    // trs_party_job::vf08 (0x421420): 0x7D1B removes the pending entry of every member that
    // answered.
    virtual void RemovePending();                                       // 8

    // trs_party_job::vf03 (0x4201c0): the party info reset.
    void ResetJobData()                     { m_Info.Reset(); }

public:
    sPartyInfo              m_Info;     // +3C
    sPartyMemberInfo        m_Master;   // +B0 the answer of the match entry's master
    sSummonPartyMemberData  m_Summon;   // +114
};

C_ASSERT(FIELD_OFFSET(trs_party_job, m_Info) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(FIELD_OFFSET(trs_party_job, m_Master) == (sizeof(void*) == 8 ? 200 : 0xB0));
C_ASSERT(FIELD_OFFSET(trs_party_job, m_Summon) == (sizeof(void*) == 8 ? 312 : 0x114));
C_ASSERT(sizeof(trs_party_job) == (sizeof(void*) == 8 ? 392 : 0x15C));

// ---------------------------------------------------------------------------------------------
// trs_guild_job: the guild war requests 0x7110 (declaration, with the guild name and the war
// data) and 0x7112 (hostile request).

class trs_guild_job : public transaction
{
    TRANSACTION_JOB_PARTS(trs_guild_job)
public:
    // trs_guild_job::ctor (0x4215e0)
    trs_guild_job();

    virtual void OnTimeout();                                           // 4 (0x4217f0)
    virtual void OnAnswer(CMsg* pMsg, DWORD dwAnswerJID);               // 5 (0x421650)
    virtual bool SendRequest(CMsg* pMsg);                               // 6 (0x421660)
    virtual bool AddPending(CUser* pUser);                              // 7 (0x421830)
    virtual void RemovePending();                                       // 8 (0x421870)

    // trs_guild_job::vf03 (0x4202e0): the guild job data cleared.
    void ResetJobData()
    {
        m_Data.m_b00 = 0;
        m_Data.m_b01 = 0;
        m_Data.m_dw04 = 0;
        m_Data.m_dw08 = 0;
    }

public:
    sGuildJobData   m_Data;     // +3C
};

C_ASSERT(FIELD_OFFSET(trs_guild_job, m_Data) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(sizeof(trs_guild_job) == (sizeof(void*) == 8 ? 88 : 0x48));

// ---------------------------------------------------------------------------------------------
// trs_calluser_job: the call user requests 0x702E, 0x7030 and 0x751A (CCallUserMgr); the
// position of the caller goes to the users that accept.

// A position read and written as one 12-byte block.
struct sCallUserPos
{
    float   fX;
    float   fY;
    float   fZ;
};

class trs_calluser_job : public transaction
{
    TRANSACTION_JOB_PARTS(trs_calluser_job)
public:
    // trs_calluser_job::ctor (0x4218c0)
    trs_calluser_job();

    // trs_calluser_job::vf04 (0x421ad0): only the opcode check.
    virtual void OnTimeout();                                           // 4
    // trs_calluser_job::vf05 (0x421930): the answer byte to CCallUserMgr::OnCallUserResult.
    virtual void OnAnswer(CMsg* pMsg, DWORD dwAnswerJID);               // 5
    // trs_calluser_job::vf06 (0x421990): one 0x7C00 per participant with the request data.
    virtual bool SendRequest(CMsg* pMsg);                               // 6
    virtual bool AddPending(CUser* pUser);                              // 7 (0x421af0)
    virtual void RemovePending();                                       // 8 (0x421b40)

    // trs_calluser_job::vf03 (0x420360) resets nothing.
    void ResetJobData() {}

    static bool IsCallUserOpcode(WORD wOpcode)
    {
        return wOpcode == 0x702E || wOpcode == 0x7030 || wOpcode == 0x751A;
    }

public:
    WORD    m_wWorldID;     // +3C the caller's position (read from the request)
    WORD    m_wLayerID;     // +3E
    WORD    m_wRegionID;    // +40
    WORD    m_w42;          // +42
    sCallUserPos m_Pos;     // +44
    DWORD   m_dw50;         // +50
};

C_ASSERT(FIELD_OFFSET(trs_calluser_job, m_wWorldID) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(FIELD_OFFSET(trs_calluser_job, m_Pos) == (sizeof(void*) == 8 ? 80 : 0x44));
C_ASSERT(FIELD_OFFSET(trs_calluser_job, m_dw50) == (sizeof(void*) == 8 ? 92 : 0x50));
C_ASSERT(sizeof(trs_calluser_job) == (sizeof(void*) == 8 ? 96 : 0x54));

// Transaction_SendAuthorizeReq_7C00 (0x422230): a new 0x7C00 {WORD opcode, DWORD target JID,
// DWORD job ID, DWORD requester JID}.
CMsg* Transaction_SendAuthorizeReq_7C00(WORD wOpcode, DWORD dwTargetJID, DWORD dwJobID,
                                        DWORD dwRequesterJID);

// The pool allocators under the names the other groups use.
inline trs_messenger_job* trs_messenger_job_Alloc()     { return trs_messenger_job::Alloc(); }
inline trs_mentor_job* trs_mentor_job_Alloc()           { return trs_mentor_job::Alloc(); }
inline trs_party_job* trs_party_job_Alloc()             { return trs_party_job::Alloc(); }
inline trs_guild_job* trs_guild_job_Alloc()             { return trs_guild_job::Alloc(); }
inline trs_calluser_job* trs_calluser_job_Alloc()       { return trs_calluser_job::Alloc(); }
