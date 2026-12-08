#include "ConsoleHexString.h"

namespace
{
    const size_t MAX_HEX_DIGITS = 8;
    const size_t HEX_PREFIX_CHARS = 2;   // "0x"

    // The value of one hex digit, or -1.
    int HexDigitValue(int nChar)
    {
        if ( nChar >= 'a' && nChar <= 'f' )
            return nChar - 'a' + 10;
        if ( nChar >= 'A' && nChar <= 'F' )
            return nChar - 'A' + 10;
        if ( nChar >= '0' && nChar <= '9' )
            return nChar - '0';
        return -1;
    }
}

// 0x53B830. The original works on a heap copy of the digits (freed on both exits).
BOOL ParsePrefixedWideHexString(LWString* pstrHex, DWORD* pdwValue)
{
    const size_t nLength = pstrHex->size();
    if ( nLength > HEX_PREFIX_CHARS + MAX_HEX_DIGITS || nLength == 0 )
        return FALSE;
    if ( nLength < HEX_PREFIX_CHARS + 1 )
        return FALSE;
    const wchar_t* pszText = pstrHex->c_str();
    if ( pszText[0] != L'0' )
        return FALSE;
    if ( pszText[1] != L'x' && pszText[1] != L'X' )
        return FALSE;

    const int nDigits = (int)(nLength - HEX_PREFIX_CHARS);
    const wchar_t* pszDigits = pszText + HEX_PREFIX_CHARS;
    DWORD dwValue = 0;
    for ( int i = 0; i < nDigits; ++i )
    {
        const int nDigit = HexDigitValue(pszDigits[i]);
        if ( nDigit < 0 )
            return FALSE;
        DWORD dwWeight = 1;
        for ( int nPower = nDigits - 1 - i; nPower > 0; --nPower )
            dwWeight *= 16;
        dwValue += dwWeight * nDigit;
    }
    *pdwValue = dwValue;
    return TRUE;
}

// 0x53B9B0
BOOL ParseHexString(const LString& strHex, DWORD* pdwValue)
{
    const size_t nLength = strHex.size();
    if ( nLength > MAX_HEX_DIGITS )
        return FALSE;
    DWORD dwValue = 0;
    DWORD dwWeight = 1;
    for ( int i = (int)nLength - 1; i >= 0; --i )
    {
        const int nDigit = HexDigitValue((unsigned char)strHex.c_str()[i]);
        if ( nDigit < 0 )
            return FALSE;
        dwValue += dwWeight * nDigit;
        dwWeight *= 16;
    }
    *pdwValue = dwValue;
    return TRUE;
}
