#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

class CGFontTexture;

// STrainingCampMember: a member of the training camp (the value of STrainingCampInfo::mapMembers,
// operator new 0x88, built inline by AddTrainingCampMember 0x997900). Destructor 0x98B0C0 (the two
// names); the owner frees the name label through its virtual destructor first.
struct STrainingCampMember
{
    STrainingCampMember()
        : dwValue00(0), dwMemberId(0), dwValue08(0), byValue44(0), byRank(0), byValue46(0), dwValue48(0),
          dwValue4C(0), dwValue50(0), dwValue54(0), byValue58(0), byValue59(0), dwValue5C(0),
          byValue74(0), dwValue78(0), wValue7C(0), wValue7E(0), wValue80(0), wValue82(0), pNameLabel(NULL)
    {
    }

    DWORD          dwValue00;         // +0x00
    DWORD          dwMemberId;        // +0x04 the map key
    DWORD          dwValue08;         // +0x08
    LWString       strName;           // +0x0C
    LWString       strText;           // +0x28 (UpdateTrainingCampMember)
    BYTE           byValue44;         // +0x44 the camp grade: IsCategoryFull counts 1 (limit 2) / 2 (limit 5)
    BYTE           byRank;            // +0x45 ComputeRankFromValue (1..7)
    BYTE           byValue46;         // +0x46
    BYTE           byReserved47;
    DWORD          dwValue48;         // +0x48
    DWORD          dwValue4C;         // +0x4C
    DWORD          dwValue50;         // +0x50
    DWORD          dwValue54;         // +0x54
    BYTE           byValue58;         // +0x58
    BYTE           byValue59;         // +0x59
    BYTE           abyReserved5A[2];
    DWORD          dwValue5C;         // +0x5C
    BYTE           abyReserved60[0x14];
    BYTE           byValue74;         // +0x74
    BYTE           abyReserved75[3];
    DWORD          dwValue78;         // +0x78
    WORD           wValue7C;          // +0x7C
    WORD           wValue7E;          // +0x7E
    WORD           wValue80;          // +0x80
    WORD           wValue82;          // +0x82
    CGFontTexture* pNameLabel;        // +0x84 operator new 0x68
};
C_ASSERT(sizeof(STrainingCampMember) == (sizeof(void*) == 8 ? 152 : 0x88));
C_ASSERT(offsetof(STrainingCampMember, strName) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(STrainingCampMember, strText) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(STrainingCampMember, byValue44) == (sizeof(void*) == 8 ? 80 : 0x44));
C_ASSERT(offsetof(STrainingCampMember, byRank) == (sizeof(void*) == 8 ? 81 : 0x45));
C_ASSERT(offsetof(STrainingCampMember, dwValue48) == (sizeof(void*) == 8 ? 84 : 0x48));
C_ASSERT(offsetof(STrainingCampMember, byValue58) == (sizeof(void*) == 8 ? 100 : 0x58));
C_ASSERT(offsetof(STrainingCampMember, dwValue5C) == (sizeof(void*) == 8 ? 104 : 0x5C));
C_ASSERT(offsetof(STrainingCampMember, byValue74) == (sizeof(void*) == 8 ? 128 : 0x74));
C_ASSERT(offsetof(STrainingCampMember, dwValue78) == (sizeof(void*) == 8 ? 132 : 0x78));
C_ASSERT(offsetof(STrainingCampMember, wValue7C) == (sizeof(void*) == 8 ? 136 : 0x7C));
C_ASSERT(offsetof(STrainingCampMember, pNameLabel) == (sizeof(void*) == 8 ? 144 : 0x84));
