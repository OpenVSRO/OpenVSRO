#include "client/EffectEnumTables.h"

#include "client/GlobalEffectManager.h"   // GlobalEffectAssert
#include "client/SEffectEnumNameA.h"
#include "client/SEffectEnumNameW.h"

// ---------------------------------------------------------------------------------------------
// The static name tables (0x00EC6D20..0x00EC7527), in address order.

namespace
{
    // 0x00EC6D20
    const SEffectEnumNameW s_aAnimationNames[] =
    {
        { L"none", 0xFFFFFFFF },
        { L"before", 1000 },
        { L"after", 1001 },
        { L"ANI_ATTACK1", 2 },
        { L"ANI_ATTACK2", 5 },
        { L"ANI_ATTACK3", 16 },
        { L"ANI_ATTACK4", 17 },
        { L"ANI_ATTACK5", 183 },
        { L"ANI_ATTACK6", 184 },
        { L"ANI_ATTACK7", 185 },
        { L"ANI_ATTACK8", 186 },
        { L"ANI_ATTACK9", 190 },
        { L"ANI_ATTACK10", 192 },
        { L"ANI_ATTACK11", 193 },
        { L"ANI_ATTACK12", 194 },
        { L"ANI_ATTACK13", 195 },
        { L"ANI_ATTACK14", 196 },
        { L"ANI_ATTACK15", 197 },
        { L"ANI_ATTACK16", 198 },
        { L"ANI_READY01", 40 },
        { L"ANI_READY02", 41 },
        { L"ANI_READY03", 42 },
        { L"ANI_READY04", 43 },
        { L"ANI_WAIT01", 91 },
        { L"ANI_WAIT02", 92 },
        { L"ANI_WAIT03", 93 },
        { L"ANI_WAIT04", 94 },
        { L"ANI_SKILL_1", 26 },
        { L"ANI_SKILL_2", 27 },
        { L"ANI_SKILL_3", 28 },
        { L"ANI_SKILL_4", 29 },
        { L"ANI_SKILL_5", 30 },
        { L"ANI_SKILL_6", 31 },
        { L"ANI_SKILL_7", 32 },
        { L"ANI_SKILL_8", 33 },
        { L"ANI_SKILL_9", 34 },
        { L"ANI_SKILL_10", 35 },
        { L"ANI_SKILL_11", 68 },
        { L"ANI_SKILL_12", 69 },
        { L"ANI_SKILL_13", 70 },
        { L"ANI_SKILL_14", 71 },
        { L"ANI_SKILL_15", 72 },
        { L"ANI_SKILL_16", 73 },
        { L"ANI_SKILL_17", 74 },
        { L"ANI_SKILL_18", 75 },
        { L"ANI_SKILL_19", 76 },
        { L"ANI_SKILL_20", 77 },
        { L"ANI_SKILL_21", 101 },
        { L"ANI_SKILL_22", 102 },
        { L"ANI_SKILL_23", 103 },
        { L"ANI_SKILL_24", 104 },
        { L"ANI_SKILL_25", 105 },
        { L"ANI_SKILL_26", 106 },
        { L"ANI_SKILL_27", 107 },
        { L"ANI_SKILL_28", 108 },
        { L"ANI_SKILL_29", 109 },
        { L"ANI_SKILL_30", 110 },
        { L"ANI_SKILL_31", 111 },
        { L"ANI_SKILL_32", 112 },
        { L"ANI_SKILL_33", 113 },
        { L"ANI_SKILL_34", 114 },
        { L"ANI_SKILL_35", 115 },
        { L"ANI_SKILL_36", 116 },
        { L"ANI_SKILL_37", 117 },
        { L"ANI_SKILL_38", 118 },
        { L"ANI_SKILL_39", 119 },
        { L"ANI_SKILL_40", 120 },
        { L"ANI_SKILL_41", 123 },
        { L"ANI_SKILL_42", 124 },
        { L"ANI_SKILL_43", 125 },
        { L"ANI_SKILL_44", 126 },
        { L"ANI_SKILL_45", 127 },
        { L"ANI_SKILL_46", 128 },
        { L"ANI_SKILL_47", 129 },
        { L"ANI_SKILL_48", 130 },
        { L"ANI_SKILL_49", 131 },
        { L"ANI_SKILL_50", 132 },
        { L"ANI_SKILL_51", 133 },
        { L"ANI_SKILL_52", 134 },
        { L"ANI_SKILL_53", 135 },
        { L"ANI_SKILL_54", 136 },
        { L"ANI_SKILL_55", 137 },
        { L"ANI_SKILL_56", 138 },
        { L"ANI_SKILL_57", 139 },
        { L"ANI_SKILL_58", 140 },
        { L"ANI_SKILL_59", 141 },
        { L"ANI_SKILL_60", 142 },
        { L"ANI_SKILL_61", 143 },
        { L"ANI_SKILL_62", 144 },
        { L"ANI_SKILL_63", 145 },
        { L"ANI_SKILL_64", 146 },
        { L"ANI_SKILL_65", 147 },
        { L"ANI_SKILL_66", 148 },
        { L"ANI_SKILL_67", 149 },
        { L"ANI_SKILL_68", 150 },
        { L"ANI_SKILL_69", 151 },
        { L"ANI_SKILL_70", 152 },
        { L"ANI_SKILL_71", 153 },
        { L"ANI_SKILL_72", 154 },
        { L"ANI_SKILL_73", 155 },
        { L"ANI_SKILL_74", 156 },
        { L"ANI_SKILL_75", 157 },
        { L"ANI_SKILL_76", 158 },
        { L"ANI_SKILL_77", 159 },
        { L"ANI_SKILL_78", 160 },
        { L"ANI_SKILL_79", 161 },
        { L"ANI_SKILL_80", 162 },
        { L"ANI_SKILL_81", 163 },
        { L"ANI_SKILL_82", 164 },
        { L"ANI_SKILL_83", 165 },
        { L"ANI_SKILL_84", 166 },
        { L"ANI_SKILL_85", 167 },
        { L"ANI_SKILL_86", 168 },
        { L"ANI_SKILL_87", 169 },
        { L"ANI_SKILL_88", 170 },
        { L"ANI_SKILL_89", 171 },
        { L"ANI_SKILL_90", 172 },
        { L"ANI_SKILL_91", 173 },
        { L"ANI_SKILL_92", 174 },
        { L"ANI_SKILL_93", 175 },
        { L"ANI_SKILL_94", 176 },
        { L"ANI_SKILL_95", 177 },
        { L"ANI_SKILL_96", 178 },
        { L"ANI_SKILL_97", 179 },
        { L"ANI_SKILL_98", 180 },
        { L"ANI_SKILL_99", 181 },
        { L"ANI_SKILL_100", 182 },
        { L"ANI_HAMMER", 187 },
        { L"ANI_HANDLOOF", 188 },
        { L"ANI_TROW", 189 },
        { L"ANI_SHOT", 191 },
        { NULL, 0xFFFFFFFF }
    };

