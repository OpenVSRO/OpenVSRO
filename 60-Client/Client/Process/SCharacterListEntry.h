#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString / LVector

class CMsgStreamBuffer;

// SCharacterListEntry (no RTTI; name ours): one character of the character list the agent server
// sends (0xB007 action 2), as CPSCharacterSelect::SCharacterInfo and CPSQuickStart keep it. 0xE8 bytes
// (the 64-bit experience aligns it to 8).
struct SCharacterListEntry
{
    enum { EQUIP_COUNT = 9 };

    // One worn item of the list entry (12 bytes).
    struct SEquipItem
    {
        DWORD dwRefItemId;    // +0x00 0: the slot is empty
        BYTE  byPlus;         // +0x04 the +N of the item
        BYTE  abReserved05[3];
        DWORD dwReserved08;   // +0x08 not read (Deserialize 0x85E620 walks the slots at stride 12;
                              //       the memset of the 9 slots is 0x6C)
    };

    // 0x85A380: no ref object, empty names, no worn items, no avatars (the other fields are left).
    SCharacterListEntry();
    // 0x8564A0 (index Destroy): the avatar list and the two names (the inlined member destructors).
    ~SCharacterListEntry() {}

    // 0x85E620: read the entry: ref object, name (multibyte, made wide), body shape, level, experience,
    // STR / INT, stat points, HP / MP, the deletion state (+ the minutes left), the guild member class
    // (+ the guild name when the guild must be renamed), the academy member class, the worn items, the
    // avatar items (their +N is read and dropped).
    void Deserialize(CMsgStreamBuffer* pMsg);

    DWORD       dwRefObjId;              // +0x00
    LWString    strName;                 // +0x04 '@' in it: the character must be renamed
    BYTE        byBodyShape;             // +0x20 (CCObjCharacter::SetBodyShape)
    BYTE        byLevel;                 // +0x21
    BYTE        abReserved22[6];
    __int64     nExp;                    // +0x28 experience into the level
    WORD        wStr;                    // +0x30
    WORD        wInt;                    // +0x32
    WORD        wStatPoints;             // +0x34
    WORD        wReserved36;
    DWORD       dwHP;                    // +0x38
    DWORD       dwMP;                    // +0x3C
    BYTE        bDeleting;               // +0x40 waiting for its deletion
    BYTE        abReserved41[3];
    DWORD       dwDeleteMinutesLeft;     // +0x44 read only while bDeleting
    BYTE        byGuildMemberClass;      // +0x48 0 none, 1 member, 2 master
    BYTE        byAcademyMemberClass;    // +0x49 0 none, 1 student, 2 guardian
    BYTE        abReserved4A[2];
    LWString    strGuildName;            // +0x4C only when the guild must be renamed ('@' in it)
    SEquipItem  aEquip[EQUIP_COUNT];     // +0x68
    LVector<DWORD>::Type vecAvatars;     // +0xD4 the ref ids of the avatar items
};

C_ASSERT(sizeof(SCharacterListEntry::SEquipItem) == 0x0C);
C_ASSERT(offsetof(SCharacterListEntry, strName)              == 0x04);
C_ASSERT(offsetof(SCharacterListEntry, byBodyShape)          == 0x20);
C_ASSERT(offsetof(SCharacterListEntry, nExp)                 == 0x28);
C_ASSERT(offsetof(SCharacterListEntry, wStatPoints)          == 0x34);
C_ASSERT(offsetof(SCharacterListEntry, dwHP)                 == 0x38);
C_ASSERT(offsetof(SCharacterListEntry, bDeleting)            == 0x40);
C_ASSERT(offsetof(SCharacterListEntry, dwDeleteMinutesLeft)  == 0x44);
C_ASSERT(offsetof(SCharacterListEntry, byGuildMemberClass)   == 0x48);
C_ASSERT(offsetof(SCharacterListEntry, strGuildName)         == 0x4C);
C_ASSERT(offsetof(SCharacterListEntry, aEquip)               == 0x68);
C_ASSERT(offsetof(SCharacterListEntry, vecAvatars)           == 0xD4);
C_ASSERT(sizeof(SCharacterListEntry)                         == 0xE8);
