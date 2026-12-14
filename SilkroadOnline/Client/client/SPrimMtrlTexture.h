#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString

class CJArchiveFm;

// The texture part of a material record (CPrimMtrl +0x74, SPrimMtrlData +0x64): the texture file name and
// the three per-texture bytes the .bmt record stores after it. The texture format word is not stored in
// the file; the constructor defaults it to 'DXT1'.
struct SPrimMtrlTexture
{
    enum { FORMAT_DXT1 = 0x31545844 };   // MAKEFOURCC('D','X','T','1')

    // Inlined in the CPrimMtrl constructor 0xBF8F80.
    SPrimMtrlTexture()
        : field1C(1.0f), field20(0), field21(0), bAbsolutePath(0), dwFormat(FORMAT_DXT1)
    {
    }

    LString path;          // +0x00  texture file name (relative to the material set's directory unless bAbsolutePath)
    float   field1C;       // +0x1C  ctor 1.0; read from the record
    BYTE    field20;       // +0x20  read from the record
    BYTE    field21;       // +0x21  read from the record
    BYTE    bAbsolutePath; // +0x22  1: path is used as is (CPrimMtrl::LoadTexture)
    BYTE    _pad23;        // +0x23
    DWORD   dwFormat;      // +0x24  'DXT1' (ctor; not part of the record)
};
C_ASSERT(offsetof(SPrimMtrlTexture, field1C) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SPrimMtrlTexture, bAbsolutePath) == (sizeof(void*) == 8 ? 38 : 0x22));
C_ASSERT(offsetof(SPrimMtrlTexture, dwFormat) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(sizeof(SPrimMtrlTexture) == (sizeof(void*) == 8 ? 48 : 0x28));

// 0xBF91B0 (cdecl, index ReadTextureInfo): read the texture part of a .bmt material record -- the path
// string, the float and the three bytes. Returns the archive.
CJArchiveFm& operator>>(CJArchiveFm& ar, SPrimMtrlTexture& texture);
// 0xBF88A0 (cdecl): write the texture part in the order operator>> reads it.
CJArchiveFm& operator<<(CJArchiveFm& ar, const SPrimMtrlTexture& texture);