    // 0x00EC7140
    const SEffectEnumNameW s_aBlendNames[] =
    {
        { L"INVSRCALPHA", 6 },
        { L"ONE", 2 },
        { NULL, 0xFFFFFFFF }
    };

    // 0x00EC7158
    const SEffectEnumNameW s_aSkillPhaseNames[] =
    {
        { L"READY", 0 },
        { L"WAIT", 1 },
        { L"SHOT", 2 },
        { L"ACT_OS", 3 },
        { L"ACT_OL", 4 },
        { L"ACT_OE", 5 },
        { L"ACT_S", 6 },
        { L"ACT_L", 7 },
        { L"DEACT", 8 },
        { L"S_RETURN", 9 },
        { NULL, 0xFFFFFFFF }
    };

    // 0x00EC71B0
    const SEffectEnumNameW s_aBoolNames[] =
    {
        { L"FALSE", 0 },
        { L"false", 0 },
        { L"TRUE", 1 },
        { L"true", 1 },
        { NULL, 0xFFFFFFFF }
    };

    // 0x00EC71D8
    const SEffectEnumNameW s_aHitTypeNames[] =
    {
        { L"none", 0 },
        { L"NOR", 1 },
        { L"CRI", 2 },
        { L"HWAN", 4 },
        { NULL, 0xFFFFFFFF }
    };

