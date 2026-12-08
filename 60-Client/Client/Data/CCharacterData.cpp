#include "CCharacterData.h"

#include "gfxmainframe/String/StringProcessW.h"    // CStringProcessW, STRING_SEPARATORS_W

// 0x971AC0 (folded into the CCharacterData ctor): the SObjectDefinition base constructs itself,
// then every extension field is zeroed.
SCharacterRecord::SCharacterRecord()
    : dwExt1C0(0)
    , dwExt1C4(0)
    , dwExt1C8(0)
    , dwExt1CC(0)
    , byExt1D0(0)
    , byPad1D1(0)
    , wTypeExt1D2(0)
    , byExt1D4(0)
    , byExt1D5(0)
    , byExt1D6(0)
    , byPad1D7(0)
    , wExt1D8(0)
    , wPad1DA(0)
    , byExt260(0)
    , byQuestMob(0)
{
    for (int i = 0; i < 13; ++i)
        adwStat1DC[i] = 0;
    for (int i = 0; i < 10; ++i)
    {
        adwItemList[i] = 0;
        adwExt238[i] = 0;
        adwExt264[i] = 0;
    }
    byPad261[0] = byPad261[1] = byPad261[2] = 0;
    byPad28D[0] = byPad28D[1] = byPad28D[2] = 0;
}

// 0x971C20
CCharacterData::CCharacterData()
{
}

// 0x971200 (dtor body); vslot-0 deleting dtor 0x971250 runs this then free(this) when flagged.
CCharacterData::~CCharacterData()
{
}

// 0x971450
DWORD CCharacterData::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    m_record.ParseObjectDefinition(pLine, pSeparators);         // 0x972910 shared

    m_record.dwExt1C0 = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwExt1C4 = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwExt1C8 = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwExt1CC = (DWORD)pLine->ReadInt(NULL, true);
    m_record.byExt1D0 = (BYTE)pLine->ReadInt(NULL, true);

    // Packed word rec+0x1D2: bit0/bit1 stay 0 (preserved from the ctor); read order A, C, D, B.
    WORD a = (WORD)(pLine->ReadInt(NULL, true) & 7);
    WORD c = (WORD)(pLine->ReadInt(NULL, true) & 3);
    WORD d = (WORD)(pLine->ReadInt(NULL, true) & 0xF);
    WORD b = (WORD)pLine->ReadInt(NULL, true);
    m_record.wTypeExt1D2 = (WORD)((a << 2) | (c << 5) | (d << 7) | (b << 11));

    m_record.byExt1D4 = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byExt1D5 = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byExt1D6 = (BYTE)pLine->ReadInt(NULL, true);
    m_record.wExt1D8 = (WORD)pLine->ReadInt(NULL, true);

    for (int i = 0; i < 13; ++i)
        m_record.adwStat1DC[i] = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 10; ++i)
        m_record.adwItemList[i] = (DWORD)pLine->ReadInt(NULL, true);
    // adwExt238 is not read by Parse (zeroed by the ctor).
    m_record.byExt260 = (BYTE)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 10; ++i)
        m_record.adwExt264[i] = (DWORD)pLine->ReadInt(NULL, true);

    // Quest-mob flag: CodeName starts with L"MOB_QT_" (first 7 wide chars, case sensitive).
    m_record.byQuestMob = (m_record.strCodeName.compare(0, 7, L"MOB_QT_") == 0) ? 1 : 0;

    // _EU_ country override (quirk 2): byCountry/byCountryCopy share a column; Parse sets the copy
    // to 1 only for _EU_ names when byCountry == 3.
    if (m_record.byCountry == 3 && m_record.strCodeName.find(L"_EU_", 0, 4) != LWString::npos)
        m_record.byCountryCopy = 1;

    return m_record.dwID;       // leftover; the caller ignores it
}
