#pragma once

#include <windows.h>
#include <stddef.h>
#include <mmsystem.h>       // WAVEFORMATEX, LPWAVEFORMATEX (dsound.h; WIN32_LEAN_AND_MEAN drops it)
#include <dsound.h>        // IDirectSound8
#include <d3dx9math.h>     // D3DXVECTOR3

// IDxSound (RTTI .?AVIDxSound@@, vftable 0xE0BD14). The abstract sound-engine interface behind
// CDxSound. sizeof 4 (vptr only). Slot 0 is the (concrete) destructor; slots 1..5 are pure in the
// base vtable (__purecall). DxSound.cpp.
class IDxSound
{
public:
    virtual ~IDxSound() {}                                                             // slot 0
    virtual BOOL Create(HWND hWnd, DWORD dwCoopLevel, int nRateCode,
                        WORD wBitsPerSample, WORD wChannels, float fDistanceFactor) = 0; // slot 1
    virtual void Release() = 0;                                                        // slot 2
    virtual void SetDistanceRange(float fMin, float fMax) = 0;                         // slot 3
    virtual void SetListenerTransform(const D3DXVECTOR3* pPos, D3DXVECTOR3* pFront,
                                      D3DXVECTOR3* pUp) = 0;                            // slot 4
    virtual IDirectSound8* GetDirectSound() = 0;                                       // slot 5
};

C_ASSERT(sizeof(IDxSound) == (sizeof(void*) == 8 ? 8 : 4));
