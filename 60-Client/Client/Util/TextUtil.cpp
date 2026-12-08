#include "TextUtil.h"
#include <stdlib.h>                  // _itow_s / _i64tow_s
#include <string.h>                  // memcpy / wcscpy_s

// 0x8C1350
void InsertThousandsSeparators(LWString* pText, int nGroupDigits)
{
    int nCount = (int)pText->size();
    if ( nCount <= nGroupDigits || !nGroupDigits )
        return;

    LWString::size_type nPos = 0;
    if ( (*pText)[0] == L'-' )
    {
        ++nPos;
        // BUG(CL-2103): the sign is counted as one more digit instead of one less, so a negative
        // number is grouped from the wrong end and the insert loop can step past the end.
        ++nCount;
    }
    if ( nCount <= nGroupDigits )
        return;

    if ( nCount % nGroupDigits )
    {
        nPos += nCount % nGroupDigits;
        pText->insert(nPos, 1, L',');
        ++nPos;
    }
    nPos += nGroupDigits;
    while ( nPos != pText->size() )
    {
        pText->insert(nPos, 1, L',');
        nPos += nGroupDigits + 1;
    }
}

// 0x8C16B0
void LowercaseMultibyteString(LString* pstrOut, const char* psz)
{
    pstrOut->clear();
    while ( *psz )
    {
        char ch = *psz++;
        if ( ch >= 0 )
        {
            if ( ch >= 'A' && ch <= 'Z' )
                ch += 'a' - 'A';
            pstrOut->append(1, ch);
        }
        else
        {
            pstrOut->append(1, ch);
            pstrOut->append(1, *psz++);     // the trail byte
        }
    }
}

// 0x5D3DF0 (CNIFOpenMarketBalanceWnd.cpp, free): the colour of a gold amount (by its size).
extern DWORD GetGoldAmountColor(__int64 n64Gold);

// 0x8C14F0
LWString WStringReplaceAll(const LWString& strText, const LWString& strFind, const LWString& strReplace)
{
    LWString strResult;
    strResult.assign(strText, 0, LWString::npos);
    LWString::size_type nPos = strResult.find(strFind.c_str(), 0, strFind.size());
    while ( nPos != LWString::npos )
    {
        strResult.erase(nPos, strFind.size());
        strResult.insert(nPos, strReplace, 0, LWString::npos);
        nPos = strResult.find(strFind.c_str(), nPos + strReplace.size(), strFind.size());
    }
    return strResult;
}

// 0x8C15E0
LWString SanitizeQuotesAndSemicolon(const LWString& strText)
{
    LWString strResult;
    strResult.assign(strText, 0, LWString::npos);
    for ( LWString::size_type i = 0; i < strResult.size(); ++i )
    {
        wchar_t ch = strResult[i];
        if ( ch == L'"' || ch == L'\'' || ch == L';' )
            strResult[i] = L' ';
    }
    return strResult;
}

namespace
{
    const wchar_t kszGroupSeparator[] = L",";   // 0xD8C364
    const wchar_t kszMinus[]          = L"-";   // 0xD81EA0

    // 0x8C1930 (pText in EDI): group the decimal digits of *pText with ',' every nGroupDigits from the
    // right; bNegative: the leading '-' is taken off first and put back last.
    void GroupNumberString(LWString* pText, bool bNegative, int nGroupDigits)
    {
        if ( bNegative )
            pText->erase(0, 1);
        int nCount = (int)pText->size();
        if ( nGroupDigits && nCount > nGroupDigits )
        {
            LWString strGrouped;
            const int nHead = nCount % nGroupDigits;
            // A chunk buffer of nGroupDigits characters (operator new == malloc in this CRT).
            wchar_t* pszChunk = static_cast<wchar_t*>(operator new(sizeof(wchar_t) * (nGroupDigits + 1)));
            pszChunk[nHead] = 0;
            memcpy(pszChunk, pText->c_str(), sizeof(wchar_t) * nHead);
            strGrouped.assign(pszChunk, wcslen(pszChunk));
            pText->erase(0, nHead);
            int nLeft = nCount - nHead;
            if ( nHead > 0 )
                strGrouped.append(kszGroupSeparator, 1);
            pszChunk[nGroupDigits] = 0;
            while ( nLeft > 0 )
            {
                memcpy(pszChunk, pText->c_str(), sizeof(wchar_t) * nGroupDigits);
                strGrouped.append(pszChunk, wcslen(pszChunk));
                pText->erase(0, nGroupDigits);
                nLeft -= nGroupDigits;
                if ( nLeft <= 0 )
                    break;
                strGrouped.append(kszGroupSeparator, 1);
            }
            free(pszChunk);
            pText->assign(strGrouped, 0, LWString::npos);
        }
        if ( bNegative )
            *pText = kszMinus + *pText;
    }
}

// 0x8C1B40
LWString FormatInt(int nValue, int nGroupDigits, DWORD* pdwColor)
{
    LWString strText;
    wchar_t szDigits[256];
    _itow_s(nValue, szDigits, 256, 10);
    strText.assign(szDigits, wcslen(szDigits));
    GroupNumberString(&strText, nValue < 0, nGroupDigits);
    if ( pdwColor )
        *pdwColor = GetGoldAmountColor((__int64)nValue);
    return strText;
}

// 0x8C1D50
LWString* FormatInt64Grouped(LWString* pOut, __int64 nValue, int nGroupDigits, DWORD* pdwColor)
{
    pOut->clear();
    wchar_t szDigits[256];
    _i64tow_s(nValue, szDigits, 256, 10);
    pOut->assign(szDigits, wcslen(szDigits));
    GroupNumberString(pOut, nValue < 0, nGroupDigits);
    if ( pdwColor )
        *pdwColor = GetGoldAmountColor(nValue);
    return pOut;
}

// 0x8C1FB0
bool __stdcall WStringLessNoCase(const LWString* pLeft, const LWString* pRight)
{
    const int nLeft = (int)pLeft->size();
    const int nRight = (int)pRight->size();
    const int nCommon = nLeft < nRight ? nLeft : nRight;
    const int nLongest = nLeft < nRight ? nRight : nLeft;

    // Both upper-cased (a..z only) through one buffer of the longer length (operator new == malloc).
    wchar_t* pszBuffer = static_cast<wchar_t*>(operator new(sizeof(wchar_t) * (nLongest + 1)));
    wcscpy_s(pszBuffer, nLongest + 1, pLeft->c_str());
    for ( wchar_t* p = pszBuffer; *p; ++p )
    {
        if ( *p >= L'a' && *p <= L'z' )
            *p -= L'a' - L'A';
    }
    LWString strLeft(pszBuffer, wcslen(pszBuffer));
    wcscpy_s(pszBuffer, nLongest + 1, pRight->c_str());
    for ( wchar_t* p = pszBuffer; *p; ++p )
    {
        if ( *p >= L'a' && *p <= L'z' )
            *p -= L'a' - L'A';
    }
    LWString strRight(pszBuffer, wcslen(pszBuffer));
    free(pszBuffer);

    for ( int i = 0; i < nCommon; ++i )
    {
        if ( strLeft[i] < strRight[i] )
            return true;
        if ( strLeft[i] > strRight[i] )
            return false;
    }
    return nLeft < nRight;
}
