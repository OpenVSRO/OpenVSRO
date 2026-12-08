#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "Client/Net/MsgStreamBuffer.h"

// SGuildWarDef: the guild war record CCharacterDependentData::AddHostileGuild (0x999260) builds an
// SHostileGuildWar from ("!IsHostileGuild(sGuildWarDef.dwGuildWarID)"). The two sides are guild A /
// guild B; the entry takes the side that is not the local guild.
struct SGuildWarDef
{
    // The readers zero the record before reading it (ReadHostileGuilds 0x99AB20).
    SGuildWarDef()
        : dwGuildWarID(0), dwValue04(0), byWarFlag(0), dwValue0C(0), dwGuildIdA(0), dwGuildIdB(0),
          dwScoreA(0), dwScoreB(0)
    {
        abyReserved09[0] = abyReserved09[1] = abyReserved09[2] = 0;
    }

    // 0x87FF10: the war id, and the rest of the record only when the id is not 0.
    void Read(CMsgStreamBuffer* pMsg)
    {
        pMsg->ReadBytes(&dwGuildWarID, 4);
        if (!dwGuildWarID)
            return;
        pMsg->ReadBytes(&dwValue04, 4);
        pMsg->ReadBytes(&byWarFlag, 1);
        pMsg->ReadBytes(&dwValue0C, 4);
        pMsg->ReadBytes(&dwGuildIdA, 4);
        pMsg->ReadBytes(&dwGuildIdB, 4);
        pMsg->ReadBytes(&dwScoreA, 4);
        pMsg->ReadBytes(&dwScoreB, 4);
    }

    DWORD dwGuildWarID;   // +0x00
    DWORD dwValue04;      // +0x04 -> SHostileGuildWar::dwField3C
    BYTE  byWarFlag;      // +0x08 -> SHostileGuildWar::byWarFlag
    BYTE  abyReserved09[3];
    DWORD dwValue0C;      // +0x0C -> SHostileGuildWar::dwField38
    DWORD dwGuildIdA;     // +0x10
    DWORD dwGuildIdB;     // +0x14
    DWORD dwScoreA;       // +0x18
    DWORD dwScoreB;       // +0x1C
};
C_ASSERT(sizeof(SGuildWarDef) == 0x20);
C_ASSERT(offsetof(SGuildWarDef, byWarFlag)  == 0x08);
C_ASSERT(offsetof(SGuildWarDef, dwGuildIdA) == 0x10);
C_ASSERT(offsetof(SGuildWarDef, dwScoreB)   == 0x1C);
