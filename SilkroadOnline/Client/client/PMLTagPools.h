#pragma once

// PMLTagPools.h: the five tag pools of the PML markup (PMLTag.cpp of the original, the source of the
// "D:\vss-od\Silkroad\Client\client\PMLTag.cpp" asserts). CPMLParser allocates the tags from them,
// __PML_DATA_OUTPUT::ClearTags gives them back.

#include "EngineCommon/MemPool.h"
#include "__PML_TAG_BASIC.h"
#include "__PML_TAG_STRING.h"
#include "__PML_TAG_COMMAND.h"
#include "__PML_TAG_IMAGE.h"
#include "__PML_TAG_LAYER.h"

extern CMemPool<0x504D4C3030310000ui64, __PML_TAG_BASIC,   100, 1> g_pmlBasicTagPool;     // 0xEEF430 "PML001"
extern CMemPool<0x504D4C3030320000ui64, __PML_TAG_STRING,  100, 1> g_pmlStringTagPool;    // 0xEEF488 "PML002"
extern CMemPool<0x504D4C3030330000ui64, __PML_TAG_COMMAND, 100, 1> g_pmlCommandTagPool;   // 0xEEF4E0 "PML003"
extern CMemPool<0x504D4C3030340000ui64, __PML_TAG_IMAGE,   100, 1> g_pmlImageTagPool;     // 0xEEF538 "PML004"
extern CMemPool<0x504D4C3030350000ui64, __PML_TAG_LAYER,   100, 1> g_pmlLayerTagPool;     // 0xEEF590 "PML005"
