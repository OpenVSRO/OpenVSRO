#include "DebugDraw.h"
#include <string.h>     // memset

// 0x011116B4
SDebugDrawDevice* g_pDebugDrawDevice = NULL;

// 0xBBB6F0
void SetEmissiveMaterialColor(float fRed, float fGreen, float fBlue)
{
    D3DMATERIAL9 material;
    memset(&material, 0, sizeof(material));
    material.Emissive.r = fRed;
    material.Emissive.g = fGreen;
    material.Emissive.b = fBlue;
    // g_pDebugDrawDevice is never set (its setter 0xBBB6B0 is dead): without it the call is skipped
    // (the original dereferences NULL whenever one of SWorld's debug overlays is switched on).
    if (g_pDebugDrawDevice)
        g_pDebugDrawDevice->vfptr->SetMaterial(g_pDebugDrawDevice, &material);
}
