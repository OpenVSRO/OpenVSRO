#include "MessageTipData.h"

#include "StringChecker/StringCheck.h"         // CStringProcess (SRO_CLIENT)
#include "RefDataString.h"
#include "Client/Util/StringConvert.h"

// 0x97B5B0
CMessageTipData::CMessageTipData()
{
}

// 0x97B430
CMessageTipData::~CMessageTipData()
{
}

// 0x97B5F0
SMessageTipRecord* CMessageTipData::GetData()
{
    return &m_Data;
}

// 0x97B470
DWORD CMessageTipData::Read(CStringProcess* pLine, STRING_SEPARATORS* pSeparators)
{
    m_Data.dwID = pLine->ReadInt(NULL, true);
    m_Data.byColumn3 = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.byColumn4 = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.byColumn5 = (BYTE)pLine->ReadInt(NULL, true);
    m_Data.dwColumn6 = pLine->ReadInt(NULL, true);
    LString strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strTextStrID, MultiToLWString(strToken).c_str(), REFDATA_FOLDER_NONE);
    return m_Data.dwID;
}
