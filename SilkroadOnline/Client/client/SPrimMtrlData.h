#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3d9.h>            // D3DMATERIAL9
#include "BSLib/PoolStl.h"   // LString
#include "SPrimMtrlTexture.h"

class CJArchiveFm;

// One material record of a .bmt material set (CPrimMtrl +0x10): the D3D material colours, the material
// name, the render flags (CObjRenderer MTRL_*) and the texture. Its destructor (0xBF8ED0) frees the two
// strings.
struct SPrimMtrlData
{
    // Inlined in the CPrimMtrl constructor 0xBF8F80: only the power and the flags are defaulted; the colours
    // stay unset until the record is read.
    SPrimMtrlData()
        : dwFlags(0)
    {
        material.Power = 0.5f;
    }

    D3DMATERIAL9     material;   // +0x00  Diffuse / Ambient / Specular / Emissive / Power
    LString          name;       // +0x44  the material name (CPrimMtrl::GetName)
    DWORD            dwFlags;    // +0x60  MTRL_* render flags
    SPrimMtrlTexture texture;    // +0x64
};
C_ASSERT(offsetof(SPrimMtrlData, name) == (sizeof(void*) == 8 ? 72 : 0x44));
C_ASSERT(offsetof(SPrimMtrlData, dwFlags) == (sizeof(void*) == 8 ? 104 : 0x60));
C_ASSERT(offsetof(SPrimMtrlData, texture) == (sizeof(void*) == 8 ? 112 : 0x64));
C_ASSERT(sizeof(SPrimMtrlData) == (sizeof(void*) == 8 ? 160 : 0x8C));

// 0xBF9270 (cdecl, index ReadMaterialData): read one .bmt material record -- name, then the ambient,
// diffuse, specular and emissive colours (in that file order), the power, the flags and the texture part.
// Returns the archive.
CJArchiveFm& operator>>(CJArchiveFm& ar, SPrimMtrlData& data);
// 0xBF8970 (cdecl, index WriteMaterialRecord): write the record in the order operator>> reads it.
CJArchiveFm& operator<<(CJArchiveFm& ar, const SPrimMtrlData& data);
