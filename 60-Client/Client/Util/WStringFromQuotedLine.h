#pragma once

// WStringFromQuotedLine.h: the text-table cleanup of the client (free function, sro_client 0x8C7110;
// no name in the binary, the index name kept). A text-table cell that spans several lines is stored
// quoted (the spreadsheet export); the quotes are dropped from such a text.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString

// 0x8C7110 (__stdcall, returns by value; ecx is not read): pszSource, without its outer quotes when
// it holds a line feed and starts with '"'.
LWString WStringFromQuotedLine(const wchar_t* pszSource);
