#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LWString

class CStringProcessW;
struct STRING_SEPARATORS_W;

// SSiegeFortressReward: one row of siegefortressreward.txt (data type 102 of
// CGlobalDataManager::LoadData: operator new(0x74), ctor 0x62AB30 / 0x62AB00, Read 0x62ABA0), filed
// by its fortress ID in CGlobalDataManager's map at +0x1F0 and by its code name in the hash at +0x1FC.
// refsiegedungeon.txt (data type 104) sets the world place of a fortress's reward (SetWorldPosition
// 0x62A9F0). No vptr, name ours; the column meanings past the code names wait for the users of the
// table. ReleaseAllData frees the record.
struct SSiegeFortressReward
{
    // 0x62AB30: the three strings, then 0x62AB00 zeroes the head (+0x00..+0x2B, over the first
    // string) and the place (+0x2C..+0x3B).
    SSiegeFortressReward();

    // 0x62AB00: zero the head and the place, empty the two code names.
    void Reset();

    // 0x62ABA0 (retn 8): the two code names and the four values after the service column.
    void Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x62A9F0
    void SetWorldPosition(WORD wRegionID, int nX, int nY, int nZ);

    DWORD       adwHead00[7];           // +00 constructed as a string by 0x62AB30, then zeroed by
                                        //     0x62AB00; never read
    int         anValue1C[4];           // +1C columns 4..7
    WORD        wRegionID;              // +2C refsiegedungeon.txt (SetWorldPosition)
    WORD        wPad2E;
    int         nX;                     // +30
    int         nY;                     // +34
    int         nZ;                     // +38
    LWString    strFortressCodeName;    // +3C column 2 (accessor 0x62AA30; FindMapCategoryIdByName)
    LWString    strCodeName;            // +58 column 3 (accessor 0x62AA40; the hash key)
};

C_ASSERT(offsetof(SSiegeFortressReward, anValue1C)           == 28);
C_ASSERT(offsetof(SSiegeFortressReward, wRegionID)           == 44);
C_ASSERT(offsetof(SSiegeFortressReward, nZ)                  == 56);
C_ASSERT(offsetof(SSiegeFortressReward, strFortressCodeName) == (sizeof(void*) == 8 ? 64 : 0x3C));
C_ASSERT(offsetof(SSiegeFortressReward, strCodeName)         == (sizeof(void*) == 8 ? 96 : 0x58));
C_ASSERT(sizeof(SSiegeFortressReward) == (sizeof(void*) == 8 ? 128 : 0x74));
