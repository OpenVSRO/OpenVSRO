#include "ScriptKeywordTable.h"

#include <wchar.h>

// 0x00EE7474
LMap<LWString, int>::Type g_mapScriptKeywords;

// 0x4F2240
void RegisterScriptKeyword(int nKeywordId, const wchar_t* pszKeyword)
{
    g_mapScriptKeywords.insert(std::make_pair(LWString(pszKeyword, wcslen(pszKeyword)), nKeywordId));
}

// 0x4F2350
int LookupScriptKeyword(const LWString& strKeyword)
{
    LMap<LWString, int>::Type::const_iterator it = g_mapScriptKeywords.find(strKeyword);
    if (it == g_mapScriptKeywords.end())
        return -1;
    return it->second;
}
