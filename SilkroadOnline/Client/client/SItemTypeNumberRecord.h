#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString

// SItemTypeNumberRecord: one row of resinfo\itemtypenumber.txt (CGlobalEffectManager::
// LoadItemOptionAndTypeNumberTables 0xA9F2E0). The rows of a type number are kept in a vector of
// the type-number table (vector append 0xA9A050, element destructor range 0xA812B0). No RTTI; name
// ours. A row is the glow of an item at a plus level (FindItemTypeNumberRecord 0xA93900):
// CCObjCharacter::ApplyItemVisualEffects hands it to the engine model (ICompoundObj::
// ConfigureGeometryEffect, slot 50: afColumn3 / strColumn4 / afColumn7 / afColumn8 by address, the
// rest by value); their roles inside the engine are not recovered, so the fields keep their column
// names.
struct SItemTypeNumberRecord
{
    BYTE    byColumn2;        // +0x00 column 2 (atol)
    BYTE    reserved_01[3];   // +0x01
    float   afColumn3[2];     // +0x04 column 3 "x,y" (kept when the column has no comma)
    LString strColumn4;       // +0x0C column 4
    BYTE    byColumn5;        // +0x28 column 5 (atol)
    BYTE    byColumn6;        // +0x29 column 6 (atol)
    BYTE    reserved_2A[2];   // +0x2A
    float   afColumn7[3];     // +0x2C column 7 "x,y,z" (kept when the column has fewer than two commas)
    float   afColumn8[3];     // +0x38 column 8 "x,y,z"
    DWORD   dwColumn9;        // +0x44 column 9 (atol)
    bool    bColumn10;        // +0x48 column 10 (atol != 0)
};
C_ASSERT(sizeof(SItemTypeNumberRecord) == (sizeof(void*) == 8 ? 88 : 0x4C));
C_ASSERT(offsetof(SItemTypeNumberRecord, strColumn4) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(SItemTypeNumberRecord, byColumn5)  == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(SItemTypeNumberRecord, afColumn7)  == (sizeof(void*) == 8 ? 52 : 0x2C));
C_ASSERT(offsetof(SItemTypeNumberRecord, dwColumn9)  == (sizeof(void*) == 8 ? 76 : 0x44));
C_ASSERT(offsetof(SItemTypeNumberRecord, bColumn10)  == (sizeof(void*) == 8 ? 80 : 0x48));
