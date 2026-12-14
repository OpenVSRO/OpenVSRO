#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3d9.h>     // real DX9 COM interfaces: IDirect3D9, IDirect3DDevice9, D3DPRESENT_PARAMETERS, D3DCAPS9

// CDDJD3D (RTTI .?AVCDDJD3D@@, vftable 0x00E08960). Root class, no base. A tiny stack helper that owns
// a throwaway IDirect3D9 + IDirect3DDevice9 pair for one-off texture work in the CDDJ load helpers.
// True sizeof is 0x10 (the "1332" figure in older notes is wrong - it conflated this with a caller's
// stack frame). Three virtual slots: [0] scalar deleting destructor, [1] OnLostDevice, [2] OnResetDevice.
class CDDJD3D
{
public:
    // 0x00B8DA00: null the two COM pointers and the lost-device flag.
    CDDJD3D();
    // 0x00B8DA20 (scalar deleting destructor 0x00B8E060, vslot 0): release the device then the D3D object.
    virtual ~CDDJD3D();

    // 0x00B8DC00 (vslot 1): empty overridable hook, returns 0.
    virtual int OnLostDevice();
    // 0x00B8DC10 (vslot 2): empty overridable hook, returns 0.
    virtual int OnResetDevice();

    // 0x00B8DA60: create a D3D9 object and a HAL device bound to hWnd; returns TRUE on success.
    int CreateDevice(HWND hWnd);
    // 0x00B8DB60: recover a lost device via TestCooperativeLevel/Reset; returns TRUE.
    int RestoreLostDevice();

public:
    // +0x00 vfptr
    IDirect3D9*       m_pD3D;         // +0x04
    IDirect3DDevice9* m_pDevice;      // +0x08
    DWORD             m_bDeviceLost;  // +0x0C  (BOOL-like DWORD; ctor sets 0, never set nonzero in-class)
};

C_ASSERT(sizeof(CDDJD3D) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(CDDJD3D, m_pD3D) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CDDJD3D, m_pDevice) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CDDJD3D, m_bDeviceLost) == (sizeof(void*) == 8 ? 24 : 0x0C));

// Non-members: the following addresses were swept into the original "CDDJD3D" list but belong to other
// classes and are owned elsewhere in the index - do NOT re-add them here:
//   0xB8DC20 CDDJMem::AllocateBuffer; 0xB8DC70/DC80/DC90/DCA0/DCD0/DDB0/DCE0/DDC0/DF20 CDDJFile members.
