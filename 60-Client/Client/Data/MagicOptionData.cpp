#include "MagicOptionData.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "RefDataString.h"

// 0x97B380
CMagicOptionData::CMagicOptionData()
{
}

// 0x97B0A0
CMagicOptionData::~CMagicOptionData()
{
}

// 0x97B3D0
SMagicOptionRecord* CMagicOptionData::GetData()
{
    return &m_Data;
}

// 0x97B0B0
int CMagicOptionData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    m_Data.nID = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strMOptName128, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strAttrType, strToken.c_str(), REFDATA_FOLDER_NONE);
    m_Data.nMLevel = pLine->ReadInt(NULL, true);
    m_Data.fProb = pLine->ReadFloat(NULL, true);
    m_Data.nWeight = pLine->ReadInt(NULL, true);
    for (int i = 0; i < 16; ++i)
        m_Data.anParam[i] = pLine->ReadInt(NULL, true);
    for (int i = 0; i < 6; ++i)
        m_Data.anExcFunc[i] = pLine->ReadInt(NULL, true);
    for (int i = 0; i < 10; ++i)
    {
        pLine->ReadToken(&strToken, pSeparators, true, false);
        SetRefDataString(&m_Data.astrAvailItemGroup[i], strToken.c_str(), REFDATA_FOLDER_NONE);
        m_Data.anReqClass[i] = pLine->ReadInt(NULL, true);
    }
    return m_Data.nID;
}
