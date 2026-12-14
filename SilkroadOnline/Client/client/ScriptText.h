#pragma once

// ScriptText.h: the text helpers of the client's script and date readers (free functions,
// sro_client 0x4EDFC0..0x4FAC00, between the loaders' string finds and the file helpers; no names in
// the binary, function names ours).

#include <windows.h>
#include <time.h>

#include "BSLib/PoolStl.h"                  // LWString
#include "gfx/gfxmainframe/StringProcessW.h"

// 0x4EFC00: blanks the "/* ... */" and "// ..." comments of the script text in place (each comment
// end becomes CR LF, the text inside spaces). 0 on a "/*" without its "*/", else 1.
int StripScriptComments(wchar_t* pszText);

// 0x4EFDF0: StripScriptComments for narrow text (a "//" comment on the last line without a CR LF
// after it ends with the text; the original never ends the loop there).
int StripComments(char* pszText);

// 0x4EDFC0 (thiscall on the result's DWORD, returns it): the date packed into one DWORD from bit 0:
// year - 2000 (wYear - 16, 6 bits), month (4), day (5), hour (5), minute (6), second (6).
DWORD PackSystemTimeFields(const SYSTEMTIME* pTime);

// 0x4EFFD0: strDate "Y-M-D" and strTime "h:m:s" (decimal numbers) packed with PackSystemTimeFields
// into *pdwPacked. 0 when a dash / colon or a number is missing.
int ParseDateTimeStrings(DWORD* pdwPacked, const LWString& strDate, const LWString& strTime);

// 0x4FAC00: the quoted date "yyyy/mm/dd hh:mm" at the position of pLine as a local time (daylight
// saving time on) into *ptOut. 1 when every part was read, else 0 (*ptOut untouched); 0 without a line.
int ParseDateTime(CStringProcessW* pLine, __time32_t* ptOut);

// 0x4F0350 (cdecl): reads the whole file strPath and copies the section "##\"strSection\"" of it into
// *pstrOut. The text is searched as CR LF + file, a section starts on the line after the marker line
// CR LF "##\"name\"" CR LF and ends at the next CR LF. FALSE when the file is missing / empty or has no
// such section. Not in the original (fix): the section ends at the next CR LF or at the end of the text.
BOOL LoadNamedFileSection(const LString& strPath, const LWString& strSection, LWString* pstrOut);
