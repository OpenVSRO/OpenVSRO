#include "SGachaExprToken.h"
#include <stdlib.h>               // _atoi64, atol

namespace
{
    // The separator between the letter and the value(s) of a term, and between the three parts of an 'M' term.
    const char kValueSeparator[] = ":";     // 0x00DD28A0
    const char kPartSeparator[]  = ",";     // 0x00DD2890

    // 0x82FC00 (index ConvertTextToFourCC2): the four-character code of a text, big-endian: the characters
    // are right-aligned in four bytes (shorter texts are padded with zero bytes in front). A text of
    // more than four characters gives 0 (the original writes in front of the four-byte buffer).
    DWORD ConvertTextToFourCC(const LString& strText)
    {
        BYTE abyCode[4] = { 0, 0, 0, 0 };
        const size_t nLength = strText.size();
        if (nLength > 4)
            return 0;
        for (size_t i = 0; i < nLength; ++i)
            abyCode[4 - nLength + i] = (BYTE)strText[i];
        return ((DWORD)abyCode[0] << 24) | ((DWORD)abyCode[1] << 16) | ((DWORD)abyCode[2] << 8) | abyCode[3];
    }
}

// 0x82FF90
void SGachaExprToken::Parse(const LString* pstrTerm)
{
    byKind = 1;
    byOp = (BYTE)pstrTerm->substr(0, 1)[0];

    // The value(s) start after the first ":" (at or after index 1).
    const size_t nValue = pstrTerm->find(kValueSeparator, 1, 1) + 1;

    switch (byOp)
    {
    case 'D':
    case 'O':
    case 'V':
        llValue = _atoi64(pstrTerm->substr(nValue).c_str());
        break;
    case 'M':
    {
        // "<code>,<byte>,<number>": each part ends at the next ",".
        const size_t nPart2 = pstrTerm->find(kPartSeparator, nValue);
        dwCode = ConvertTextToFourCC(pstrTerm->substr(nValue, nPart2 - nValue));

        const size_t nSecond = nPart2 + 1;
        const size_t nPart3 = pstrTerm->find(kPartSeparator, nSecond);
        byArg2 = (BYTE)atol(pstrTerm->substr(nSecond, nPart3 - nSecond).c_str());

        const size_t nThird = nPart3 + 1;
        const size_t nEnd = pstrTerm->find(kPartSeparator, nThird);
        llValue = _atoi64(pstrTerm->substr(nThird, nEnd - nThird).c_str());
        break;
    }
    default:
        break;
    }
}
