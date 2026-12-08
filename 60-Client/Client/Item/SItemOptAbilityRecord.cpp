#include "SItemOptAbilityRecord.h"

#include <string.h>                         // memset

// 0x8C0480. The info part is zeroed after its strings are built (memset of +0x38..+0xD3); here its
// value members are zeroed and its strings stay empty.
SItemOptAbilityRecord::SItemOptAbilityRecord()
{
    info.nValue00 = 0;
    info.nValue20 = 0;
    info.nValue5C = 0;
    memset(info.abyValue60, 0, sizeof(info.abyValue60));
    for (int i = 0; i < SLOT_COUNT; ++i)
    {
        aSlots[i].byIndex = 0;
        aSlots[i].dwValue = 0;
    }
}
