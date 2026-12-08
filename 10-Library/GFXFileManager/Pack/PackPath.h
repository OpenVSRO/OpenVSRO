#pragma once

#include <windows.h>

#include "GFXFileManager/SFindPattern.h"

// PackPath.h: path and pattern helpers of the pack manager (cdecl free functions at the end of the
// application code, 0x1001268D..0x100128E5).

// 0x1001268D: pszPattern split into pOut (whole name, name / extension at the last '.' within the
// last 4 characters and after the last '\\', the "*.ext" / "name.*" flags).
void ParseFindPattern(const char* pszPattern, SFindPattern* pOut);
// 0x100127AD: 0 when the two names match (wildcard flags of either side, else _stricmp of name and
// extension), else -1 when the whole names differ (0 when they are equal ignoring case).
int MatchFindPattern(const SFindPattern* pA, const SFindPattern* pB);
// 0x10012821: _splitpath of pszFull; pszDir (when not NULL) = drive + directory, pszFile (when not
// NULL) = name + extension. Returns true.
bool SplitFullPath(const char* pszFull, char* pszDir, char* pszFile);
// 0x100128B5: copies the next '\\'-separated token of *ppszPath into pszToken and moves *ppszPath
// past the separator; a token ending in ':' keeps its backslash ("Z:\"). Returns true.
bool NextPathToken(const char** ppszPath, char* pszToken);
// 0x100128E5: returns true.
bool AlwaysTrue();
