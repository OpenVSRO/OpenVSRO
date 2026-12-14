#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LMap / LString over the pooled allocator

// CEEGlobalData (RTTI .?AVCEEGlobalData@@, primary vftable 0xE0F52C with one slot - the scalar
// deleting destructor). Root class, no base. Extent 0x18. It owns one pooled std::map at +0x0C that
// maps an effect-parameter name to the parameter object; the constructor/destructor only build and
// tear that map down. The type registry (SEETypeRegistry, the parameter factories filled by
// RegisterParameter 0xCA8080) is referenced through a pointer at +0x08 and is used by GetOrCreate to
// lazily build missing values. The programs read the effect's frame count from +0x04.
//
// The decompiler inlined the whole VC8 _Tree surface (head-sentinel alloc 0xCA3D00, node alloc
// 0xCA2F20, lower_bound/insert/find 0xCA3800/0xCA7720/0xCA4010, recursive erase 0xCA59D0). Per the
// META-RULE those inlined template bodies are NOT reproduced; the member is declared as the real
// LMap and the compiler re-inlines them. Only the genuine logic survives as methods: FreeAllValues
// (0xCA5620, which free()s the mapped values - a plain clear() would not) and GetOrCreate (0xCA82F0).

#include "IEEParameter.h"
#include "SEETypeRegistry.h"

class CEEGlobalData
{
public:
    // 0x0CA8280: install the vptr, store the registry pointer, default-construct the (empty) map and
    // zero m_nFrameCount. Allocating the map's head sentinel collapses into the LMap default ctor.
    CEEGlobalData(SEETypeRegistry* pRegistry);
    // 0x0CA7A60 (vftable slot 0 via the thunk): FreeAllValues, then the map member dtor.
    virtual ~CEEGlobalData();

    // 0x0CA5620: release every mapped value with free() (NOT delete - preserved), then empty the map.
    void FreeAllValues();

    // 0x0CA82F0: look up name in m_mapParam; on a miss consult the creator registry, build the value,
    // insert it, and return it; return 0 if the name is not registered either.
    IEEParameter* GetOrCreate(const LString& name);

    // 0x0CA4240: the parameter stored under name; NULL for an empty name. The name must be present
    // (the original dereferences the end iterator otherwise).
    IEEParameter* FindParameter(const LString& name);

    // 0x0CA39F0: let every stored parameter recompute its value (IEEParameter::Evaluate(this)).
    void EvaluateParameters();

    // 0x0CA56C0: the value of the parameter stored under name (IEEParameter::GetValue), NULL if none.
    void* GetValue(const char* name);

    // 0x0CBE4F0: the value of the parameter stored under name, created when missing (the name must be
    // a registered parameter type).
    void* GetOrCreateValue(const char* name);

public:
    // vptr occupies +0x00.
    int                   m_nFrameCount;  // +0x04 - frames of the effect (programs size their frame tables)
    SEETypeRegistry*      m_pRegistry;    // +0x08 - the type registry
    LMap<LString, IEEParameter*>::Type m_mapParam;   // +0x0C - name -> effect parameter
};

C_ASSERT(sizeof(LMap<LString, IEEParameter*>::Type) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(CEEGlobalData, m_nFrameCount) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CEEGlobalData, m_pRegistry) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CEEGlobalData, m_mapParam) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(CEEGlobalData) == (sizeof(void*) == 8 ? 40 : 0x18));

class IEESaveArchive;
class CJArchiveFm;

// 0x0CA45F0: the frame count, the parameter count, then every parameter's name and value.
IEESaveArchive& operator<<(IEESaveArchive& archive, CEEGlobalData& globalData);

// 0x0CA85F0: the frame count, then the parameters (created by name, their values read).
CJArchiveFm& operator>>(CJArchiveFm& archive, CEEGlobalData& globalData);
