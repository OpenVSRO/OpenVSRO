#include "SUIEventInfo.h"
#include <string.h>   // memset

// 0x565EC0
SUIEventInfo::SUIEventInfo()   // entries, strText: compiler-emitted construction
{
    dwTargetId = 0;
    dwField90 = 0;
    dwField94 = 0;
    byField98 = 0;
    dwFieldA4 = 0;
    wFieldA8 = 0;
    byFieldAA = 0;
    nValueB0 = 0;
    abyFieldC4[0] = 0;
    abyFieldC4[1] = 0;
    abyFieldC4[2] = 0;
    abyFieldC4[3] = 0;
    Reset();
}

// 0x565DD0
void SUIEventInfo::Reset()
{
    dwField00 = 0;
    byType = 0;
    dwSenderId = 0;
    wField0C = 0;
    wField0E = 0;
    nValue10 = 0;
    nValue18 = 0;
    byField20 = 0;
    byField21 = 0;
    dwField24 = 0;
    byField28 = 0;
    memset(aSchedule, 0, sizeof(aSchedule));
    byField7A = 0xFF;
    entries.clear();
    dwTargetId = 0;
    dwField90 = 0;
    dwField94 = 0;
    byField98 = 0;
    dwFieldB8 = 0;
    dwFieldBC = 0;
    wFieldC0 = 0;
    wFieldC2 = 0;
    dwFieldE4 = 0;
    strText.clear();   // 0x4710A0
}
