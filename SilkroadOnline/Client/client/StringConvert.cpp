#include "client/StringConvert.h"

// 0x4FC700. As WideToMulti: the second call has room for nLen characters only (the string keeps
// its own terminator).
int MultiToWide(LPCSTR psz, LWString* pstrOut)
{
    int nCount = MultiByteToWideChar(CP_ACP, 0, psz, -1, NULL, 0);
    if (nCount <= 0)
    {
        pstrOut->erase();
        return 0;
    }
    unsigned int nLen = nCount - 1;
    unsigned int nSize = pstrOut->size();
    if (nLen > nSize)
        pstrOut->append(nLen - nSize, 0);
    else
        pstrOut->erase(nLen);
    MultiByteToWideChar(CP_ACP, 0, psz, -1, const_cast<wchar_t*>(pstrOut->c_str()), nLen);
    return nLen;
}

// 0x4FC780
LWString MultiToLWString(LPCSTR psz)
{
    LWString str;
    MultiToWide(psz, &str);
    return str;
}

// 0x4FC7F0
LWString MultiToLWString(const LString& str)
{
    LWString strOut;
    MultiToWide(str.c_str(), &strOut);
    return strOut;
}

// 0x4FC870. The second call converts into the string's buffer with room for nLen bytes, so the
// terminator does not fit (the string keeps its own).
int WideToMulti(LPCWSTR psz, LString* pstrOut)
{
    int nCount = WideCharToMultiByte(CP_ACP, 0, psz, -1, NULL, 0, NULL, NULL);
    if (nCount <= 0)
    {
        pstrOut->erase();
        return 0;
    }
    unsigned int nLen = nCount - 1;
    unsigned int nSize = pstrOut->size();
    if (nLen > nSize)
        pstrOut->append(nLen - nSize, 0);
    else
        pstrOut->erase(nLen);
    WideCharToMultiByte(CP_ACP, 0, psz, -1, const_cast<char*>(pstrOut->c_str()), nLen, NULL, NULL);
    return nLen;
}

// 0x4FC9D0. As WideToMulti, code page 65001.
int WideToUtf8(LPCWSTR psz, LString* pstrOut)
{
    int nCount = WideCharToMultiByte(CP_UTF8, 0, psz, -1, NULL, 0, NULL, NULL);
    if (nCount <= 0)
    {
        pstrOut->erase();
        return 0;
    }
    unsigned int nLen = nCount - 1;
    unsigned int nSize = pstrOut->size();
    if (nLen > nSize)
        pstrOut->append(nLen - nSize, 0);
    else
        pstrOut->erase(nLen);
    WideCharToMultiByte(CP_UTF8, 0, psz, -1, const_cast<char*>(pstrOut->c_str()), nLen, NULL, NULL);
    return nLen;
}

// 0x4FCB20. As MultiToWide, code page 65001.
int Utf8ToWide(LPCSTR psz, LWString* pstrOut)
{
    int nCount = MultiByteToWideChar(CP_UTF8, 0, psz, -1, NULL, 0);
    if (nCount <= 0)
    {
        pstrOut->erase();
        return 0;
    }
    unsigned int nLen = nCount - 1;
    unsigned int nSize = pstrOut->size();
    if (nLen > nSize)
        pstrOut->append(nLen - nSize, 0);
    else
        pstrOut->erase(nLen);
    MultiByteToWideChar(CP_UTF8, 0, psz, -1, const_cast<wchar_t*>(pstrOut->c_str()), nLen);
    return nLen;
}

// 0x4FC8E0
LString WideToLString(LPCWSTR psz)
{
    LString str;
    WideToMulti(psz, &str);
    return str;
}

// 0x4FC950
LString WideToLString(const LWString& str)
{
    LString strOut;
    WideToMulti(str.c_str(), &strOut);
    return strOut;
}

// 0x4FCB90
LWString Utf8ToLWString(LPCSTR psz)
{
    LWString str;
    const int nLen = MultiByteToWideChar(CP_UTF8, 0, psz, -1, NULL, 0) - 1;
    if (nLen <= 0)
        return str;                             // an empty or failed conversion
    str.resize(nLen);
    MultiByteToWideChar(CP_UTF8, 0, psz, -1, &str[0], nLen);
    return str;
}
