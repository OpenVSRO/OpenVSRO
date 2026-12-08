#include "NPCChatData.h"

#include "gfxmainframe/String/StringProcessW.h"
#include "RefDataString.h"

// 0x97B7F0
CNPCChatData::CNPCChatData()
{
}

// 0x97B6C0
CNPCChatData::~CNPCChatData()
{
}

// 0x97B600
void CNPCChatData::SetOwnerID(DWORD dwOwnerID)
{
    m_Data.dwOwnerID = dwOwnerID;
}

// 0x97B6D0
LWString* CNPCChatData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strOwnerCodeName, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strMsg1StrID, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strMsg2StrID, strToken.c_str(), REFDATA_FOLDER_NONE);
    return &m_Data.strOwnerCodeName;
}
