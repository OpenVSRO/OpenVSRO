#pragma once

#include <windows.h>
#include <d3d9.h>       // D3DMATERIAL9

// SDebugDrawDevice: a minimal typed view of the object behind the debug-draw global g_pDebugDrawDevice
// (0x011116B4). Its class is not known: the only writer of the global is the dead setter 0xBBB6B0, so
// no object is ever installed in the shipped client and no RTTI can be followed. The debug-draw
// helpers (0xBBB6D0..0xBBD9xx, all dead except SetEmissiveMaterialColor) call slot 6 with a
// D3DMATERIAL9 / matrix block, slot 7 with a 24-byte block and slot 9 to draw. Only slot 6 is modelled.
struct SDebugDrawDevice
{
    struct Vtbl
    {
        void* reserved_00_05[6];                                                          // slots 0..5
        // slot 6 (+0x18): set the material of the next draws.
        void (__thiscall* SetMaterial)(SDebugDrawDevice* pDevice, const D3DMATERIAL9* pMaterial);
    };
    const Vtbl* vfptr;   // +0x00
};
