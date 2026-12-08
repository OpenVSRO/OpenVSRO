#pragma once

// ScriptKeywordTable.h: the keyword table of the event action script loader (free functions and the
// global map, sro_client 0x4F2240 / 0x4F2350 / 0xEE7474; no names in the binary, names ours). The
// loader LoadEventActionScript (0x4F3310) fills the table with its 36 keywords and looks the words of the
// script up in it.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LMap, LWString

// 0x00EE7474: keyword -> keyword id.
extern LMap<LWString, int>::Type g_mapScriptKeywords;

// 0x4F2240 (cdecl): adds the keyword pszKeyword with the id nKeywordId; a keyword that is there already keeps
// its id.
void RegisterScriptKeyword(int nKeywordId, const wchar_t* pszKeyword);

// 0x4F2350 (cdecl, second parameter unused): the id of strKeyword, -1 when it is not a keyword.
int LookupScriptKeyword(const LWString& strKeyword);
