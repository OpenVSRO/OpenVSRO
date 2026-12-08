// SPartyMemberPacket.cpp: the party member record of the party packets (see SPartyMemberPacket.h).
#include "SPartyMemberPacket.h"
#include "Client/Net/MsgStreamBuffer.h"

// 0x660010
SPartyMemberPacket::SPartyMemberPacket()
    : dwPlayerId(0)
    , dwModelId(0)
    , byLevel(0)
    , by41(0)
    , byHealthMana(0)
    , wRegionId(0)
    , nPosX(0)
    , nPosY(0)
    , nPosZ(0)
    , dwPositionExtra(0)
    , dwState1(0)
    , dwState2(0)
    , dw60(0)
{
}

// 0x883620
BYTE SPartyMemberPacket::Read(CMsgStreamBuffer* pMsg)
{
    BYTE byMask = 0;
    *pMsg >> byMask;
    if ( byMask & FIELD_PLAYER_ID )
        *pMsg >> dwPlayerId;
    if ( byMask & FIELD_NAME )
    {
        *pMsg >> strName;
        *pMsg >> dwModelId;
    }
    if ( byMask & FIELD_LEVEL )
        *pMsg >> byLevel;
    if ( byMask & FIELD_VITALS )
        *pMsg >> byHealthMana;
    if ( byMask & FIELD_POSITION )
    {
        *pMsg >> wRegionId;
        if ( (short)wRegionId >= 0 )
        {
            // A field region: the position in two-byte values.
            WORD wX = 0;
            WORD wY = 0;
            WORD wZ = 0;
            *pMsg >> wX;
            *pMsg >> wY;
            *pMsg >> wZ;
            nPosX = wX;
            nPosY = wY;
            nPosZ = wZ;
        }
        else
        {
            *pMsg >> nPosX;
            *pMsg >> nPosY;
            *pMsg >> nPosZ;
        }
        *pMsg >> dwPositionExtra;
    }
    if ( byMask & FIELD_GUILD )
        *pMsg >> strGuildName;
    if ( byMask & FIELD_41 )
        *pMsg >> by41;
    if ( byMask & FIELD_STATE )
    {
        *pMsg >> dwState1;
        *pMsg >> dwState2;
    }
    return byMask;
}
