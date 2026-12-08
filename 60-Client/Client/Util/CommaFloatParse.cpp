#include "CommaFloatParse.h"

#include <stdlib.h>   // atof
#include <string.h>   // strlen, memcpy

// 0xA76BA0
int FindCharacterFrom(const char* psz, char ch, unsigned int nStart)
{
    unsigned int nPos = nStart;
    if ( nPos >= strlen(psz) )
        return -1;
    while ( psz[nPos] != ch )
    {
        if ( ++nPos >= strlen(psz) )
            return -1;
    }
    return (int)nPos;
}

// 0xA76BF0
char* CopySubstringTerminated(const char* psz, int nStart, size_t nCount, char* pszOut)
{
    int nLength = (int)strlen(psz);
    if ( nStart < 0 )
        nStart = 0;
    int nCopy = (int)nCount;
    if ( nStart + (int)nCount > nLength )
        nCopy = nLength - nStart;
    if ( nCopy > 0 && nLength )
    {
        memcpy(pszOut, &psz[nStart], nCopy);
        pszOut[nCopy] = 0;
        return pszOut;
    }
    pszOut[0] = 0;
    return pszOut;
}

// 0xA76C50
void ParseFloatPair(const char* psz, float* pafOut)
{
    char szValue[100];
    int nComma = FindCharacterFrom(psz, ',', 0);
    if ( nComma >= 0 )
    {
        CopySubstringTerminated(psz, 0, nComma, szValue);
        pafOut[0] = (float)atof(szValue);
        CopySubstringTerminated(psz, nComma + 1, strlen(psz) - nComma - 1, szValue);
        pafOut[1] = (float)atof(szValue);
    }
}

// 0xA76CF0
void ParseFloatTriple(const char* psz, float* pafOut)
{
    char szValue[100];
    int nFirstComma = FindCharacterFrom(psz, ',', 0);
    int nSecondComma = FindCharacterFrom(psz, ',', nFirstComma + 1);
    if ( nFirstComma >= 0 && nSecondComma >= 0 )
    {
        CopySubstringTerminated(psz, 0, nFirstComma, szValue);
        pafOut[0] = (float)atof(szValue);
        CopySubstringTerminated(psz, nFirstComma + 1, nSecondComma - nFirstComma - 1, szValue);
        pafOut[1] = (float)atof(szValue);
        CopySubstringTerminated(psz, nSecondComma + 1, strlen(psz) - nSecondComma - 1, szValue);
        pafOut[2] = (float)atof(szValue);
    }
}
