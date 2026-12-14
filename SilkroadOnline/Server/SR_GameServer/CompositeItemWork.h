#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>

class CMsg;
class CTimedJob;

// CompositeItemWork.h: CCompositeItemWork (vftable 0xB050DC, 7 slots), the base of the works of
// a composite item keeper (CBuffItem, CBuffCharacterStatus, CUsedObjectLimit, ...). m_pJob is
// the timed job (CTJ_CompositeItemKeeper) whose peer (+0x10) carries the messages.

class CCompositeItemWork
{
public:
    // 0x653890 (work in eax; the constructors of the derived works): the vftable, then the
    // body of Reset (slot 3, called directly).
    CCompositeItemWork();
    // 0x650640 (scalar deleting): only the vftable store.
    virtual ~CCompositeItemWork() {}                                        // 0

    // Slot 1: the work starts (CTJ_CompositeItemKeeper::Start); the derived works send their
    // start message.
    virtual void OnStart() = 0;                                              // 1
    // 0x6538A0: m_fValue += fValue.
    virtual void AddValue(float fValue);                                    // 2
    // 0x6538B0: m_fValue 0, m_dw0C 1, m_pJob NULL, m_f04 the default (flt_B45BA8).
    virtual void Reset();                                                   // 3
    // Slot 4: the work ends (CTJ_CompositeItemKeeper::Update once TimeToKeep is reached); the
    // derived works send their end message.
    virtual void OnEnd() = 0;                                                // 4
    // 0x6505E0 / 0x650610 (ret 4; chunk 76 fixed the signatures): slot 6 / 7 of the job
    // (BuildInsertQuery / BuildDeleteQuery, a tail jump); asserted without a job, then FALSE.
    virtual BOOL BuildInsertQuery(std::string* pstrQuery);                  // 5  0x6505E0
    virtual BOOL BuildDeleteQuery(std::string* pstrQuery);                  // 6  0x650610

    // sub_653920 (work in eax, opcode pushed; tail jump): slot 7 of the job's peer.
    CMsg* AllocMsg(WORD wOpcode);
    // sub_653930 (work in eax, message pushed; tail jump): slot 8 of the job's peer.
    void SendMsg(CMsg* pMsg);

    // The use counts of a limited use work (CUsedObjectLimit::vf01 / vf02, CUsedItemLimit::vf07;
    // the class is not declared yet): Data5 of the job's record holds the uses left in its high
    // WORD and the uses at the start in its low WORD.
    // sub_653F70 (work in eax): Data5 >> 16.
    DWORD GetRemainCount();
    // sub_653F90 (work in eax): Data5.
    DWORD GetMaxCount();
    // sub_653F20 (work in eax): one use less (none below 0).
    void UseOnce();

public:
    float       m_f04;      // +04
    float       m_fValue;   // +08
    DWORD       m_dw0C;     // +0C
    CTimedJob*  m_pJob;     // +10
};

C_ASSERT(FIELD_OFFSET(CCompositeItemWork, m_pJob) == (sizeof(void*) == 8 ? 24 : 0x10));