    // 0x00EC7200
    const SEffectEnumNameW s_aBaseTypeNames[] =
    {
        { L"none", 0 },
        { L"CHAR_BASE", 1 },
        { L"MOB_BASE", 2 },
        { NULL, 0xFFFFFFFF }
    };

    // 0x00EC7220
    const SEffectEnumNameW s_aRotationNames[] =
    {
        { L"none", 0 },
        { L"Roll", 1 },
        { L"Yaw", 2 },
        { L"Pitch", 3 },
        { L"RollR", 4 },
        { L"YawR", 5 },
        { L"PitchR", 6 },
        { NULL, 0xFFFFFFFF }
    };

    // 0x00EC7260
    const SEffectEnumNameW s_aRideTypeNames[] =
    {
        { L"none", 0 },
        { L"RT_FIXED", 1 },
        { L"RT_DUMMY", 2 },
        { NULL, 0xFFFFFFFF }
    };

    // 0x00EC7280
    const SEffectEnumNameW s_aAttachTypeNames[] =
    {
        { L"AT_STOP", 0 },
        { L"AT_ONE_FOLLOW", 1 },
        { L"AT_LOOP", 2 },
        { L"AT_TARGET", 3 },
        { L"AT_TARGET_F", 4 },
        { L"AT_SOURCE", 5 },
        { L"AT_DMG_POS", 6 },
        { L"AT_MOV_1TAR", 7 },
        { L"AT_MOV_OPTION", 8 },
        { L"AT_MOV_APIECE", 9 },
        { L"AT_MOV_SPLASH", 10 },
        { L"AT_MOV_PIERCE", 11 },
        { NULL, 0xFFFFFFFF }
    };

    // 0x00EC72E8
    const SEffectEnumNameW s_aMoveTypeNames[] =
    {
        { L"MOV_NONE", 0 },
        { L"MOV_STRAIGHT", 1 },
        { L"MOV_UP", 2 },
        { L"MOV_UPR", 3 },
        { L"MOV_ROUND", 4 },
        { L"MOV_HWAN", 5 },
        { NULL, 0xFFFFFFFF }
    };

    // 0x00EC7320
    const SEffectEnumNameW s_aResourceTypeNames[] =
    {
        { L"none", 0 },
        { L"bsr", 1 },
        { L"efp", 2 },
        { L"wav", 3 },
        { L"ddj", 4 },
        { NULL, 0xFFFFFFFF }
    };

    // 0x00EC7350
    const SEffectEnumNameW s_aLightTypeNames[] =
    {
        { L"POINT", 0 },
        { NULL, 0xFFFFFFFF }
    };

    // 0x00EC7360
    const SEffectEnumNameW s_aDisplayEffectNames[] =
    {
        { L"none", 0 },
        { L"DEFFECT_FLASH", 1 },
        { NULL, 0xFFFFFFFF }
    };

    // 0x00EC7378
    const SEffectEnumNameW s_aScriptFlagNames[] =
    {
        { L"none", 0 },
        { L"SCT_ARROW", 1 },
        { L"SCT_RUT", 2 },
        { L"SCT_MOVER", 4 },
        { L"SCT_SHAKECAM0", 8 },
        { L"SCT_SHAKECAM1", 16 },
        { L"SCT_SHAKECAM_MOV0", 32 },
        { L"SCT_SHAKECAM_MOV1", 64 },
        { L"SCT_SHAKECAM2", 128 },
        { L"SCT_SHAKECAM3", 256 },
        { L"SCT_SHAKECAM_MOV2", 512 },
        { L"SCT_SHAKECAM_MOV3", 1024 },
        { L"SCT_MAT", 2048 },
        { L"SCT_CHAR_SCALE", 4096 },
        { L"SCT_EFFECT_SCALE", 8192 },
        { NULL, 0xFFFFFFFF }
    };

