#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LWString
#include "STrainingCampMember.h"

// STrainingCampInfo: the local training camp, CCharacterDependentData +0x268 (inlined accessor
// 0x987130). Constructor 0x99BF50, destructor 0x99B7B0. 0x7C bytes.
struct STrainingCampInfo
{
    STrainingCampInfo()
        : dwCampId(0), byValue20(1), dwValue24(0), dwValue28(0), dwValue2C(0), dwValue30(0), byValue34(0)
    {
    }

    DWORD                                       dwCampId;     // +0x00 (ReadTrainingCampData)
    LWString                                    strName;      // +0x04
    BYTE                                        byValue20;    // +0x20
    BYTE                                        abyReserved21[3];
    DWORD                                       dwValue24;    // +0x24
    DWORD                                       dwValue28;    // +0x28
    DWORD                                       dwValue2C;    // +0x2C
    DWORD                                       dwValue30;    // +0x30
    BYTE                                        byValue34;    // +0x34
    BYTE                                        abyReserved35[3];
    LWString                                    strText38;    // +0x38
    LWString                                    strText54;    // +0x54
    LMap<DWORD, STrainingCampMember*>::Type     mapMembers;   // +0x70
};
C_ASSERT(sizeof(STrainingCampInfo) == (sizeof(void*) == 8 ? 144 : 0x7C));
C_ASSERT(offsetof(STrainingCampInfo, strName) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(STrainingCampInfo, byValue20) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(STrainingCampInfo, byValue34) == (sizeof(void*) == 8 ? 60 : 0x34));
C_ASSERT(offsetof(STrainingCampInfo, strText38) == (sizeof(void*) == 8 ? 64 : 0x38));
C_ASSERT(offsetof(STrainingCampInfo, strText54) == (sizeof(void*) == 8 ? 96 : 0x54));
C_ASSERT(offsetof(STrainingCampInfo, mapMembers) == (sizeof(void*) == 8 ? 128 : 0x70));
