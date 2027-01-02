#pragma once

#include <windows.h>

#include "client/renderer/GfxTypes.h"

// SMaterialTextureSource (no RTTI; name ours): the object behind a CRTGeometry material override (the payload
// of m_materialOverrides, stored as a DWORD by SetMaterialPairOverride 0xC3F880 / CCompoundObj slot 65).
// Typed-vtable view of the one slot CRTGeometry::GetMaterialTexture calls. Never constructed.
struct SMaterialTextureSource
{
    struct Vtbl
    {
        void* reserved_00;                                                              // slot 0
        void* reserved_01;                                                              // slot 1
        // slot 2 (+0x08): the texture to use for the material, NULL for none (the material's own).
        GfxBaseTexture* (__thiscall* GetTexture)(SMaterialTextureSource* pSource);
    };
    const Vtbl* vfptr;   // +0x00

private:
    SMaterialTextureSource();   // a view only
};
