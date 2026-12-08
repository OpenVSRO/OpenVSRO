#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"
#include "SEFRenderStates.h"

class CEFElement;

// SEFRenderBatch (no RTTI; 0x34, the stride of CEFEffect's batch vectors). The elements of one render
// pass that draw with the same render states (CEFEffect::BuildRenderBatches); default constructor
// 0xCAD1A0, copy 0xCACFD0 (both inline STL work).
struct SEFRenderBatch
{
    SEFRenderStates             states;     // +0x00 the stored object's states, copied
    LVector<CEFElement*>::Type  elements;   // +0x24 in render order
};

C_ASSERT(offsetof(SEFRenderBatch, elements) == 0x24);
C_ASSERT(sizeof(SEFRenderBatch) == 0x34);
