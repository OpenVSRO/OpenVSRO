#include "client/Data/CShopItemStockPeriod.h"

#include <string.h>                 // memset

#include "gfx/gfxmainframe/StringProcessW.h"
#include "BSLib/PoolStl.h"          // LWString
#include "client/Data/RefShopLookups.h"

// Parses one "year-month-day hour:min:sec" token into outTm. Every field is read and every
// separator is skipped unconditionally (no short-circuit), matching the original. outTm is only
// written when all five separators were found.
static void ParseStockDate(const LWString& strToken, struct tm& outTm)
{
    CStringProcessW sp;
    sp.Attach(const_cast<wchar_t*>(strToken.c_str()));

    struct tm t;
    memset(&t, 0, sizeof(t));

    // quirk: the year is stored as the full year and the month as 1..12 (no -1900 / -1 shift).
    t.tm_year = sp.ReadInt(NULL, true);
    int nOk = sp.SkipTo(L'-', true) ? 1 : 0;
    t.tm_mon = sp.ReadInt(NULL, true);
    nOk &= sp.SkipTo(L'-', true) ? 1 : 0;
    t.tm_mday = sp.ReadInt(NULL, true);
    nOk &= sp.SkipTo(L' ', true) ? 1 : 0;
    t.tm_hour = sp.ReadInt(NULL, true);
    nOk &= sp.SkipTo(L':', true) ? 1 : 0;
    t.tm_min = sp.ReadInt(NULL, true);
    nOk &= sp.SkipTo(L':', true) ? 1 : 0;
    t.tm_sec = sp.ReadInt(NULL, true);

    // quirk: on a malformed date outTm is left untouched (the ctor never initialised it, so it
    // stays uninitialised); _mktime32 normalises t in place but its return value is discarded.
    if (nOk == 1)
    {
        _mktime32(&t);
        outTm = t;
    }
}

// 0x9869A0: vftable only; both tm blocks stay uninitialised until a date parses.
CShopItemStockPeriod::CShopItemStockPeriod()
{
}

// 0x9869B0
CShopItemStockPeriod::~CShopItemStockPeriod()
{
}

// 0x9869C0
SShopItemStockPeriod* CShopItemStockPeriod::GetData()
{
    return &m_Data;
}

// 0x9869F0
int CShopItemStockPeriod::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nID = pLine->ReadInt(NULL, true);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // Not in the original (fix): the original dereferenced the lookup without a null check; an
    // unknown name gives 0.
    CRefShopGroupData* pGroup = g_GlobalDataManager.FindShopGroupByName(strToken);
    m_Data.wGroupID = pGroup ? pGroup->GetData()->wGroupID : 0;

    pLine->ReadToken(&strToken, pSeparators, true, false);
    // Not in the original (fix): the original dereferenced the lookup without a null check; an
    // unknown name gives 0.
    CRefPackageItemData* pPackage = g_GlobalDataManager.FindPackageByName(strToken);
    m_Data.nPackageID = pPackage ? pPackage->GetData()->nID : 0;

    pLine->ReadToken(&strToken, pSeparators, true, false);
    ParseStockDate(strToken, m_Data.tmBegin);

    pLine->ReadToken(&strToken, pSeparators, true, false);
    ParseStockDate(strToken, m_Data.tmEnd);

    return m_Data.nPackageID;
}