    // 0x00EC73F8
    const SEffectEnumNameW s_aSystemEffectNames[] =
    {
        { L"SYSTEM_CH_HWANMODE", 0x80000000 },
        { L"SYSTEM_HPPOTION", 0x80000001 },
        { L"SYSTEM_MPPOTION", 0x80000002 },
        { L"SYSTEM_LIFE", 0x80000003 },
        { L"SYSTEM_RETURNSCROLL", 0x80000004 },
        { L"SYSTEM_RETURNSCROLLRESULT", 0x80000005 },
        { L"SYSTEM_LEVELUP", 0x80000006 },
        { L"SYSTEM_APPEAR", 0x80000007 },
        { L"SYSTEM_UNTOUCHABLE", 0x80000018 },
        { L"SYSTEM_EXCLAMATION_START", 0x8000001A },
        { L"SYSTEM_EXCLAMATION_END", 0x8000001B },
        { L"SYSTEM_EXCLAMATION_GOING", 0x8000001C },
        { L"SYSTEM_HELPERMARK", 0x8000001E },
        { L"SYSTEM_KNOCKBACK", 0x8000001D },
        { L"SYSTEM_QUEST_MARK", 0x8000001F },
        { L"SYSTEM_CAPTURE_MARK", 0x80000020 },
        { L"SYSTEM_PET_APPEAR", 0x80000021 },
        { L"SYSTEM_PET_LEVEL_UP", 0x80000022 },
        { L"SYSTEM_COS_HPPOTION", 0x80000023 },
        { L"SYSTEM_COS_MPPOTION", 0x80000024 },
        { L"SYSTEM_COS_HGPPOTION", 0x80000025 },
        { L"STATUS_CURE_COS", 0x80000026 },
        { L"SYSTEM_QUEST_MARK2", 0x80000027 },
        { L"SYSTEM_GUILD_WAR_MARK", 0x80000028 },
        { L"SYSTEM_SKILL_EU_ROG_STEALTHA_CHANGE_A", 0x80000029 },
        { L"EFFECT_NASRUN_NASRUN_RUN_01", 0x8000002A },
        { L"EFFECT_NASRUN_NASRUN_RUN_02", 0x8000002B },
        { L"SYSTEM_FREEPVP_RED", 0x8000002C },
        { L"SYSTEM_FREEPVP_GRAY", 0x8000002D },
        { L"SYSTEM_FREEPVP_BLUE", 0x8000002E },
        { L"SYSTEM_FREEPVP_WHITE", 0x8000002F },
        { L"SYSTEM_FREEPVP_YELLOW", 0x80000030 },
        { L"SYSTEM_FREEPVP_CHANGE_RED", 0x80000031 },
        { L"SYSTEM_FREEPVP_CHANGE_GRAY", 0x80000032 },
        { L"SYSTEM_FREEPVP_CHANGE_BLUE", 0x80000033 },
        { L"SYSTEM_FREEPVP_CHANGE_WHITE", 0x80000034 },
        { L"SYSTEM_FREEPVP_CHANGE_YELLOW", 0x80000035 },
        { NULL, 0xFFFFFFFF }
    };

    // 0x00EC7528
    const SEffectEnumNameA s_aColorNames[] =
    {
        { "none", 0 },
        { "green", 1 },
        { "blue", 2 },
        { "red", 3 },
        { NULL, 0xFFFFFFFF }
    };
}

// ---------------------------------------------------------------------------------------------
// The maps (0x0110ACB0..0x0110AF6F, 0x2C apart: the map, then the DWORD with its filler's result),
// filled by the start-up initialisers in this order.

