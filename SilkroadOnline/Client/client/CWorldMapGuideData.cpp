#include "client/CWorldMapGuideData.h"

#include <stdlib.h>                                 // _wtol (real CRT, not the j___wtol thunk)

#include "gfx/gfxmainframe/StringProcessW.h"        // CStringProcessW::ReadToken / ReadInt
#include "client/Data/RefShopLookups.h"             // g_GlobalDataManager + the guide finders
#include "client/Data/CCharacterData.h"             // FindCharacterDataByCodeName's record

// Section constants the readers compare against (string pool of sro_client.exe).
static const wchar_t* const kMain = L"main";        // 0xDE0FC0
static const wchar_t* const kSub  = L"sub";         // 0xDE0FB8

// 0x96F900 (stdcall): a "0x" / "0X" token of 3..10 characters whose digits are all hex into *pOut
// (most significant digit first); FALSE (and *pOut untouched) for anything else. The original copies
// the digits into a scratch buffer first.
static BOOL __stdcall TryParseHexadecimal(const LWString* pStr, DWORD* pOut)
{
    const unsigned int nLength = pStr->size();
    if ( nLength > 10 || nLength < 3 )
        return FALSE;
    const wchar_t* psz = pStr->c_str();
    if ( psz[0] != L'0' || (psz[1] != L'x' && psz[1] != L'X') )
        return FALSE;

    DWORD dwValue = 0;
    for ( unsigned int i = 2; i < nLength; ++i )
    {
        const wchar_t ch = psz[i];
        DWORD dwDigit;
        if ( ch >= L'a' && ch <= L'f' )
            dwDigit = ch - L'a' + 10;
        else if ( ch >= L'A' && ch <= L'F' )
            dwDigit = ch - L'A' + 10;
        else if ( ch >= L'0' && ch <= L'9' )
            dwDigit = ch - L'0';
        else
            return FALSE;
        dwValue = dwValue * 16 + dwDigit;
    }
    *pOut = dwValue;
    return TRUE;
}

// 0x971120. Empty body: the three region sub-structs construct themselves (each zeroes its pGuide
// and default-constructs its strings/set/vector; everything else is left uninitialised to match
// the original, which does not zero the operator-new storage -- quirk 1).
CWorldMapGuideData::CWorldMapGuideData()
{
}

// 0x9705E0. Empty body: the members tear down in reverse declaration order, exactly as the
// original's hand-written destroy sequence (m_quest vecNames+strName, m_area strText+strName,
// m_monster vecPairs+setIds+strText+strName). The scalar deleting dtor (0x9711D0, slot 0) does
// the plain free(this) afterwards (operator new == malloc in this CRT).
CWorldMapGuideData::~CWorldMapGuideData()
{
}

// 0x96FD80 (AREA section, loader case 2).
LWString* CWorldMapGuideData::ReadLocalGuide(LWString* pOutKey, CStringProcessW* pLine,
                                             STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    pLine->ReadToken(&strToken, pSeparators, true, false);          // token1 (section name) discarded
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_area.strName = strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_area.strText = strToken;

    pLine->ReadToken(&strToken, pSeparators, true, false);
    if (CWorldMapGuideDataManager* pRecord = g_GlobalDataManager.FindNamedRecordAt1924(strToken))
        m_area.pGuide = pRecord;                                    // stored only on a hit (NULL stays on miss)

    bool bSub = false;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    if (strToken == kMain)
        bSub = false;
    else if (strToken == kSub)
        bSub = true;
    m_area.bSub = (BYTE)bSub;

    m_area.nA = pLine->ReadInt(NULL, true);
    m_area.nB = pLine->ReadInt(NULL, true);
    m_area.nC = pLine->ReadInt(NULL, true);
    m_area.nD = pLine->ReadInt(NULL, true);
    m_area.nE = pLine->ReadInt(NULL, true);

    *pOutKey = m_area.strName;
    return pOutKey;
}

