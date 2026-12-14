#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString

// SItemOptionVariantRecord: one row of resinfo\itemrare.txt / resinfo\itemoptionefp.txt
// (CGlobalEffectManager::LoadItemOptionVariantTable 0xAA0270), filed under the item of its first
// column (vector append 0xA996F0, element destructor range 0xA81240). No RTTI; name ours. The rows of
// an item are its palette effects: CCObjCharacter::ApplyItemVisualEffects and EquipGearByLevel hand
// each one to the engine model (ICompoundObj::ConfigurePaletteModifier, slot 51: the two strings and
// afColumn5 by address, fColumn3Percent by value); their roles inside the engine are not recovered,
// so those fields are named after their columns.
struct SItemOptionVariantRecord
{
    float   fColumn3Percent;  // +0x00 column 3 (atol / 100)
    float   afColumn5[3];     // +0x04 column 5 "x,y,z" (0 when the column has fewer than two commas)
    LString strColumn2;       // +0x10 column 2
    LString strColumn4;       // +0x2C column 4
    BYTE    byMinPlus;        // +0x48 column 6 (atol; 0 when missing or empty): the plus range the
    BYTE    byMaxPlus;        // +0x49 column 7 (atol; 0xFF when missing or empty)  effect applies to
    BYTE    reserved_4A[2];   // +0x4A
};
C_ASSERT(sizeof(SItemOptionVariantRecord) == (sizeof(void*) == 8 ? 88 : 0x4C));
C_ASSERT(offsetof(SItemOptionVariantRecord, afColumn5)  == 0x04);
C_ASSERT(offsetof(SItemOptionVariantRecord, strColumn2) == 0x10);
C_ASSERT(offsetof(SItemOptionVariantRecord, strColumn4) == (sizeof(void*) == 8 ? 48 : 0x2C));
C_ASSERT(offsetof(SItemOptionVariantRecord, byMinPlus) == (sizeof(void*) == 8 ? 80 : 0x48));
C_ASSERT(offsetof(SItemOptionVariantRecord, byMaxPlus) == (sizeof(void*) == 8 ? 81 : 0x49));
