#pragma once

#include <windows.h>
#include <stddef.h>      // offsetof
#include <d3d9.h>        // D3DDEVTYPE, D3DFORMAT
#include "gfx/gfxmainframe/ArrayList.h"   // CArrayList (ported)

// D3DDeviceCombo (RTTI .?AUD3DDeviceCombo@@, struct, vftable 0xE0A1D8, 1 slot). sizeof 0x30, no base.
// One valid adapter-format / device-type / back-buffer-format / windowed combination of the DirectX 9
// SDK sample framework (d3denumeration), carrying the depth-stencil, multisample, vertex-processing and
// present-interval options valid for it. Plain new/delete (no pool); built by
// CD3DEnumeration::EnumerateDeviceCombos, which inlines the (vptr-only) constructor and then assigns the
// six option lists. Class/member/enum names as in the SDK framework; the client's copy added a virtual
// destructor. Obj in D3DDeviceCombo.cpp (ctor 0xBB27C0, dtor body 0xBB2680, scalar deleting dtor
// 0xBB26F0). The nine other functions in the same obj range are CD3DEnumeration builders / free
// format-bit helpers, NOT members of this struct.

// Vertex-processing behaviour options (SDK VERTEXPROCESSING_TYPE); element kind of pVertexProcessingTypeList.
enum VERTEXPROCESSING_TYPE
{
    SOFTWARE_VP      = 0,
    MIXED_VP         = 1,
    HARDWARE_VP      = 2,
    PURE_HARDWARE_VP = 3,
};

// One depth-stencil / multisample pairing that the device rejects together; element kind of
// pDSMSConflictList (8 bytes).
struct DSMSConflict
{
    D3DFORMAT           DepthStencilFormat;   // +0x00
    D3DMULTISAMPLE_TYPE MultiSampleType;      // +0x04
};
C_ASSERT(sizeof(DSMSConflict) == 8);

struct D3DDeviceCombo
{
    // 0xBB27C0: install the vftable only (never called directly -- inlined by EnumerateDeviceCombos,
    // which then fills every scalar and the six lists). The scalars/lists are left uninitialised, as in
    // the original.
    D3DDeviceCombo();

    // body 0xBB2680 (scalar deleting dtor 0xBB26F0, slot 0): delete each non-NULL option list in order
    // (+0x18..+0x2C).
    virtual ~D3DDeviceCombo();

    UINT        AdapterOrdinal;              // +0x04
    D3DDEVTYPE  DeviceType;                  // +0x08
    D3DFORMAT   AdapterFormat;               // +0x0C
    D3DFORMAT   BackBufferFormat;            // +0x10
    BOOL        IsWindowed;                  // +0x14  (written as a byte; upper 3 bytes uninitialised)
    CArrayList* pDepthStencilFormatList;     // +0x18  AL_VALUE, element 4B: D3DFORMAT
    CArrayList* pMultiSampleTypeList;        // +0x1C  AL_VALUE, element 4B: D3DMULTISAMPLE_TYPE
    CArrayList* pMultiSampleQualityList;     // +0x20  AL_VALUE, element 4B: DWORD (max quality level)
    CArrayList* pDSMSConflictList;           // +0x24  AL_VALUE, element 8B: DSMSConflict
    CArrayList* pVertexProcessingTypeList;   // +0x28  AL_VALUE, element 4B: VERTEXPROCESSING_TYPE
    CArrayList* pPresentIntervalList;        // +0x2C  AL_VALUE, element 4B: UINT (present interval flag)
};

C_ASSERT(offsetof(D3DDeviceCombo, AdapterOrdinal) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(D3DDeviceCombo, DeviceType) == (sizeof(void*) == 8 ? 12 : 0x08));
C_ASSERT(offsetof(D3DDeviceCombo, AdapterFormat) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(D3DDeviceCombo, BackBufferFormat) == (sizeof(void*) == 8 ? 20 : 0x10));
C_ASSERT(offsetof(D3DDeviceCombo, IsWindowed) == (sizeof(void*) == 8 ? 24 : 0x14));
C_ASSERT(offsetof(D3DDeviceCombo, pDepthStencilFormatList) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(offsetof(D3DDeviceCombo, pMultiSampleTypeList) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(offsetof(D3DDeviceCombo, pMultiSampleQualityList) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(offsetof(D3DDeviceCombo, pDSMSConflictList) == (sizeof(void*) == 8 ? 56 : 0x24));
C_ASSERT(offsetof(D3DDeviceCombo, pVertexProcessingTypeList) == (sizeof(void*) == 8 ? 64 : 0x28));
C_ASSERT(offsetof(D3DDeviceCombo, pPresentIntervalList) == (sizeof(void*) == 8 ? 72 : 0x2C));
C_ASSERT(sizeof(D3DDeviceCombo) == (sizeof(void*) == 8 ? 80 : 0x30));
