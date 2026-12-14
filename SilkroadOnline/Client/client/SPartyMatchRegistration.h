#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
class CMsgStreamBuffer;

#include "BSLib/PoolStl.h"    // LString

// SPartyMatchRegistration: the body of the party match registration requests 0x7069 (new) / 0x706A
// (edit) CIFPartyMatchRegister::OnRegisterButton builds (constructor 0x73F300, destructor 0x73F2B0;
// written by 0x823C20). No RTTI; name ours. 0x28 bytes.
struct SPartyMatchRegistration
{
    // 0x73F300: an empty title, every field 0.
    SPartyMatchRegistration()
        : dwRegId(0), dwReserved04(0), byPartyMode(0), byPurpose(0), byMinLevel(0), byMaxLevel(0)
    {
    }

    // 0x823C20 (InterfaceNetSender.cpp): the request body: the two DWORDs, the bytes, then the text
    // (zero-terminated, a 16-bit length first).
    void Write(CMsgStreamBuffer& msg) const;

    DWORD   dwRegId;        // +0x00 the registration being edited (0: a new one)
    DWORD   dwReserved04;   // +0x04 always 0
    // +0x08 the party settings: bit 0 experience shared, bit 1 items shared, bit 2 the third setting
    // (SPartyInfo dw00 / dw04 / dw08 == 1).
    BYTE    byPartyMode;
    BYTE    byPurpose;      // +0x09 the purpose radio button (0 hunting, 1 quest, 2 trader, 3 thief)
    BYTE    byMinLevel;     // +0x0A
    BYTE    byMaxLevel;     // +0x0B
    LString strTitle;       // +0x0C the title (narrow)
};

C_ASSERT(sizeof(SPartyMatchRegistration) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(SPartyMatchRegistration, byPartyMode) == 8);
C_ASSERT(offsetof(SPartyMatchRegistration, byMaxLevel)  == 11);
C_ASSERT(offsetof(SPartyMatchRegistration, strTitle)    == (sizeof(void*) == 8 ? 16 : 0x0C));
