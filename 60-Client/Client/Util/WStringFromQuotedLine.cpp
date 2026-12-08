#include "WStringFromQuotedLine.h"

// 0x8C7110. The last character is dropped as the closing quote without a check.
LWString WStringFromQuotedLine(const wchar_t* pszSource)
{
    LWString strText(pszSource);
    if (strText.find(L"\n", 0, 1) != LWString::npos && strText[0] == L'"')
        strText = strText.substr(1, strText.size() - 2);
    return strText;
}
