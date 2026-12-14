#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector

class CMsgStreamBuffer;

// SInstanceEnterRequest: the body of the question 0x3080 kind 7 (enter a quest instance;
// CNetProcessIn::OnQuestionRequest reads it and only asks UIIT_MSG_QUEST_ENTER_INSTANCE, the fields are
// not used). Constructor 0x88A9D0, Read 0x889CC0, the vector freed by 0x883070. No RTTI; name ours.
// 0x2C bytes.
struct SInstanceEnterRequest
{
    // 0x88A9D0: every field 0 (by04 1), the id list empty.
    SInstanceEnterRequest()
        : dw00(0), by04(1), dw08(0), by0C(0), by0D(0), dw10(0), dw14(0), by18(0)
    {
    }
    // 0x889CC0: the fields, then a WORD count and that many DWORD ids (by18 is not read).
    void Read(CMsgStreamBuffer* pMsg);

    DWORD                   dw00;   // +0x00
    BYTE                    by04;   // +0x04
    DWORD                   dw08;   // +0x08
    BYTE                    by0C;   // +0x0C
    BYTE                    by0D;   // +0x0D
    DWORD                   dw10;   // +0x10
    DWORD                   dw14;   // +0x14
    BYTE                    by18;   // +0x18
    LVector<DWORD>::Type    vecIds; // +0x1C
};

C_ASSERT(sizeof(SInstanceEnterRequest) == (sizeof(void*) == 8 ? 56 : 0x2C));
C_ASSERT(offsetof(SInstanceEnterRequest, dw10)   == 0x10);
C_ASSERT(offsetof(SInstanceEnterRequest, by18)   == 0x18);
C_ASSERT(offsetof(SInstanceEnterRequest, vecIds) == (sizeof(void*) == 8 ? 32 : 0x1C));
