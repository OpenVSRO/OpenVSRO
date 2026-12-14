#include "sDataStream.h"

#include <string.h>     // strlen

// 0x82E220 (cdecl). The first step (StringFindFirstNotOfSpace 0x82D6D0, an inlined library helper)
// skips the spaces at nPos.
int sDataStream_ExtractToken(const LString& strData, int nPos, const char* pszPrefix,
                             const char* pszDelim, LString& strOut)
{
    unsigned int nStart = (unsigned int)nPos;
    if ( nStart < strData.size() )
    {
        while ( strData.c_str()[nStart] == ' ' )
            ++nStart;
    }
    if ( strData.size() < nStart )
        return -1;

    unsigned int nPrefix = 0;
    if ( pszPrefix )
    {
        // The original searches for the prefix but never uses the position it finds.
        strData.find(pszPrefix, nStart, strlen(pszPrefix));
        nPrefix = lstrlenA(pszPrefix);
    }

    LString::size_type nDelim = strData.find(pszDelim, nStart + nPrefix, strlen(pszDelim));
    if ( nDelim == LString::npos )
        return -1;

    strOut = strData.substr(nStart + nPrefix, nDelim - nPrefix - nStart);
    return (int)nDelim + lstrlenA(pszDelim);
}

// 0x82D710 (cdecl; an identical twin at 0x82FC00). Right-aligned big-endian pack of up to four
// characters: "BCS1" -> 'BCS1'.
DWORD sDataStream_PackFourCC(const LString& strText)
{
    BYTE abPacked[4] = { 0, 0, 0, 0 };
    // An empty tag or one longer than four characters packs to 0, an unknown tag (the original has
    // no length check and writes in front of the buffer).
    if ( strText.empty() || strText.size() > 4 )
        return 0;
    const unsigned int nOffset = 4 - strText.size();
    for ( unsigned int i = 0; i < strText.size(); ++i )
        abPacked[nOffset + i] = (BYTE)strText[i];
    return (DWORD)abPacked[0] << 24 | (DWORD)abPacked[1] << 16 | (DWORD)abPacked[2] << 8 | abPacked[3];
}

// Rewrite helper (the original inlines it into every Parse): the next token up to pszDelim, FALSE
// when there is none.
BOOL sDataStream_NextToken(const LString& strData, int* pnPos, const char* pszDelim, LString& strToken)
{
    *pnPos = sDataStream_ExtractToken(strData, *pnPos, NULL, pszDelim, strToken);
    return *pnPos != -1;
}

// 0x82D860 (vftable-adjacent, thiscall). The original compares the whole token against "A" then "P";
// an equal-length one-character compare, i.e. strText == "A" / == "P".
void sDataStream::SetTagFromText(const LString& strText)
{
    if ( strText == "A" )
        m_nTarget = TARGET_A;
    else if ( strText == "P" )
        m_nTarget = TARGET_P;
    // else: leave m_nTarget unchanged (the client has no assert here).
}
