#pragma once

// SMentorJoinRequest.h: a training-camp join request as the handler of 0x747E
// (CNetProcessSecond::OnMentorMatchJoinRequest, 0x890FA0) reads it and hands it, by address, to a
// CIFMessageBox of type MSGBOX_PARTYMATCH_JOIN (14) as its parameter (CIFMessageBox::SetupMessageBox keeps
// the two request ids and shows the level and the race). Constructor 0x88F1B0 (the leading record part
// 0x88F110), reader 0x88F4D0. No RTTI; names ours. 0x34 bytes.

#include <windows.h>                // C_ASSERT, DWORD, BYTE
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LString

class CMsgStreamBuffer;

struct SMentorJoinRequest
{
    // 0x88F1B0
    SMentorJoinRequest()
        : dwValue00(0)
        , dwValue04(0)
        , byLevel(0)
        , byMaxLevel(0)
        , dwRefObjId(0)
        , dwRequestParam1(0)
        , dwRequestParam2(0)
    {
    }

    // 0x88F4D0: the applicant record (the two request ids are read before it).
    void Read(CMsgStreamBuffer* pMsg);

    DWORD   dwValue00;          // +00
    DWORD   dwValue04;          // +04
    BYTE    byLevel;            // +08 shown as "%d(%d)" with byMaxLevel
    BYTE    byMaxLevel;         // +09
    BYTE    abyReserved0A[2];   // +0A
    DWORD   dwRefObjId;         // +0C the applicant's character record (its country: the race text)
    LString strName;            // +10 the applicant's name (narrow; the box shows it converted)
    DWORD   dwRequestParam1;    // +2C kept in CIFMessageBox::m_dwRequestParam1 (the answer 0x347F)
    DWORD   dwRequestParam2;    // +30 kept in CIFMessageBox::m_dwRequestParam2
};

C_ASSERT(offsetof(SMentorJoinRequest, byLevel)         == 8);
C_ASSERT(offsetof(SMentorJoinRequest, dwRefObjId)      == 12);
C_ASSERT(offsetof(SMentorJoinRequest, strName)         == 16);
C_ASSERT(offsetof(SMentorJoinRequest, dwRequestParam1) == (sizeof(void*) == 8 ? 48 : 0x2C));
C_ASSERT(offsetof(SMentorJoinRequest, dwRequestParam2) == (sizeof(void*) == 8 ? 52 : 0x30));
C_ASSERT(sizeof(SMentorJoinRequest) == (sizeof(void*) == 8 ? 56 : 0x34));
