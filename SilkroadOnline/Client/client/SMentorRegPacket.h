#pragma once

// SMentorRegPacket.h: the mentor-match registration as the register / modify answers (0xB47A / 0xB47B)
// read it and the registration message box (CIFMentorMatch::OnMessageBoxResult) builds it for the
// register / modify requests (0x747A / 0x747B, written by 0x823CC0). The handlers keep it on their
// stack and hand it to CMentorRegDataMgr::SetRegistration. Constructor 0x76F300, destructor 0x76E2F0
// (the narrow string). No RTTI; names ours. 0x28 bytes.

#include <windows.h>                // C_ASSERT, DWORD, BYTE
#include <stddef.h>                 // offsetof

class CMsgStreamBuffer;

#include "BSLib/PoolStl.h"          // LString

struct SMentorRegPacket
{
    // 0x76F300
    SMentorRegPacket()
        : dwRegId(0)
        , dwCampId(0)
        , byRecruitKind(0)
    {
    }

    // 0x823CC0 (InterfaceNetSender.cpp): the request body: the two DWORDs, the bytes, then the text
    // (zero-terminated, a 16-bit length first).
    void Write(CMsgStreamBuffer& msg) const;

    DWORD   dwRegId;            // +00 the registration id
    DWORD   dwCampId;           // +04 the training camp
    BYTE    byRecruitKind;      // +08 SMentorRegEntry::RECRUIT_*
    BYTE    abyReserved09[3];   // +09
    LString strMessage;         // +0C the registration text (narrow)
};

C_ASSERT(offsetof(SMentorRegPacket, byRecruitKind) == 0x08);
C_ASSERT(offsetof(SMentorRegPacket, strMessage) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(sizeof(SMentorRegPacket) == (sizeof(void*) == 8 ? 48 : 0x28));
