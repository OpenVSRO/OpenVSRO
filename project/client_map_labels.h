#pragma once
#include "BSLib/PoolStl.h"
#include <string.h>

// English translations of designer labels active in worldmap_localinfo.txt but
// absent from the supplied active text tables. Resource translations take precedence.
inline const LWString* FindMissingMapLabel(const LString& key)
{
    struct Label { const char* key; LWString text; };
    static const Label labels[] = {
        { "SN_ZONE_14086", L"Bandit Fortress Gate Winch" },
        { "SN_ZONE_14087", L"Bandit Fortress Gate Winch" },
        { "SN_ZONE_14088", L"Defense Post" },
        { "SN_ZONE_14089", L"Defense Post" },
        { "SN_ZONE_14090", L"Defense Post" },
        { "SN_ZONE_14091", L"Defense Post" },
        { "SN_ZONE_15200", L"Pharaoh's Tomb Entrance" },
        { "SN_ZONE_15201", L"Pharaoh's Tomb Exit" },
        { "SN_ZONE_15202", L"Garden of Osiris" },
        { "SN_ZONE_15300", L"Temple Entrance (Trader/Hunter)" },
        { "SN_ZONE_15301", L"Temple Entrance (Thief)" },
        { "SN_ZONE_15302", L"Temple Exit (Trader/Hunter)" },
        { "SN_ZONE_15303", L"Temple Exit (Thief)" },
        { "SN_ZONE_15304", L"Dimension Gate (Seth)" },
        { "SN_ZONE_21010", L"Airship Dock (Asia Minor)" },
        { "SN_ZONE_21011", L"Airship Dock (Central Asia)" },
        { "SN_ZONE_21012", L"Ruler's Gate" },
        { "SN_ZONE_21833_1", L"Maamoura Coast" },
        { "SN_ZONE_21833_2", L"Fertile Land" },
        { "SN_ZONE_21833_3", L"Abu Mena Ruins" },
        { "SN_ZONE_21833_4", L"Forgotten Plains" },
        { "SN_ZONE_21833_5", L"Canyon of Echoes" },
        { "SN_ZONE_21833_6", L"Red Land" },
        { "SN_ZONE_21833_7", L"Maze of Chaos" },
        { "SN_ZONE_21833_8", L"Salt Desert" },
        { "SN_ZONE_21833_9", L"Salt Pillars" },
        { "SN_ZONE_21834_1", L"Red Erg" },
        { "SN_ZONE_21834_2", L"Red Reg" },
        { "SN_ZONE_21834_3", L"Red Hamada" },
        { "SN_ZONE_21834_4", L"Black Erg" },
        { "SN_ZONE_21834_5", L"Black Reg" },
        { "SN_ZONE_21834_6", L"Black Hamada" },
        { "SN_ZONE_21834_7", L"Mushroom Rocks" },
        { "SN_ZONE_21835_3", L"Sanctum of Restraint" },
        { "SN_ZONE_21835_4", L"Sanctum of Resurrection" },
        { "SN_ZONE_21835_5", L"Sanctum of Blue Eyes" },
        { "SN_ZONE_21835_6", L"Sanctum of Mystery" },
        { "SN_ZONE_21835_7", L"Sanctum of Trials" },
        { "SN_ZONE_21835_8", L"Sanctum of Red Eyes" },
        { "SN_ZONE_21835_9", L"Sanctum of Mysticism" },
        { "SN_ZONE_21836_1", L"Sanctum of Glory" },
        { "SN_ZONE_21836_2", L"Sanctum of Atonement" },
        { "SN_ZONE_21836_3", L"Sanctum of Audience" },
        { "SN_ZONE_21836_4", L"Sanctum of Immortality" },
        { "SN_ZONE_21836_5", L"Sanctum of Darkness" },
        { "SN_ZONE_21837_2", L"Sanctum of Punishment" },
        { "SN_ZONE_21839", L"Temple of the Sacred Beast" },
        { "SN_ZONE_25034", L"Wind Village" },
        { "SN_ZONE_25035", L"Shepherd's Village" },
        { "SN_ZONE_25036", L"Abandoned Village" },
        { "SN_ZONE_25037", L"Snow Peak" },
        { "SN_ZONE_25038", L"Brain Peak" },
        { "SN_ZONE_25039", L"Heart Peak" },
        { "SN_ZONE_25040", L"Wing Peak" },
        { "SN_ZONE_25041", L"Talon Peak" },
        { "SN_ZONE_25042", L"Tail Peak" },
        { "SN_ZONE_25043", L"Beak Peak" },
    };
    if (key.compare(0, 8, "SN_ZONE_") != 0) return NULL;
    for (size_t i = 0; i < sizeof(labels) / sizeof(labels[0]); ++i)
        if (key == labels[i].key) return &labels[i].text;
    return NULL;
}
