#include "SCharacterListEntry.h"
#include <string.h>              // memset
#include "Client/Net/MsgStreamBuffer.h"     // CMsgStreamBuffer
#include "Client/Util/StringConvert.h"       // MultiToWide

// 0x85A380
SCharacterListEntry::SCharacterListEntry()
{
    dwRefObjId = 0;
    memset(aEquip, 0, sizeof(aEquip));
}

// 0x85E620
void SCharacterListEntry::Deserialize(CMsgStreamBuffer* pMsg)
{
    LString strNameA;
    LString strGuildNameA;

    *pMsg >> dwRefObjId;
    *pMsg >> strNameA;
    *pMsg >> byBodyShape;
    *pMsg >> byLevel;
    *pMsg >> nExp;
    *pMsg >> wStr;
    *pMsg >> wInt;
    *pMsg >> wStatPoints;
    *pMsg >> dwHP;
    *pMsg >> dwMP;
    *pMsg >> bDeleting;
    MultiToWide(strNameA.c_str(), &strName);
    if ( bDeleting )
        *pMsg >> dwDeleteMinutesLeft;

    *pMsg >> byGuildMemberClass;
    BYTE bGuildRename = 0;
    *pMsg >> bGuildRename;
    if ( bGuildRename )
        *pMsg >> strGuildNameA;
    MultiToWide(strGuildNameA.c_str(), &strGuildName);
    *pMsg >> byAcademyMemberClass;

    BYTE byCount = 0;
    *pMsg >> byCount;
    memset(aEquip, 0, sizeof(aEquip));
    // BUG(CL-2036): the item count is not checked against the nine slots.
    for ( int i = 0; i < byCount; ++i )
    {
        *pMsg >> aEquip[i].dwRefItemId;
        *pMsg >> aEquip[i].byPlus;
    }

    *pMsg >> byCount;
    for ( int i = 0; i < byCount; ++i )
    {
        DWORD dwRefItemId = 0;
        BYTE byPlus = 0;
        *pMsg >> dwRefItemId;
        *pMsg >> byPlus;   // read and dropped
        vecAvatars.push_back(dwRefItemId);
    }
}
