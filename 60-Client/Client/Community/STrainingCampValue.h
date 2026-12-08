#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// STrainingCampValue: the value of CCharacterDependentData::m_mapCampValues (operator new 8,
// AddTrainingCampMemberValue 0x999960): the key again and its value (SetTrainingCampMemberValue).
struct STrainingCampValue
{
    DWORD dwKey;     // +0x00
    DWORD dwValue;   // +0x04
};
C_ASSERT(sizeof(STrainingCampValue) == 0x08);
C_ASSERT(offsetof(STrainingCampValue, dwValue) == 0x04);
