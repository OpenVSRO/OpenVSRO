#pragma once

// CommaFloatParse.h: the "x,y" / "x,y,z" readers of the item option tables (CGlobalEffectManager::
// LoadItemOptionAndTypeNumberTables 0xA9F2E0, LoadItemOptionVariantTable 0xAA0270) and their two
// narrow-string helpers. Free functions at 0xA76BA0..0xA76DC3; no source path, file name ours.

#include <stddef.h>   // size_t

// 0xA76BA0: the index of ch in psz at or after nStart; -1 when there is none.
int FindCharacterFrom(const char* psz, char ch, unsigned int nStart);

// 0xA76BF0: up to nCount characters of psz from nStart (clamped to the string; a negative start
// counts as 0) into pszOut, NUL-terminated; an empty string when the range is empty. Returns pszOut.
char* CopySubstringTerminated(const char* psz, int nStart, size_t nCount, char* pszOut);

// 0xA76C50: "x,y" into pafOut[0..1]; pafOut is left as it is when there is no comma.
void ParseFloatPair(const char* psz, float* pafOut);

// 0xA76CF0: "x,y,z" into pafOut[0..2]; pafOut is left as it is when a comma is missing.
void ParseFloatTriple(const char* psz, float* pafOut);
