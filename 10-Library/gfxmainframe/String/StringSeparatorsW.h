#pragma once

// StringSeparatorsW.h: STRING_SEPARATORS_W, the separator set of CStringProcessW::ReadToken
// (StringProcessW.h): the wide-character twin of the shared STRING_SEPARATORS (BSLib/Util/
// StringCheck.h). No RTTI, no name in the binary: struct and member names are ours. Every caller
// builds one on the stack; the methods are inline (header COMDATs at 0x4E8CA0..0x4E9260 next to
// the inline CStringProcessW members).

#include <windows.h>

// STRING_SEPARATORS_W (0x134 bytes).
struct STRING_SEPARATORS_W
{
    // 0x4E8CA0: an empty set.
    STRING_SEPARATORS_W()
    {
        nCount = 0;
        chLast = 0;
    }

    // 0x4E8CC0: TRUE (and chLast = ch) when ch is in the set.
    bool Find(wchar_t ch)
    {
        int i = 0;
        if (nCount <= 0)
            return false;
        for (const wchar_t* p = szChar; *p != ch; ++p)
        {
            if (++i >= nCount)
                return false;
        }
        chLast = ch;
        return true;
    }

    // 0x4E9200: adds ch with its flag (0: ends a token; otherwise it ends the token and belongs
    // to it). FALSE when the set is full (100) or already holds ch (then only chLast = ch).
    bool Add(wchar_t ch, BYTE byIncludeFlag)
    {
        if (nCount >= 100)
            return false;
        if (Find(ch))
            return false;
        szChar[nCount] = ch;
        byInclude[nCount++] = byIncludeFlag;
        return true;
    }

    // 0x4E9260: Add(ch, 0); returns the set (callers chain it).
    STRING_SEPARATORS_W& AddSeparator(wchar_t ch)
    {
        Add(ch, 0);
        return *this;
    }

    wchar_t     chLast;             // +000 the separator ReadToken stopped at
    wchar_t     szChar[100];        // +002
    BYTE        byInclude[100];     // +0CA nonzero: the separator ends the token and belongs to it
    int         nCount;             // +130
};

C_ASSERT(FIELD_OFFSET(STRING_SEPARATORS_W, byInclude) == 0xCA);
C_ASSERT(FIELD_OFFSET(STRING_SEPARATORS_W, nCount) == 0x130);
C_ASSERT(sizeof(STRING_SEPARATORS_W) == 0x134);
