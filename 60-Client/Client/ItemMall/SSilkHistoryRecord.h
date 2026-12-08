#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof

// SSilkHistoryRecord: one line of the silk purchase / gift history (CNIFSilkBuyList,
// CNIFSilkRecieveList), the value of their LMap<DWORD, SSilkHistoryRecord> keyed by the line index the
// server sent (map node 0x20: key +0x0C, this record +0x10..+0x1B).
struct SSilkHistoryRecord
{
    WORD  wNumber;      // +0x00 the line number shown (the line index + 1)
    WORD  wReserved;    // +0x02 (the original stores whatever the stack held)
    DWORD dwAmount;     // +0x04 the silk amount
    DWORD dwDate;       // +0x08 packed date: year - 2000 (bits 0..5), month (6..9), day (10..14),
                        //       hour (15..19), minute (20..25)
};

C_ASSERT(sizeof(SSilkHistoryRecord) == 0x0C);
C_ASSERT(offsetof(SSilkHistoryRecord, dwAmount) == 0x04);
C_ASSERT(offsetof(SSilkHistoryRecord, dwDate)   == 0x08);
