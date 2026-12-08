#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>

class CMsg;
class CTimedJob;
struct ITimedJobCommonData;

// CompositeItemWork.h: CCompositeItemWork (vftable 0xB050DC, 7 slots), the base of the works of
// a composite item keeper (CBuffItem, CBuffCharacterStatus, CUsedObjectLimit, ...). m_pJob is
// the timed job (CTJ_CompositeItemKeeper) whose peer (+0x10) carries the messages. Only the
// members of chunk 4 are defined; the other slots come with later chunks.

class CCompositeItemWork
{
public:
    // 0x653890 (work in eax; the constructors of the derived works): the vftable, then the
    // body of Reset (slot 3, called directly).
    CCompositeItemWork();
    // 0x650640 (scalar deleting): only the vftable store.
    virtual ~CCompositeItemWork() {}                                        // 0

    virtual int Slot01() = 0;                                               // 1
    // 0x6538A0: m_fValue += fValue.
    virtual void AddValue(float fValue);                                    // 2
    // 0x6538B0: m_fValue 0, m_dw0C 1, m_pJob NULL, m_f04 the default (flt_B45BA8).
    virtual void Reset();                                                   // 3
    virtual int Slot04() = 0;                                               // 4
    // 0x6505E0 / 0x650610 (ret 4; chunk 76 fixed the signatures): slot 6 / 7 of the job
    // (BuildInsertQuery / BuildDeleteQuery, a tail jump); asserted without a job, then FALSE.
    virtual BOOL BuildInsertQuery(std::string* pstrQuery);                  // 5  0x6505E0
    virtual BOOL BuildDeleteQuery(std::string* pstrQuery);                  // 6  0x650610

    // sub_653920 (work in eax, opcode pushed; tail jump): slot 7 of the job's peer.
    CMsg* AllocMsg(WORD wOpcode);
    // sub_653930 (work in eax, message pushed; tail jump): slot 8 of the job's peer. The
    // binary leaves the peer's return value in eax; the derived works' slots ignore it.
    void SendMsg(CMsg* pMsg);

    // The use counts of a limited use work (CUsedObjectLimit::vf01 / vf02, CUsedItemLimit::vf07;
    // the class is not declared yet): Data5 of the job's record holds the uses left in its high
    // WORD and the uses at the start in its low WORD.
    // sub_653F70 (work in eax): Data5 >> 16.
    DWORD GetRemainCount();
    // sub_653F90 (work in eax): Data5.
    DWORD GetMaxCount();
    // sub_653F20 (work in eax): one use less (none below 0); eax: SetData5's leftover.
    void UseOnce();

public:
    float       m_f04;      // +04
    float       m_fValue;   // +08
    DWORD       m_dw0C;     // +0C
    CTimedJob*  m_pJob;     // +10
};

C_ASSERT(FIELD_OFFSET(CCompositeItemWork, m_pJob) == 0x10);

// ---------------------------------------------------------------------------------------------
// The works CTJ_CompositeItemKeeper::CreateWork (slot 15, chunk 65) creates. Chunk 65 only
// declares them (the constructors and slots come with the chunks named at each one).

// CUsedObjectLimit (vftable 0xB05140, 8 slots, 0x1C bytes; ctor 0x653940 chunk 70): a work
// with a limited number of uses (the counts in the record's Data5, see GetRemainCount). The four
// opcodes are those of the messages of the derived work (0 after Reset).
class CUsedObjectLimit : public CCompositeItemWork
{
public:
    // CUsedObjectLimit::ctor (0x653940, chunk 70): the base, then Reset.
    CUsedObjectLimit();

    // CUsedObjectLimit::vf01 (0x653B40; CUsedItemLimit / CUsedQuestLimit inherit it): a used up
    // period (GetRemainSeconds 0 or less) is renewed (RenewPeriod); with m_dw0C set the message
    // of m_awOpcode[0] {job ID, seconds to TimeToKeep, Data2, BYTE remaining count} is sent
    // (BUG(GS-3392): also when none was allocated). The binary returns the send's leftover with
    // m_dw0C, else the remaining seconds or RenewPeriod's leftover (0 here).
    virtual int Slot01();                                                   // 1
    // CUsedObjectLimit::vf02 (0x653C30): the base's AddValue; a used up period (Data4) is
    // renewed, the job's save statement posted (AQ_BrutalQuery) and, with m_dw0C, the message of
    // m_awOpcode[3] {job ID, Data2} sent (BUG(GS-3392)). Once m_fValue reaches m_f04 it loses
    // m_f04 and, with m_dw0C, an allocated message of m_awOpcode[2] {job ID, seconds to
    // TimeToKeep, Data2, BYTE remaining count} is sent.
    virtual void AddValue(float fValue);                                    // 2
    // CUsedObjectLimit::vf03 (0x653F00, chunk 70): the base's, then the opcodes 0.
    virtual void Reset();                                                   // 3
    // CUsedObjectLimit::vf04 (0x653E80): with m_dw0C set, the message of m_awOpcode[1] {job ID,
    // Data2} (sent also when none was allocated, see BUG(GS-2530)). eax: a leftover (the slot's
    // callers ignore it).
    virtual int Slot04();                                                   // 4
    // Slot 7 (retn 4): the use of the item with the use message; the result code (1 used).
    virtual WORD Use(CMsg* pMsg) = 0;                                       // 7