EffectEnumMap  g_mapEffectAnimation;      // 0x0110ACB0
static int s_nEffectAnimationCount = FillWStringIdMap(s_aAnimationNames, &g_mapEffectAnimation); // 0x0110ACD8
EffectEnumMap  g_mapEffectBlend;          // 0x0110ACDC
static int s_nEffectBlendCount = FillWStringIdMap(s_aBlendNames, &g_mapEffectBlend); // 0x0110AD04
EffectEnumMap  g_mapEffectSkillPhase;     // 0x0110AD08
static int s_nEffectSkillPhaseCount = FillWStringIdMap(s_aSkillPhaseNames, &g_mapEffectSkillPhase); // 0x0110AD30
EffectEnumMap  g_mapEffectBool;           // 0x0110AD34
static int s_nEffectBoolCount = FillWStringIdMap(s_aBoolNames, &g_mapEffectBool); // 0x0110AD5C
EffectEnumMap  g_mapEffectHitType;        // 0x0110AD60
static int s_nEffectHitTypeCount = FillWStringIdMap(s_aHitTypeNames, &g_mapEffectHitType); // 0x0110AD88
EffectEnumMap  g_mapEffectBaseType;       // 0x0110AD8C
static int s_nEffectBaseTypeCount = FillWStringIdMap(s_aBaseTypeNames, &g_mapEffectBaseType); // 0x0110ADB4
EffectEnumMap  g_mapEffectRotation;       // 0x0110ADB8
static int s_nEffectRotationCount = FillWStringIdMap(s_aRotationNames, &g_mapEffectRotation); // 0x0110ADE0
EffectEnumMap  g_mapEffectRideType;       // 0x0110ADE4
static int s_nEffectRideTypeCount = FillWStringIdMap(s_aRideTypeNames, &g_mapEffectRideType); // 0x0110AE0C
EffectEnumMap  g_mapEffectAttachType;     // 0x0110AE10
static int s_nEffectAttachTypeCount = FillWStringIdMap(s_aAttachTypeNames, &g_mapEffectAttachType); // 0x0110AE38
EffectEnumMap  g_mapEffectMoveType;       // 0x0110AE3C
static int s_nEffectMoveTypeCount = FillWStringIdMap(s_aMoveTypeNames, &g_mapEffectMoveType); // 0x0110AE64
EffectEnumMap  g_mapEffectResourceType;   // 0x0110AE68
static int s_nEffectResourceTypeCount = FillWStringIdMap(s_aResourceTypeNames, &g_mapEffectResourceType); // 0x0110AE90
EffectEnumMap  g_mapEffectLightType;      // 0x0110AE94
static int s_nEffectLightTypeCount = FillWStringIdMap(s_aLightTypeNames, &g_mapEffectLightType); // 0x0110AEBC
EffectEnumMap  g_mapEffectDisplay;        // 0x0110AEC0
static int s_nEffectDisplayCount = FillWStringIdMap(s_aDisplayEffectNames, &g_mapEffectDisplay); // 0x0110AEE8
EffectEnumMap  g_mapEffectScriptFlag;     // 0x0110AEEC
static int s_nEffectScriptFlagCount = FillWStringIdMap(s_aScriptFlagNames, &g_mapEffectScriptFlag); // 0x0110AF14
EffectEnumMap  g_mapSystemEffect;         // 0x0110AF18
static int s_nSystemEffectCount = FillWStringIdMap(s_aSystemEffectNames, &g_mapSystemEffect); // 0x0110AF40
EffectEnumMapA g_mapEffectColor;          // 0x0110AF44
static int s_nEffectColorCount = FillStringIdMap(s_aColorNames, &g_mapEffectColor); // 0x0110AF6C

// ---------------------------------------------------------------------------------------------

// 0xA9AC70
int FillWStringIdMap(const SEffectEnumNameW* pEntries, EffectEnumMap* pMap)
{
    for ( ; pEntries->pszName; ++pEntries )
    {
        if ( pMap->find(LWString(pEntries->pszName)) != pMap->end() )
        {
            GlobalEffectAssert("0");
            return -1;
        }
        (*pMap)[LWString(pEntries->pszName)] = pEntries->dwValue;
    }
    return (int)pMap->size();
}

// 0xA9AAD0
int FillStringIdMap(const SEffectEnumNameA* pEntries, EffectEnumMapA* pMap)
{
    for ( ; pEntries->pszName; ++pEntries )
    {
        if ( pMap->find(LString(pEntries->pszName)) != pMap->end() )
        {
            GlobalEffectAssert("0");
            return -1;
        }
        (*pMap)[LString(pEntries->pszName)] = pEntries->dwValue;
    }
    return (int)pMap->size();
}
