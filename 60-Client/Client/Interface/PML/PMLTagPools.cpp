#include "PMLTagPools.h"

// The static constructors of PMLTag.cpp (0xD76140 ...).
CMemPool<0x504D4C3031000000ui64, __PML_TAG_BASIC,   100, 1> g_pmlBasicTagPool;     // 0xEEF430
CMemPool<0x504D4C3032000000ui64, __PML_TAG_STRING,  100, 1> g_pmlStringTagPool;    // 0xEEF488
CMemPool<0x504D4C3033000000ui64, __PML_TAG_COMMAND, 100, 1> g_pmlCommandTagPool;   // 0xEEF4E0
CMemPool<0x504D4C3034000000ui64, __PML_TAG_IMAGE,   100, 1> g_pmlImageTagPool;     // 0xEEF538
CMemPool<0x504D4C3035000000ui64, __PML_TAG_LAYER,   100, 1> g_pmlLayerTagPool;     // 0xEEF590
