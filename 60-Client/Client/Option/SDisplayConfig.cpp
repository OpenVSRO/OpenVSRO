#include "SDisplayConfig.h"

// 0x5015A0. An unknown preset only records byPreset.
void SDisplayConfig::ApplyPreset(BYTE byNewPreset)
{
    byPreset = byNewPreset;
    BYTE* level = current.abLevel;
    switch ( byNewPreset )
    {
    case PRESET_LOW:
        level[1] = 0;  level[2] = 0;  level[3] = 0;  level[4] = 0;
        level[5] = 0;  level[6] = 0;  level[7] = 0;  level[8] = 0;
        level[9] = 0;  level[10] = 0; level[11] = 0; level[12] = 0;
        current.byEffectDetail = 1;
        current.byUnknown0F = 0;
        break;
    case PRESET_MIDDLE:
        level[1] = 1;  level[2] = 2;  level[3] = 2;  level[4] = 0;
        level[5] = 1;  level[6] = 1;  level[7] = 1;  level[8] = 1;
        level[9] = 1;  level[10] = 1; level[11] = 1; level[12] = 1;
        current.byEffectDetail = 2;
        current.byUnknown0F = 0;
        break;
    case PRESET_HIGH:
        level[1] = 2;  level[2] = 4;  level[3] = 4;  level[4] = 1;
        level[5] = 2;  level[6] = 1;  level[7] = 1;  level[8] = 1;
        level[9] = 2;  level[10] = 1; level[11] = 1; level[12] = 1;
        current.byEffectDetail = 2;
        current.byUnknown0F = 0;
        break;
    case PRESET_3:
        level[1] = 0;  level[2] = 2;  level[3] = 4;  level[4] = 0;
        level[5] = 0;  level[6] = 0;  level[7] = 0;  level[8] = 0;
        level[9] = 1;  level[10] = 0; level[11] = 0; level[12] = 0;
        current.byEffectDetail = 1;
        current.byUnknown0F = 0;
        break;
    case PRESET_CUSTOM:
        current = custom;
        break;
    default:
        break;
    }
}
