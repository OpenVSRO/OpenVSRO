#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LMultiMap over the pooled allocator

class CRTMod;

// One event registration of a render modifier in a runtime animation's registry (CRTAnimation +0x48).
// CRTAnimation::BindTargets hands the registry to every modifier of its CRTModSet (CRTMod slot 9); the
// event-driven modifiers (CRTModParticle 0xC778A0, CRTModSound 0xC84240) insert one entry per particle /
// sound track keyed by the frame the event fires on. When the animation plays across that frame, the
// derived Update fires the modifier's slot 8 with the stored index; CRTAnimation::ResetRegisteredTargets
// calls slot 10 on each registered modifier.
struct SRTModRegistryEntry
{
    CRTMod* modifier;   // +0x00  the registering modifier (node +0x10)
    DWORD   index;      // +0x04  the modifier's particle / track index (node +0x14)
};
C_ASSERT(sizeof(SRTModRegistryEntry) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(SRTModRegistryEntry, modifier) == 0x00);
C_ASSERT(offsetof(SRTModRegistryEntry, index) == (sizeof(void*) == 8 ? 8 : 0x04));

// The registry: a pooled std::multimap keyed by event frame (0xC77470 is its insert: equal keys go after
// the existing ones, the returned bool is always true). Tree node stride 0x1C.
typedef LMultiMap<DWORD, SRTModRegistryEntry>::Type CRTModRegistry;
