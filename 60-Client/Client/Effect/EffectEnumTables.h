#pragma once

// EffectEnumTables.h: the name -> value tables of the textdata\skilleffect.txt columns (file-scope
// objects of GlobalEffectManager.cpp; 0x0110ACB0..0x0110AF6F). Each is a hash_map built at start-up
// from a static {name, value} table (FillWStringIdMap / FillStringIdMap), followed by a DWORD that
// keeps the filler's result (the row count). Map names ours, after their rows.

#include <windows.h>

#include "BSLib/PoolStl.h"   // LHashMap, LString, LWString

struct SEffectEnumNameW;
struct SEffectEnumNameA;

typedef LHashMap<LWString, DWORD>::Type EffectEnumMap;
typedef LHashMap<LString, DWORD>::Type  EffectEnumMapA;

extern EffectEnumMap  g_mapEffectAnimation;     // 0x0110ACB0 none / before / after / ANI_*
extern EffectEnumMap  g_mapEffectBlend;         // 0x0110ACDC INVSRCALPHA / ONE
extern EffectEnumMap  g_mapEffectSkillPhase;    // 0x0110AD08 READY .. S_RETURN
extern EffectEnumMap  g_mapEffectBool;          // 0x0110AD34 FALSE / false / TRUE / true
extern EffectEnumMap  g_mapEffectHitType;       // 0x0110AD60 none / NOR / CRI / HWAN
extern EffectEnumMap  g_mapEffectBaseType;      // 0x0110AD8C none / CHAR_BASE / MOB_BASE
extern EffectEnumMap  g_mapEffectRotation;      // 0x0110ADB8 none / Roll / Yaw / Pitch (+R)
extern EffectEnumMap  g_mapEffectRideType;      // 0x0110ADE4 none / RT_FIXED / RT_DUMMY
extern EffectEnumMap  g_mapEffectAttachType;    // 0x0110AE10 AT_*
extern EffectEnumMap  g_mapEffectMoveType;      // 0x0110AE3C MOV_*
extern EffectEnumMap  g_mapEffectResourceType;  // 0x0110AE68 none / bsr / efp / wav / ddj
extern EffectEnumMap  g_mapEffectLightType;     // 0x0110AE94 POINT
extern EffectEnumMap  g_mapEffectDisplay;       // 0x0110AEC0 none / DEFFECT_FLASH
extern EffectEnumMap  g_mapEffectScriptFlag;    // 0x0110AEEC none / SCT_* bits
extern EffectEnumMap  g_mapSystemEffect;        // 0x0110AF18 SYSTEM_* effect names -> 0x80000000 | n
extern EffectEnumMapA g_mapEffectColor;         // 0x0110AF44 none / green / blue / red

// 0xA9AC70: every row of pEntries (up to the NULL name) into *pMap. A name already in the map
// asserts ("0") and stops with -1; otherwise returns the map's size.
int FillWStringIdMap(const SEffectEnumNameW* pEntries, EffectEnumMap* pMap);
// 0xA9AAD0: the narrow twin.
int FillStringIdMap(const SEffectEnumNameA* pEntries, EffectEnumMapA* pMap);

// Inline in the readers (0xA94F50): the value of strName, (DWORD)-1 when it is not in map.
inline DWORD FindEffectEnumValue(const EffectEnumMap& map, const LWString& strName)
{
    EffectEnumMap::const_iterator it = map.find(strName);
    if ( it == map.end() )
        return (DWORD)-1;
    return it->second;
}
