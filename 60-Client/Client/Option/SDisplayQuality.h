#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SDisplayQuality: the 16 graphics-quality bytes of one display configuration (SDisplayConfig keeps the
// active set and a saved custom set). No RTTI; name ours. The presets (SDisplayConfig::ApplyPreset)
// write entries 1..13 and 15; entries 0 and 14 are left alone. Only the entries whose readers are
// ported are named.
struct SDisplayQuality
{
    union
    {
        struct
        {
            BYTE abLevel[0x0D];       // +0x00 .. +0x0C quality levels (entry 0 untouched by the presets)
            BYTE byEffectDetail;      // +0x0D above 1: the absorption particles are drawn
            BYTE byLevel0E;           // +0x0E untouched by the presets
            BYTE byUnknown0F;         // +0x0F 1: no siege attachment on players (CICUser::UpdateEquipmentColor)
        };
        // The same 16 bytes by index: the option file (ClientOptions.cpp, keys 1..15 of a
        // configuration) stores entries 1..15 by their number.
        BYTE abEntry[0x10];
    };
};
C_ASSERT(sizeof(SDisplayQuality) == 0x10);
C_ASSERT(offsetof(SDisplayQuality, byEffectDetail) == 0x0D);
C_ASSERT(offsetof(SDisplayQuality, byUnknown0F)    == 0x0F);
