#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"       // LList<T>::Type
#include "IScreenDistortion.h"
#include "SDistortionVertex.h"
#include "SDistortionEffect.h"

// CScreenDistortion (RTTI .?AVCScreenDistortion@@, vtable 0xE0B034, 6 slots). A full-screen heat-haze /
// ripple post-effect: it keeps a grid of screen vertices and a list of active ripples, and each frame
// redraws the grid with warped texture coordinates sampling the scene texture. Owns only CPU arrays
// (no D3D buffers). sizeof 0x28. One class per file. Source: objengine/ScreenDistortion.cpp.
class CScreenDistortion : public IScreenDistortion
{
public:
    // 0xBC7810: zero the array/size fields, default-construct the effect list.
    CScreenDistortion();
    // 0xBC72D0: non-virtual (no vtable slot). Free the buffers and clear the list.
    ~CScreenDistortion();

    virtual void CreateGrid(int nVCountLine);                                 // slot 0 (0xBC6D90)
    virtual void RenderDistortions(int dt, IDirect3DTexture9* pSceneTex);     // slot 1 (0xBC79B0)
    virtual bool IsActive();                                                  // slot 2 (0xBC6C30)
    virtual void SetScreenSize(int cx, int cy);                               // slot 3 (0xBC6AB0)
    virtual void AddWorldDistortion(DWORD dwDuration, const D3DXVECTOR3* pPos,
                                    float fRadius, float fStrength);          // slot 4 (0xBC7C00)
    virtual void AddScreenDistortion(DWORD dwDuration, int nX, int nY,
                                     float fRadius, float fStrength);         // slot 5 (0xBC7C80)

    // 0xBC6A80: free m_pVs / m_pIndices and null them (the original does not null them).
    void ReleaseBuffers();
    // 0xBC6AD0: the index array.
    WORD* GetIndices() const;

private:
    // 0xBC73D0: advance and draw one effect; returns true once it has expired.
    bool RenderEffect(int dt, SDistortionEffect* pFx, const float* pViewProj);

public:
    SDistortionVertex* m_pVs;          // +0x04  grid vertices (operator new, freed with free)
    WORD*              m_pIndices;      // +0x08  16-bit triangle-list indices
    int                m_nVCountLine;   // +0x0C  grid vertices per side
    int                m_nFaceCount;    // +0x10  triangles = 2*(n-1)^2
    int                m_nScreenW;      // +0x14
    int                m_nScreenH;      // +0x18
    LList<SDistortionEffect>::Type m_listEffects;  // +0x1C (0x0C) active ripples
};

C_ASSERT(sizeof(LList<SDistortionEffect>::Type) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(sizeof(CScreenDistortion) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(offsetof(CScreenDistortion, m_pVs) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CScreenDistortion, m_pIndices) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CScreenDistortion, m_nVCountLine) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CScreenDistortion, m_nFaceCount) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(CScreenDistortion, m_nScreenW) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(CScreenDistortion, m_nScreenH) == (sizeof(void*) == 8 ? 36 : 0x18));
C_ASSERT(offsetof(CScreenDistortion, m_listEffects) == (sizeof(void*) == 8 ? 40 : 0x1C));

// 0xBBDDD0: the only creator - allocate, construct, build the grid, return as the interface.
IScreenDistortion* CreateScreenDistortion(int nVCountLine);
