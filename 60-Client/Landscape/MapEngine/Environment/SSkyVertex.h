#pragma once

// SSkyVertex: a coloured point of SAtmosphere (no RTTI, the name is ours): the horizon band's vertices
// and the stars, 16 bytes (D3DFVF_XYZ | D3DFVF_DIFFUSE as the vertex buffers take them).

#include <windows.h>
#include <d3d9.h>        // D3DCOLOR
#include <d3dx9math.h>   // D3DXVECTOR3

#pragma pack(push, 1)

struct SSkyVertex
{
    D3DXVECTOR3 vPosition;  // +0x00
    D3DCOLOR    color;      // +0x0C
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SSkyVertex, color) == 0x0C);
C_ASSERT(sizeof(SSkyVertex) == 16);
