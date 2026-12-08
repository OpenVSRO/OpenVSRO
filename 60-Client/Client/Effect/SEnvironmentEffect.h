#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3

// SEnvironmentEffect: one "#section env" row of textdata\skilleffect.txt (ReadEnvironmentEffectRecord
// 0xA98F90), filed by name in GlobalEffectManager.cpp's environment table (0x0110ABD4). Its implicit
// copy constructor is 0xA79AE0. No RTTI; name ours; the column meanings are not recovered.
struct SEnvironmentEffect
{
    enum { VECTOR_COUNT = 12, VALUE_COUNT = 6 };

    D3DXVECTOR3 avVector[VECTOR_COUNT];   // +0x00 "x,y,z" columns; "none": (-1, -1, -1)
    float       afValue[VALUE_COUNT];     // +0x90
};
C_ASSERT(sizeof(SEnvironmentEffect) == 0xA8);
C_ASSERT(offsetof(SEnvironmentEffect, afValue) == 0x90);
