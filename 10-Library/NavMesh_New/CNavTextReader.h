#pragma once

// CNavTextReader.h: the BSLib text-reader calls of the navigation data loaders (RegionManagerBody /
// MapLoader). SR_GameServer links the server copy of StringChecker/StringCheck (default-constructed
// line reader, ReadInt() / ReadToken(std::string*, separators) / StringSeparators_Add); the game
// client links the client copy (sro_client 0x4112E0 reader ctor with the two line options,
// 0x4013B0 ReadInt(pbValid, bSkipBlanks), 0x4018D0 ReadToken(LString*, separators, bSkipBlanks,
// bTerminate), 0x401070 STRING_SEPARATORS::Add). These wrappers call the matching form with the
// arguments that reproduce the server behaviour, so the loader bodies are the same in both builds.

#include <string>
#include "StringChecker/StringCheck.h"

// The line reader of the loaders; both line options start FALSE (the loaders set them).
class CNavTextReader : public CStringLineReader
{
public:
#ifdef SRO_CLIENT
    CNavTextReader() : CStringLineReader(FALSE, FALSE) {}
#else
    CNavTextReader() {}
#endif
};

// Adds ch as a separator that ends a token without belonging to it.
inline bool NavSeparators_Add(STRING_SEPARATORS* pSeparators, char ch)
{
#ifdef SRO_CLIENT
    return pSeparators->Add(ch, 0);
#else
    return StringSeparators_Add(pSeparators, ch);
#endif
}

// A decimal or 0x hexadecimal number after the blanks; 0 when none follows.
inline int NavLine_ReadInt(CStringProcess* pLine)
{
#ifdef SRO_CLIENT
    return pLine->ReadInt(NULL, true);
#else
    return pLine->ReadInt();
#endif
}

// The characters up to a separator (or the end) into *pstrToken (no terminator written). The client
// skips the leading blanks first -- every one of its 67 loader calls of 0x4018D0 passes (1, 0) -- which
// also steps over the tab the previous token stopped at.
inline BOOL NavLine_ReadToken(CStringProcess* pLine, std::string* pstrToken,
                              STRING_SEPARATORS* pSeparators)
{
#ifdef SRO_CLIENT
    LString strToken;
    BOOL bResult = pLine->ReadToken(&strToken, pSeparators, true, false);
    pstrToken->assign(strToken.c_str(), strToken.size());
    return bResult;
#else
    return pLine->ReadToken(pstrToken, pSeparators);
#endif
}
