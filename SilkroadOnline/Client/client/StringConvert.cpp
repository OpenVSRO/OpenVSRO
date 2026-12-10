#include "client/StringConvert.h"

#include <vector>

namespace
{

int WideToString(UINT codePage, LPCWSTR psz, LString* pstrOut)
{
    pstrOut->clear();
    if (!psz)
        return 0;

    int nRequired = WideCharToMultiByte(codePage, 0, psz, -1, NULL, 0, NULL, NULL);
    if (nRequired <= 0)
        return 0;

    std::vector<char> converted((size_t)nRequired);
    if (WideCharToMultiByte(codePage, 0, psz, -1, &converted[0], nRequired, NULL, NULL)
        != nRequired)
        return 0;

    const int nLength = nRequired - 1;
    pstrOut->assign(&converted[0], nLength);
    return nLength;
}

int StringToWide(UINT codePage, LPCSTR psz, LWString* pstrOut)
{
    pstrOut->clear();
    if (!psz)
        return 0;

    int nRequired = MultiByteToWideChar(codePage, 0, psz, -1, NULL, 0);
    if (nRequired <= 0)
        return 0;

    std::vector<wchar_t> converted((size_t)nRequired);
    if (MultiByteToWideChar(codePage, 0, psz, -1, &converted[0], nRequired) != nRequired)
        return 0;

    const int nLength = nRequired - 1;
    pstrOut->assign(&converted[0], nLength);
    return nLength;
}

} // namespace

// 0x4FC700
int MultiToWide(LPCSTR psz, LWString* pstrOut)
{
    return StringToWide(CP_ACP, psz, pstrOut);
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

// 0x4FC870
int WideToMulti(LPCWSTR psz, LString* pstrOut)
{
    return WideToString(CP_ACP, psz, pstrOut);
}

// 0x4FC9D0. As WideToMulti, code page 65001.
int WideToUtf8(LPCWSTR psz, LString* pstrOut)
{
    return WideToString(CP_UTF8, psz, pstrOut);
}

// 0x4FCB20. As MultiToWide, code page 65001.
int Utf8ToWide(LPCSTR psz, LWString* pstrOut)
{
    return StringToWide(CP_UTF8, psz, pstrOut);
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
    StringToWide(CP_UTF8, psz, &str);
    return str;
}
