#pragma once

#include <windows.h>
#include <stddef.h>      // offsetof
#include <d3d9.h>        // D3DDEVTYPE, D3DCAPS9
#include "gfx/gfxmainframe/ArrayList.h"   // CArrayList (ported)

// D3DDeviceInfo (RTTI .?AUD3DDeviceInfo@@, struct, vftable 0xE0A1F0, 1 slot). sizeof 0x140, no base.
// One (adapter, device-type) pair of the DirectX 9 SDK sample framework (d3denumeration): the device
// caps plus the list of valid device-combos found for it. Built by CD3DEnumeration::EnumerateDevices,
// which inlines the (vptr-only) constructor and then assigns pDeviceComboList and the scalars. Plain
// new/delete (no pool); class/member names as in the SDK framework, the client's copy added a virtual
// destructor. Obj in D3DDeviceInfo.cpp (ctor 0xBB27B0, dtor body 0xBB2BC0, scalar deleting dtor
// 0xBB2C20).
struct D3DDeviceInfo
{
    // 0xBB27B0: install the vftable only (never called directly -- inlined by EnumerateDevices, which
    // then stores the device-combo list and fills the scalars). Leaves every field uninitialised.
    D3DDeviceInfo();

    // body 0xBB2BC0 (scalar deleting dtor 0xBB2C20, slot 0): delete each owned D3DDeviceCombo through
    // its virtual destructor, then delete the list. AL_REFERENCE does not own the elements -- the
    // destructor does.
    virtual ~D3DDeviceInfo();

    UINT        AdapterOrdinal;     // +0x004 = adapter->AdapterOrdinal
    D3DDEVTYPE  DeviceType;         // +0x008 HAL=1, SW=3, REF=2 (enumerated in that order)
    D3DCAPS9    Caps;               // +0x00C filled by IDirect3D9::GetDeviceCaps
    CArrayList* pDeviceComboList;   // +0x13C AL_REFERENCE, owns D3DDeviceCombo* (deleted by the dtor)
};

C_ASSERT(sizeof(D3DCAPS9) == 0x130);
C_ASSERT(offsetof(D3DDeviceInfo, AdapterOrdinal) == (sizeof(void*) == 8 ? 8 : 0x004));
C_ASSERT(offsetof(D3DDeviceInfo, DeviceType) == (sizeof(void*) == 8 ? 12 : 0x008));
C_ASSERT(offsetof(D3DDeviceInfo, Caps) == (sizeof(void*) == 8 ? 16 : 0x00C));
C_ASSERT(offsetof(D3DDeviceInfo, pDeviceComboList) == (sizeof(void*) == 8 ? 320 : 0x13C));
C_ASSERT(sizeof(D3DDeviceInfo) == (sizeof(void*) == 8 ? 328 : 0x140));
