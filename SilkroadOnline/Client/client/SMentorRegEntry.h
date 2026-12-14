#pragma once

// SMentorRegEntry.h: one training-camp (mentor) match registration, the value of CMentorRegData's map
// and the own registration kept by CMentorRegDataMgr. No RTTI; struct and field names are ours (the
// index called it CMentorRegData, but RTTI gives that name to the pooled page that holds these).
// Constructor 0x772F00, copy constructor 0x76F360, copy assignment 0x773160, destructor 0x76E290 (the
// compiler-generated ones: the plain fields and the two wide strings), Reset 0x7742E0. 0x5C bytes.

#include <windows.h>                // C_ASSERT, DWORD, BYTE
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LWString

struct SMentorRegEntry
{
    enum
    {
        RECRUIT_STUDENT  = 1,       // byRecruitKind: a student wanted (UIIT_STT_TC_STUDENT_INVITATION)
        RECRUIT_GUARDIAN = 2,       // a second guardian wanted (UIIT_STT_TC_SECOND_GUARDIAN_INVITATION)
    };

    // 0x772F00: both strings empty, then Reset. (+0x0C / +0x18 are left as they were by the original;
    // they start at 0 here.)
    SMentorRegEntry()
        : dwRefObjId(0)
        , dwGuardianCount(0)
    {
        Reset();
    }

    // 0x7742E0: every field but +0x0C (the character record) and +0x18 (the guardian count) zeroed,
    // both strings emptied.
    void Reset()
    {
        dwRegId = 0;
        dwCampId = 0;
        byLevel = 0;
        byMaxLevel = 0;
        byCountry = 0;
        dwStudentCount = 0;
        byHonorLevel = 0;
        dwValue14 = 0;
        byRecruitKind = 0;
        strName.clear();
        strMessage.clear();
    }

    DWORD    dwRegId;           // +00 the registration id (0: none)
    DWORD    dwCampId;          // +04 the training camp (0 in the own entry)
    BYTE     byLevel;           // +08 the master's level (shown "%d(%d)" with byMaxLevel when they differ)
    BYTE     byMaxLevel;        // +09 the master's highest level (sort column 61)
    BYTE     abyReserved0A[2];  // +0A
    DWORD    dwRefObjId;        // +0C the master's character record (its country)
    BYTE     byCountry;         // +10 0 Chinese, 1 European (sort column 62)
    BYTE     abyReserved11[3];  // +11
    DWORD    dwValue14;         // +14 shown in control 15 (sort column 65)
    DWORD    dwGuardianCount;   // +18 camp members of grade 1 (CCharacterDependentData::IsCategoryFull(1))
    DWORD    dwStudentCount;    // +1C camp members of grade 2 (IsCategoryFull(2))
    BYTE     byHonorLevel;      // +20 the camp's honor level 1..5 (the honor icon; sort column 67)
    BYTE     byRecruitKind;     // +21 RECRUIT_*
    BYTE     abyReserved22[2];  // +22
    LWString strName;           // +24 the master's name
    LWString strMessage;        // +40 the registration text
};

C_ASSERT(offsetof(SMentorRegEntry, byLevel)         == 0x08);
C_ASSERT(offsetof(SMentorRegEntry, dwRefObjId)      == 0x0C);
C_ASSERT(offsetof(SMentorRegEntry, byCountry)       == 0x10);
C_ASSERT(offsetof(SMentorRegEntry, dwValue14)       == 0x14);
C_ASSERT(offsetof(SMentorRegEntry, dwGuardianCount) == 0x18);
C_ASSERT(offsetof(SMentorRegEntry, dwStudentCount)  == 0x1C);
C_ASSERT(offsetof(SMentorRegEntry, byHonorLevel)    == 0x20);
C_ASSERT(offsetof(SMentorRegEntry, byRecruitKind)   == 0x21);
C_ASSERT(offsetof(SMentorRegEntry, strName) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(SMentorRegEntry, strMessage) == (sizeof(void*) == 8 ? 72 : 0x40));
C_ASSERT(sizeof(SMentorRegEntry) == (sizeof(void*) == 8 ? 104 : 0x5C));
