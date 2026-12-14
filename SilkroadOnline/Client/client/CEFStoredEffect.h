#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"
#include "CEFCacheChunkObj.h"
#include "CEFStoredObject.h"

class CEFEffect;

// CEFStoredEffect (RTTI .?AVCEFStoredEffect@@; bases CEFStoredObject (+0x000) and
// CEFCacheChunkObj<CEFStoredEffect,256,128> (+0x260); vftables 0xE0F7D4 (8 slots) / 0xE0F7CC; sizeof
// 0x278, pool 0x01114EE0). A loaded effect file (.efp): the root node of the stored object tree plus the
// header settings of the file. The effect resource cache loads it (0xC94730) and starts running
// effects from it (CreateEffect).
//
// VTABLE (primary; the slots not listed are CEFStoredObject's):
//   0 Recycle 0xCB8D30 (CEFStoredObject's pool)   1 ~CEFStoredEffect (deleting 0xCB89D0)
//   2 Reset 0xCB8890   3 DetachAndRelease 0xCB9060
class CEFStoredEffect : public CEFStoredObject, public CEFCacheChunkObj<CEFStoredEffect, 256, 128>
{
public:
    // 0xCB8CE0 (inlined into the pool's Alloc 0xC92C50)
    CEFStoredEffect();

    // 0xCB8870 (the scalar deleting destructor 0xCB89D0 is compiler-generated)
    virtual ~CEFStoredEffect();

    // 0xCB8890 (vslot 2): the node reset, then the file settings back to their defaults.
    virtual void Reset();

    // 0xCB9060 (vslot 3): release the children and (effect tool) the controllers, then back into the
    // stored-effect pool.
    virtual void DetachAndRelease();

    // 0xCB8D70: the effect file at path ("JMXVEFF " header with a 4-digit version, then the node tree).
    // FALSE when the file is not an effect file.
    BOOL LoadFromFile(const LString& path);

    // 0xCB88C0: a new running effect of this file.
    CEFEffect* CreateEffect();

public:
    float   m_fScale;           // +0x264 the effect's scale (version 0012 on)
    DWORD   m_dwFlags;          // +0x268 bit 0: keep the draw order in the render batches (version 0013 on)
    DWORD   m_dwReserved26C;    // +0x26C read from version 0013 files, not used by the client
    DWORD   m_dwReserved270;    // +0x270 read from version 0013 files, not used by the client
};

C_ASSERT(offsetof(CEFStoredEffect, m_fScale) == (sizeof(void*) == 8 ? 920 : 0x264));
C_ASSERT(offsetof(CEFStoredEffect, m_dwFlags) == (sizeof(void*) == 8 ? 924 : 0x268));
C_ASSERT(offsetof(CEFStoredEffect, m_dwReserved270) == (sizeof(void*) == 8 ? 932 : 0x270));
C_ASSERT(sizeof(CEFStoredEffect) == (sizeof(void*) == 8 ? 936 : 0x278));
