#include "ProcessCheckList.h"

LVector<SProcessCheckEntry>::Type g_vecProcessCheckEntries;   // 0x0110D640 (atexit destructor 0xD7E240)
DWORD g_dwProcessCheckCursor = 0;                              // 0x0110D63C

// 0xB3FAF0
void ClearProcessCheckList()
{
    g_dwProcessCheckCursor = 0;
    g_vecProcessCheckEntries.clear();
}