// 0x970640 (MONSTER section, loader case 3).
LWString* CWorldMapGuideData::Parse(LWString* pOutKey, CStringProcessW* pLine,
                                    STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    pLine->ReadToken(&strToken, pSeparators, true, false);          // token1 (section name) discarded
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_monster.strName = strToken;

    pLine->ReadToken(&strToken, pSeparators, true, false);
    if (CWorldMapGuideDataManager* pRecord = g_GlobalDataManager.FindNamedRecordAt1924(strToken))
        m_monster.pGuide = pRecord;

    bool bSub = false;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    if (strToken == kMain)
    {
        m_monster.strText = g_GlobalDataManager.GetNamedRecordText(m_monster.strName);
        bSub = false;
    }
    else if (strToken == kSub)
    {
        CCharacterData* pRef = g_GlobalDataManager.FindCharacterDataByCodeName(m_monster.strName);
        // An unknown name gives 0 (the original reads through the NULL lookup result).
        m_monster.dwObjectParam = pRef ? pRef->GetRecord()->dwExt1C0 : 0;
        bSub = true;
    }
    // else: token neither main nor sub -> bSub=0, strText/dwObjectParam stay as-is (quirk 6).
    m_monster.bSub = (BYTE)bSub;

    m_monster.nA = pLine->ReadInt(NULL, true);
    m_monster.nB = pLine->ReadInt(NULL, true);
    m_monster.nC = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);          // 2 tokens skipped
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_monster.nD = pLine->ReadInt(NULL, true);
    m_monster.nE = pLine->ReadInt(NULL, true);
    m_monster.nF = pLine->ReadInt(NULL, true);
    m_monster.nG = pLine->ReadInt(NULL, true);

    // Hex id list "0xAA,0xBB,..". quirk 4: the first piece that fails TryParseHexadecimal ends the
    // whole list; the tail piece is inserted only if it parses. (The original also builds an unused
    // shadow LSet per call -- dropped here as behaviour-equivalent, quirk 10.)
    pLine->ReadToken(&strToken, pSeparators, true, false);
    {
        LWString strRest = strToken;
        DWORD dwValue = 0;
        size_t nComma;
        while ((nComma = strRest.find(L',')) != LWString::npos)
        {
            LWString strPiece = strRest.substr(0, nComma);
            if (!TryParseHexadecimal(&strPiece, &dwValue))
                break;
            m_monster.setIds.insert(dwValue);
            dwValue = 0;
            strRest = strRest.substr(nComma + 1);
        }
        if (TryParseHexadecimal(&strRest, &dwValue))
            m_monster.setIds.insert(dwValue);
    }

    // Pair list "AxB,CxD,..". quirk 3: pair is NOT re-initialised per piece -- a piece without 'x'
    // pushes the previous pair's values (or stack garbage for the first such piece).
    pLine->ReadToken(&strToken, pSeparators, true, false);
    {
        LWString strRest = strToken;
        SIntPair pair;                                              // quirk 3: deliberately uninitialised
        for (;;)
        {
            size_t nComma = strRest.find(L',');
            bool bLast = (nComma == LWString::npos);
            LWString strPiece = bLast ? strRest : strRest.substr(0, nComma);

            size_t nX = strPiece.find(L'x');
            if (nX != LWString::npos)
            {
                pair.first  = _wtol(strPiece.substr(0, nX).c_str());
                pair.second = _wtol(strPiece.substr(nX + 1).c_str());
            }
            m_monster.vecPairs.push_back(pair);

            if (bLast)
                break;
            strRest = strRest.substr(nComma + 1);
        }
    }

    *pOutKey = m_monster.strName;
    return pOutKey;
}

// 0x970110 (QUEST section, loader case 4).
LWString* CWorldMapGuideData::ReadEventGuide(LWString* pOutKey, CStringProcessW* pLine,
                                             STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    pLine->ReadToken(&strToken, pSeparators, true, false);          // token1 (section name) discarded
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_quest.strName = strToken;

    m_quest.bFlag = pLine->ReadInt(NULL, true);                     // full int (the original kept only the low byte)

    pLine->ReadToken(&strToken, pSeparators, true, false);
    if (CWorldMapGuideDataManager* pRecord = g_GlobalDataManager.FindNamedRecordAt1924(strToken))
        m_quest.pGuide = pRecord;

    pLine->ReadToken(&strToken, pSeparators, true, false);          // 2 tokens skipped
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_quest.nA = pLine->ReadInt(NULL, true);
    m_quest.nB = pLine->ReadInt(NULL, true);
    m_quest.nC = pLine->ReadInt(NULL, true);
    m_quest.nD = pLine->ReadInt(NULL, true);

    // Comma-split name list "a,b,c" -> one element per piece (the tail piece included).
    pLine->ReadToken(&strToken, pSeparators, true, false);
    LWString strRest = strToken;
    size_t nComma;
    while ((nComma = strRest.find(L',')) != LWString::npos)
    {
        m_quest.vecNames.push_back(strRest.substr(0, nComma));
        strRest = strRest.substr(nComma + 1);
    }
    m_quest.vecNames.push_back(strRest);

    *pOutKey = m_quest.strName;
    return pOutKey;
}
