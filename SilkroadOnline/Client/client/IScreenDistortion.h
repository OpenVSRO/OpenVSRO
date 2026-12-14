#pragma once

#include <windows.h>
#include <d3d9.h>        // IDirect3DTexture9
#include <d3dx9math.h>   // D3DXVECTOR3

// IScreenDistortion (RTTI .?AVIScreenDistortion@@, vtable 0xE0AF94, 6 slots, all __purecall). Abstract
// base of CScreenDistortion; vptr only (sizeof 4). It has NO virtual destructor - adding one would
// insert a slot 0 and shift every method - so the derived destructor stays non-virtual.
class IScreenDistortion
{
public:
    virtual void CreateGrid(int nVCountLine) = 0;                                        // slot 0
    virtual void RenderDistortions(int dt, IDirect3DTexture9* pSceneTex) = 0;            // slot 1
    virtual bool IsActive() = 0;                                                         // slot 2
    virtual void SetScreenSize(int cx, int cy) = 0;                                      // slot 3
    virtual void AddWorldDistortion(DWORD dwDuration, const D3DXVECTOR3* pPos,
                                    float fRadius, float fStrength) = 0;                 // slot 4
    virtual void AddScreenDistortion(DWORD dwDuration, int nX, int nY,
                                     float fRadius, float fStrength) = 0;                // slot 5
};

C_ASSERT(sizeof(IScreenDistortion) == (sizeof(void*) == 8 ? 8 : 4));
