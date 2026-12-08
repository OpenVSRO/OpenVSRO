#pragma once

// SCellTexCoordVertex: one vertex of a block cell's texture-coordinate buffer
// (SWorld::m_apCellTexCoordBuffer[cell z][cell x]; no RTTI, the name is ours). D3DFVF_TEX1, 8 bytes:
// stream 1 of the terrain modulation pass (SWorld::m_pTerrainModulationDeclaration: TEXCOORD0), the
// block's place in its region's texture. SWorld::OnDeviceCreated (0x9EFC60) fills the 289 vertices in
// the order of SWorld::s_awGridVertexRemap.

#include <windows.h>
#include <d3d9.h>

struct SCellTexCoordVertex
{
    enum { FVF = D3DFVF_TEX1 };

    float fU;       // +0x00 (cell x * 16 + grid column) / 96, squeezed to 1/1024 .. 1 - 1/1024
    float fV;       // +0x04 (cell z * 16 + grid row) / 96
};

C_ASSERT(FIELD_OFFSET(SCellTexCoordVertex, fV) == 0x04);
C_ASSERT(sizeof(SCellTexCoordVertex) == 8);
