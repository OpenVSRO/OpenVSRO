#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LString / LVector : the client's pooled string / vector

class CJArchiveFm;

// GeoSubBlock (no RTTI / non-polymorphic, sizeof 0x3C): a collision / occluder sub-mesh embedded at
// CPrimMesh+0x13C. A name plus a vertex list and a triangle (index) list, read from the ".bms" stream
// right after the main geometry when the file carries a "has geometry" flag of 1. ctor 0xC1AB90,
// dtor 0xC16620, reader 0xC19F90 (index name ReadNavigationMesh; its only caller is ReadMeshData).
// There is no writer in the binary.

// One collision vertex (stride 12 in the stream: ar.Read(&m_verts[0], 12 * n)).
struct GeoVec3
{
    float x;   // +0x00
    float y;   // +0x04
    float z;   // +0x08
};
C_ASSERT(sizeof(GeoVec3) == 12);

// One collision triangle: three 16-bit vertex indices (stride 6; pack-safe, three WORDs are 6 bytes).
struct GeoTriangle
{
    unsigned short a;   // +0x00
    unsigned short b;   // +0x02
    unsigned short c;   // +0x04
};
C_ASSERT(sizeof(GeoTriangle) == 6);

class GeoSubBlock
{
public:
    // 0xC1AB90: default member construction (empty name capacity 15, both vectors empty). The original's
    // body is the inlined LString/LVector default ctors, so an implicit ctor reproduces it.
    GeoSubBlock() {}

    // 0xC16620: free the triangle buffer, then the vertex buffer, then tidy the LString. Pure member
    // teardown; the implicit dtor re-inlines it in member-reverse order.
    ~GeoSubBlock() {}

    // 0xC19F90 (original __cdecl(archive, this); index name ReadNavigationMesh). Read the name, the
    // vertex list (count + 12 bytes each) and the triangle list (count + 6 bytes each). Returns the
    // archive. The 12-byte resize fill is uninitialised stack in the original (overwritten by Read).
    CJArchiveFm& Read(CJArchiveFm& ar);

public:
    LString                     m_name;    // +0x00  pooled narrow name (0x1C)
    LVector<GeoVec3>::Type      m_verts;   // +0x1C  collision vertices (proxy +0x1C, first +0x20; stride 12)
    LVector<GeoTriangle>::Type  m_tris;    // +0x2C  collision triangles (proxy +0x2C, first +0x30; stride 6)
};

C_ASSERT(sizeof(GeoSubBlock) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(offsetof(GeoSubBlock, m_verts) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(GeoSubBlock, m_tris) == (sizeof(void*) == 8 ? 56 : 0x2C));
