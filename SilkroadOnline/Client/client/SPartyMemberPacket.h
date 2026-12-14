#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString

class CMsgStreamBuffer;

// SPartyMemberPacket: one party member as the party packet handlers (0x883CC0, 0x886B10) hand it to
// CCharacterDependentData::AddPartyMember (0x99A2E0), passed by value together with the two gauge
// maxima (retn 6Ch = 0x64 + 8). The names are narrow; AddPartyMember converts them. Destructor 0x65FE90
// (the two strings), copy constructor 0x883400 (the compiler's). 0x64 bytes (the handlers' buffers and
// CIFPartyMatchReqJoin's member at +0x7D0, which ends the 0x834-byte window). Read (0x883620) fills the fields its mask byte names; the
// party update handler (0x886B10, job 6) applies only those. (The original's two names are CRT
// std::strings, read by 0x873560; LString here.)
struct SPartyMemberPacket
{
    // The field bits of the mask byte Read returns.
    enum
    {
        FIELD_NAME      = 0x01,     // strName, dwModelId
        FIELD_LEVEL     = 0x02,     // byLevel
        FIELD_VITALS    = 0x04,     // byHealthMana
        FIELD_STATE     = 0x08,     // dwState1, dwState2
        FIELD_PLAYER_ID = 0x10,     // dwPlayerId
        FIELD_POSITION  = 0x20,     // wRegionId, nPosX / Y / Z, dwPositionExtra
        FIELD_GUILD     = 0x40,     // strGuildName
        FIELD_41        = 0x80,     // by41
    };

    // 0x660010: the fields zero (by43, wReserved46 and the maxima stay), the names empty.
    SPartyMemberPacket();
    // 0x883620: a mask byte, then the fields it names; returns the mask.
    BYTE Read(CMsgStreamBuffer* pMsg);

    DWORD    dwPlayerId;       // +0x00
    LString  strName;          // +0x04
    LString  strGuildName;     // +0x20
    DWORD    dwModelId;        // +0x3C the character model (not read by AddPartyMember; the handlers
                               //        store it in the member afterwards)
    BYTE     byLevel;          // +0x40
    BYTE     by41;             // +0x41 (FIELD_41)
    BYTE     byHealthMana;     // +0x42 low nibble the health, high nibble the mana gauge
    BYTE     by43;             // +0x43
    WORD     wRegionId;        // +0x44
    WORD     wReserved46;      // +0x46
    int      nPosX;            // +0x48 two-byte values; four-byte ones when wRegionId is negative (a dungeon)
    int      nPosY;            // +0x4C
    int      nPosZ;            // +0x50
    DWORD    dwPositionExtra;  // +0x54
    DWORD    dwState1;         // +0x58
    DWORD    dwState2;         // +0x5C
    DWORD    dw60;             // +0x60 (not read by AddPartyMember)
};
C_ASSERT(sizeof(SPartyMemberPacket) == (sizeof(void*) == 8 ? 112 : 0x64));
C_ASSERT(offsetof(SPartyMemberPacket, strName)         == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SPartyMemberPacket, strGuildName) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(SPartyMemberPacket, byLevel) == (sizeof(void*) == 8 ? 76 : 0x40));
C_ASSERT(offsetof(SPartyMemberPacket, byHealthMana) == (sizeof(void*) == 8 ? 78 : 0x42));
C_ASSERT(offsetof(SPartyMemberPacket, wRegionId) == (sizeof(void*) == 8 ? 80 : 0x44));
C_ASSERT(offsetof(SPartyMemberPacket, nPosX) == (sizeof(void*) == 8 ? 84 : 0x48));
C_ASSERT(offsetof(SPartyMemberPacket, dwPositionExtra) == (sizeof(void*) == 8 ? 96 : 0x54));
C_ASSERT(offsetof(SPartyMemberPacket, dwState1) == (sizeof(void*) == 8 ? 100 : 0x58));