    // sub_653A10 (work in eax; vf01): the seconds left until Data4 of the job's record
    // (CTimedJob::GetRemainSeconds with time(NULL), taken before the record is read).
    int GetRemainSeconds();
    // sub_653A40 (seconds in eax, work in ecx; vf01 / vf02, chunk 110): a positive value is
    // asserted. Else Data4 of the record moves on by the periods (Data3 seconds each) that have
    // passed plus one (CDateTime + CTimeSpan), the remaining count is refilled to the start
    // count (Data5 = max | max << 16) and the renewal is logged (LogUse 2, the remaining count).
    void RenewPeriod(int nRemainSeconds);                                   // 0x653A40
    // sub_6538D0 (__usercall: work in esi; RenewPeriod, CUsedItemLimit::vf07): the item log 122
    // of the use through the timed job manager (slot 5) when the owner is a player (slot 7),
    // else asserted. The binary returns the log's / the assert's leftover (the callers ignore
    // it). Class fix (chunk 110): a member of CUsedObjectLimit (RenewPeriod calls it).
    void LogUse(BYTE byFrom, BYTE byTo, int nJobID, int nData1, int nData2,
                ITimedJobCommonData* pRecord);                              // 0x6538D0
    // sub_654790 (work in eax; CGObjPC::OnServiceUse2Req, chunk 110): the owner must be a player
    // and Data2 of the record the ID of an item 3-3-3-4 without the bionic bit (asserted, 2
    // without the player or the item; 2 for another type); the player's avatar notice value
    // (+0x21D4) becomes Data2 and the use is logged (LogUse 1, 0xFF). 1. The binary returns ax.
    WORD UseAvatarNotice();                                                 // 0x654790

public:
    WORD    m_awOpcode[4];  // +14
};

C_ASSERT(FIELD_OFFSET(CUsedObjectLimit, m_awOpcode) == 0x14);
C_ASSERT(sizeof(CUsedObjectLimit) == 0x1C);

// CUsedItemLimit (vftable 0xB05164, 8 slots, 0x1C bytes): a limited use item (the item of the
// record's Data2): the opcodes 0x3159 / 0x315B / 0x315A / 0x3161.
class CUsedItemLimit : public CUsedObjectLimit
{
public:
    // CUsedItemLimit::ctor (0x653FA0, __stdcall): the base, then the opcodes.
    CUsedItemLimit();
    // 0x654010 (scalar deleting; the destructor 0x654030: the vftable, then the base).
    virtual ~CUsedItemLimit();                                              // 0
    // CUsedItemLimit::vf07 (0x654080): the item of the record's Data2 (asserted, 2) must be an
    // expendable (TypeID 3-3 without the bionic bit, else 2); a dead player (GetLifeState 2)
    // may only use a resurrection item 3-3-13-6 (else 0x1889). By TID3 / TID4: 13-6
    // UseResurrection (Params 0 / 2 / 1), 3-1 UseResurrectScroll (Params 0 / 1, Descs 2 / 3),
    // 3-3 UseReturnScroll with the message (Params 0 / 1), 1-8 the Hwan item: CheckHwanItem,
    // then, when this is the last use (remaining count - 1 not above 0), the service of kind 5
    // ('UIL1', the item) gets its TimeToKeep set to now and a kind 10 service (0x706874) must
    // exist (logged "pTimedJob has NULL Pointer!" and asserted, 2) and answer its slot 11 (else
    // asserted, 2); the item's cool time starts (when it has one); then UseHwanItem (Params[0]).
    // Other types: 2. A result of 1 is logged (LogUse 1, remaining count - 1). The result.
    virtual WORD Use(CMsg* pMsg);                                           // 7
};

C_ASSERT(sizeof(CUsedItemLimit) == 0x1C);

// CUsedQuestLimit (vftable 0xB05188, 8 slots, 0x1C bytes; chunk 87, UsedItemLimit.cpp; the ctor
// sets m_dw0C to 0).
class CUsedQuestLimit : public CUsedObjectLimit
{
public:
    CUsedQuestLimit();                                                      // 0x6543D0
    virtual ~CUsedQuestLimit();                                             // 0  0x654450 (deleting 0x654430)
    virtual WORD Use(CMsg* pMsg);                                           // 7  0x6544A0: 1
};

C_ASSERT(sizeof(CUsedQuestLimit) == 0x1C);

// CBuffItem (vftable 0xB051AC, 7 slots, 0x14 bytes; ctor 0x6544B0 chunk 67): the base's
// constructor, then the vftable.
class CBuffItem : public CCompositeItemWork
{
public:
    CBuffItem();                                                            // 0x6544B0 (chunk 67)
    virtual ~CBuffItem();                                                   // 0  0x654510 (chunk 67)
    virtual int Slot01();                                                   // 1  0x654580 (chunk 67)
    virtual void AddValue(float fValue);                                    // 2  0x654630 (chunk 67)
    virtual void Reset();                                                   // 3  0x654780 (chunk 67)
    virtual int Slot04();                                                   // 4  0x654710 (chunk 67)
};

C_ASSERT(sizeof(CBuffItem) == 0x14);
