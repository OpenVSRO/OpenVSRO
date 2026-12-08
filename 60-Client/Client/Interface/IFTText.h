#pragma once

// IFTText.h: the .ift text helpers of the interface tool library (InterfaceToolLib\IFTVariable.cpp):
// the line reader with its #ifdef / #else / #endif preprocessor, the string escaping of STRING values
// and the type name table. Free functions (no class in the original).

#include <windows.h>

#include "BSLib/PoolStl.h"              // LString, LVector
#include "SIFTDefState.h"

class IFileManager;
struct Vector2;
class Vector4;

// Preprocessor directive kinds (ClassifyDirective). Names after the original assert "EN_IFDEF".
enum EIFTDirective
{
    EN_NONE  = 0,
    EN_IFDEF = 1,
    EN_ELSE  = 2,
    EN_ENDIF = 3,
};

// 0x110D62C: the open #ifdef blocks, innermost last.
extern LVector<SIFTDefState>::Type g_sDefState;

// 0xED0A00: the .ift type names, indexed by EIFTVarType ("INTEGER" .. "STRING").
extern const char* g_aszIFTTypeName[7];

// 0xB350D0: skip tabs and spaces.
const char* SkipBlanks(const char* psz);
// 0xB350F0: the preprocessor directive that starts psz (after blanks); *ppszArg points just past the
// directive word. EN_NONE for an ordinary line.
int ClassifyDirective(const char* psz, const char** ppszArg);
// 0xB35170: read one raw line (through the file manager when non-NULL) into pszLine without its line
// break. 0 at end of file with nothing read.
BOOL ReadRawLine(IFileManager* pFileManager, HANDLE hFile, char* pszLine);
// 0xB35230: the EIFTVarType of a type name; -1 for NULL or an unknown name.
int FindInterfaceTypeByName(const char* pszName);
// 0xB35290: pPoint lies inside the rectangle {x, y, width, height} (right / bottom edges excluded).
BOOL IsPointInRect(const Vector4* pRect, const Vector2* pPoint);
// 0xB36600: the text of psz up to the first tab, space or end, into *pOut.
void ReadWord(const char* psz, LString* pOut);
// 0xB36630: resolve the backslash escapes of *pStr in place.
void UnescapeString(LString* pStr);
// 0xB36D60: escape tab, line feed, carriage return, quote and backslash of *pStr in place.
void EscapeString(LString* pStr);
// 0xB37610: every open #ifdef block is in its active branch.
BOOL AreAllDefinesActive();
// 0xB37A30: read one line and run the preprocessor on it; a directive line or a line of an inactive
// branch comes back empty. *pnDirective receives the line's directive. 0 at end of file.
BOOL ReadPreprocessedLine(IFileManager* pFileManager, HANDLE hFile, char* pszLine, int* pnDirective);
// 0xB37C40: ReadPreprocessedLine without the directive result.
BOOL ReadLine(IFileManager* pFileManager, HANDLE hFile, char* pszLine);
// Write pszText (through the file manager when non-NULL). Inlined at every write of the original
// .ift serialisers (CIFTDocument / CIFTSection / CIFTControl).
BOOL WriteText(IFileManager* pFileManager, HANDLE hFile, const char* pszText);
