#pragma once

#include <windows.h>
#include <stddef.h>      // offsetof
#include <d3d9.h>        // D3DADAPTER_IDENTIFIER9, D3DDISPLAYMODE
#include "gfx/gfxmainframe/ArrayList.h"   // CArrayList (ported)

// D3DAdapterInfo (RTTI .?AUD3DAdapterInfo@@, struct, vftable 0xE0A1E8, 1 slot). sizeof 0x45C, no base.
// One display adapter of the DirectX 9 SDK sample framework (d3denumeration): its identifier, the list
// of acceptable display modes (sorted) and the list of D3DDeviceInfo found for it. Built by
// CD3DEnumeration::Enumerate, which inlines the (vptr-only) constructor and then assigns the two lists,
// the ordinal and the identifier. Plain new/delete (no pool); member names as in the SDK framework, the
// client's copy added a virtual destructor. Obj in D3DAdapterInfo.cpp (ctor 0xBB27A0, dtor body
// 0xBB2B30, scalar deleting dtor 0xBB2BA0).
struct D3DAdapterInfo
{
    // 0xBB27A0: install the vftable only (inlined by Enumerate, which then stores the two lists and the
    // ordinal/identifier). Leaves every field uninitialised.
    D3DAdapterInfo();

    // body 0xBB2B30 (scalar deleting dtor 0xBB2BA0, slot 0): delete the display-mode list first
    // (AL_VALUE, owns no elements), then delete each owned D3DDeviceInfo and the device list.
    virtual ~D3DAdapterInfo();

    int                    AdapterOrdinal;     // +0x004
    D3DADAPTER_IDENTIFIER9 AdapterIdentifier;  // +0x008 from IDirect3D9::GetAdapterIdentifier
    CArrayList*            pDisplayModeList;    // +0x454 AL_VALUE, 16B D3DDISPLAYMODE (qsorted)
    CArrayList*            pDeviceInfoList;     // +0x458 AL_REFERENCE, owns D3DDeviceInfo* (deleted here)
};

C_ASSERT(sizeof(D3DADAPTER_IDENTIFIER9) == (sizeof(void*) == 8 ? 0x450 : 0x44C));
C_ASSERT(offsetof(D3DAdapterInfo, AdapterOrdinal) == (sizeof(void*) == 8 ? 8 : 0x004));
C_ASSERT(offsetof(D3DAdapterInfo, AdapterIdentifier) == (sizeof(void*) == 8 ? 16 : 0x008));
C_ASSERT(offsetof(D3DAdapterInfo, pDisplayModeList) == (sizeof(void*) == 8 ? 1120 : 0x454));
C_ASSERT(offsetof(D3DAdapterInfo, pDeviceInfoList) == (sizeof(void*) == 8 ? 1128 : 0x458));
C_ASSERT(sizeof(D3DAdapterInfo) == (sizeof(void*) == 8 ? 1136 : 0x45C));
