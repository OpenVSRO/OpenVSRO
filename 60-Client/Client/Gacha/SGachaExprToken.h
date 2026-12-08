#pragma once

#include <windows.h>
#include <stddef.h>       // offsetof
#include "BSLib/PoolStl.h"   // LString

// SGachaExprToken (no RTTI, no constructor; name ours): one term of a free-gacha expression ("<D:12>", "<M:a,b,c>",
// "<O:n>", "<V:n>" inside the "[BIIV]" text of gacha item set row), 0x10 bytes from operator new. 0x82FF90 fills it
// from the term text: byKind 1, byOp the letter, and by the letter the value(s).
struct SGachaExprToken
{
    // 0x82FF90 (__thiscall, retn 4): fill this token from the term text pstrTerm: byKind 1, byOp the first letter,
    // then by the letter the number(s) after the ":" ('D' / 'O' / 'V': the whole rest; 'M': three comma-separated
    // parts, the first as a four-character code, the second as a byte, the third as a number).
    void Parse(const LString* pstrTerm);

    BYTE     byKind;      // +0x00 always 1 once parsed
    BYTE     byOp;        // +0x01 the term letter: 'D', 'M', 'O' or 'V'
    BYTE     byArg2;      // +0x02 'M': the second number of the term (low byte)
    BYTE     byPad03;     // +0x03
    DWORD    dwCode;      // +0x04 'M': the code of the first part of the term
    __int64  llValue;     // +0x08 the number of a 'D', 'O' or 'V' term, the last number of an 'M' term
};
C_ASSERT(sizeof(SGachaExprToken) == 0x10);
C_ASSERT(offsetof(SGachaExprToken, byOp)    == 0x01);
C_ASSERT(offsetof(SGachaExprToken, dwCode)  == 0x04);
C_ASSERT(offsetof(SGachaExprToken, llValue) == 0x08);
