#include "NumberFormat.h"
#include <string.h>   // memset, memmove

// 0xBAA2A0
BOOL FormatUnsignedNumber(DWORD dwValue, char* pszOut, int nRadix, size_t nSize, char nPadMode, char bGrouping)
{
    const DWORD dwRadix = (BYTE)nRadix;
    const int nBufferSize = (BYTE)nSize;
    if (!nBufferSize)
        return FALSE;

    // The digits right-aligned before the terminator; nFirst = the index of the leading digit.
    int nPos = nBufferSize - 1;
    pszOut[nPos] = '\0';
    int nFirst = nBufferSize;
    while (nPos > 0)
    {
        --nPos;
        if (dwValue)
        {
            if (dwValue >= dwRadix)
            {
                pszOut[nPos] = (char)(dwValue % dwRadix + '0');
                dwValue /= dwRadix;
            }
            else
            {
                pszOut[nPos] = (char)(dwValue + '0');
                dwValue = 0;
                nFirst = nPos;
            }
        }
        else if (nPos == nBufferSize - 2)
        {
            pszOut[nPos] = '0';   // the value 0
            nFirst = nBufferSize - 2;
        }
        else
        {
            pszOut[nPos] = ' ';
        }
    }
    if (nBufferSize > 1 && dwValue)
        nFirst = 0;   // too many digits: the buffer holds the low ones

    if (nPadMode == 3 && nFirst > 0)
        memset(pszOut, '0', nFirst);

    if (bGrouping)
    {
        // A ',' three digits left of the units digit and every 4 bytes further left; each insertion
        // shifts the part left of it one byte left.
        int nComma = nBufferSize - 5;
        if (nPadMode == 3)
        {
            for (; nComma >= 0; nComma -= 4)
            {
                if (nComma >= 1)
                    memmove(pszOut, pszOut + 1, nComma);
                pszOut[nComma] = ',';
                --nFirst;
            }
            return TRUE;
        }
        for (; nComma >= nFirst; nComma -= 4, --nFirst)
        {
            if (nComma >= 1)
                memmove(pszOut, pszOut + 1, nComma);
            pszOut[nComma] = ',';
        }
        if (nFirst < 0)
            nFirst = 0;
    }

    if (nPadMode == 0)
    {
        // Left-aligned: move the digits and the terminator to the start.
        if (nFirst < nBufferSize)
            memmove(pszOut, pszOut + nFirst, nBufferSize - nFirst);
    }
    else if (nPadMode == 1)
    {
        // Left-aligned, the rest blank.
        const int nLast = nBufferSize - 1;
        int nLength = 0;
        if (nFirst < nLast)
        {
            nLength = nLast - nFirst;
            memmove(pszOut, pszOut + nFirst, nLength);
        }
        if (nLength < nLast)
            memset(pszOut + nLength, ' ', nLast - nLength);
    }
    return TRUE;
}
