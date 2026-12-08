#include "SDisplaySettings.h"

// 0x5F7620. The original walks the configurations from the last to the first.
SDisplaySettings::SDisplaySettings()
{
    for ( int i = CONFIG_COUNT - 1; i >= 0; --i )
    {
        SDisplayConfig& config = aConfig[i];
        config.byPreset = SDisplayConfig::PRESET_MIDDLE;
        config.byOption21 = 2;
        config.nScreenWidth = 1024;
        config.nScreenHeight = 768;
        config.ApplyPreset(SDisplayConfig::PRESET_MIDDLE);
        config.custom = config.current;
    }
    nSelected = 0;
}
