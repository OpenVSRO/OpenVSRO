#include "SCharacterCreateRequest.h"
#include "Client/Net/MsgStreamBuffer.h"

// 0x84E440
SCharacterCreateRequest::SCharacterCreateRequest()
    : dwCharacterRefId(0), byAppearance(0)
{
    for ( int i = 0; i < ITEM_COUNT; ++i )
        adwItemRefIds[i] = 0;
}

// 0x84E2E0
CMsgStreamBuffer& SCharacterCreateRequest::Serialize(CMsgStreamBuffer& msg) const
{
    const char* pszName = strName.c_str();
    WORD wLength = (WORD)lstrlenA(pszName);
    msg << wLength;
    msg.WriteBytes(pszName, (short)wLength);
    msg << dwCharacterRefId;
    msg << byAppearance;
    for ( int i = 0; i < ITEM_COUNT; ++i )
        msg << adwItemRefIds[i];
    return msg;
}
