#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3d9.h>            // IDirect3DTexture9
#include "BSLib/PoolStl.h"   // LString
#include "client/CSubPrim.h" // base (ported)
#include "SPrimMtrlData.h"   // the material record

class CPrimTexture;

// CPrimMtrl (RTTI .?AVCPrimMtrl@@, vftable 0xE0C058, 4 slots) : public CSubPrim. sizeof 0x9C.
//
// One material of a material-set primitive (CPrimMtrlSet::m_elements). Source compiland: objengine
// PrimMtrlSet.cpp. Allocated from the format-0 node pool (0x1113208, CPrim::CreatePrimByFormat 0 ->
// 0xBC52B0). It holds the material record read from the .bmt file and the texture primitive (cache kind
// 4) named by the record. The base contributes the format word (+0x04, 0x10000 here) and the owner
// pointer (+0x08, the CPrimMtrlSet).
class CPrimMtrl : public CSubPrim
{
public:
    // 0xBF8F80: CSubPrim() runs first; the record's strings construct empty, power 0.5, flags 0, texture
    // float 1.0, format 'DXT1'; no texture yet; format word 0x10000.
    CPrimMtrl();

    // body 0xBF9000 (scalar deleting dtor 0xBF9070, slot 0): Release(), then the record and the base are
    // torn down by the compiler-emitted member/base destruction.
    virtual ~CPrimMtrl();

    // slot 1 (0xBF93D0): store the owner, read the record from the archive, load the texture. Returns 1
    // (a failed texture load is not reported).
    virtual int Load(void* pArchive, void* pOwner);

    // slot 2 (0xBF8FF0): the material name.
    virtual const LString* GetName();

    // slot 3 (0xBF84D0): drop the texture primitive's reference.
    virtual void Release();

    // 0xBF8280 (inline accessor): the texture's device texture, NULL without a texture.
    IDirect3DTexture9* GetTexture();

    // 0xBF82A0: TRUE when there is no texture or its device texture has finished loading.
    BOOL IsTextureReady();

    // 0xBF9090: acquire the texture primitive named by the record (relative to the material set's
    // directory unless the record marks the path absolute). 1 when there is no texture name or the texture
    // was acquired, else 0.
    int LoadTexture();

public:
    CPrimTexture*  m_pTexture;   // +0x0C  the texture primitive (cache kind 4), NULL without one
    SPrimMtrlData  m_data;       // +0x10  the material record
};

C_ASSERT(offsetof(CPrimMtrl, m_pTexture) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CPrimMtrl, m_data) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(sizeof(CPrimMtrl) == (sizeof(void*) == 8 ? 192 : 0x9C));
