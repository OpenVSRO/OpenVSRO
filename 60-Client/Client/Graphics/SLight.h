#pragma once

#include <windows.h>    // C_ASSERT
#include <stddef.h>     // offsetof
#include <d3d9.h>       // D3DLIGHT9
#include <d3dx9math.h>  // D3DXVECTOR3
#include "BSLib/PoolStl.h"  // LString

// SLight: a point light of a dungeon block (CRTDunBlock::m_Lights, 92-byte elements; read by
// CRTDunBlock::Load, found by CRTDunBlock::FindNearestLight 0xC6AC70, slot 9). BuildPointLight
// (0xC68640) turns it into the runtime D3DLIGHT9 (pLight). The compiler-generated copy / destroy of
// the element are 0xC6B5F0 / 0xC6B360.
struct SLight
{
    // 0xBBE6E0: the name empty, no runtime light yet (the other members are left as they are).
    SLight() : pLight(NULL) {}

    LString         strName;        // +0x00
    D3DXVECTOR3     vPosition;      // +0x1C FindNearestLight's distance; D3DLIGHT9::Position
    D3DXVECTOR3     vDiffuse;       // +0x28 D3DLIGHT9::Diffuse (r, g, b)
    D3DXVECTOR3     vAmbient;       // +0x34 D3DLIGHT9::Ambient (r, g, b)
    D3DXVECTOR3     vSpecular;      // +0x40 D3DLIGHT9::Specular (r, g, b)
    float           afAttenuation[3]; // +0x4C D3DLIGHT9::Attenuation0 / 1 / 2
    D3DLIGHT9*      pLight;         // +0x58 the runtime light (from the light pool 0x1114780; SWorld::DrawDungeonWorld hands it to the characters' models)
};
C_ASSERT(offsetof(SLight, vPosition)     == 0x1C);
C_ASSERT(offsetof(SLight, vDiffuse)      == 0x28);
C_ASSERT(offsetof(SLight, vSpecular)     == 0x40);
C_ASSERT(offsetof(SLight, afAttenuation) == 0x4C);
C_ASSERT(offsetof(SLight, pLight)        == 0x58);
C_ASSERT(sizeof(SLight) == 0x5C);
