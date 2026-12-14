#include "SCharacterListEntry.h"
#include <string.h>              // memset
#include "MsgStreamBuffer.h"     // CMsgStreamBuffer
#include "StringConvert.h"       // MultiToWide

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
    // Only the items that fit the nine slots are kept; the rest are read and dropped (the original
    // writes them all).
    for ( int i = 0; i < byCount; ++i )
    {
        DWORD dwRefItemId;
        BYTE byPlus;
        *pMsg >> dwRefItemId;
        *pMsg >> byPlus;
        if ( i < (int)(sizeof(aEquip) / sizeof(aEquip[0])) )
        {
            aEquip[i].dwRefItemId = dwRefItemId;
            aEquip[i].byPlus = byPlus;
        }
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
