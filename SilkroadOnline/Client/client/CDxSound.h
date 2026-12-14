#pragma once

#include <windows.h>
#include <stddef.h>
#include <mmsystem.h>       // WAVEFORMATEX, LPWAVEFORMATEX (dsound.h; WIN32_LEAN_AND_MEAN drops it)
#include <dsound.h>
#include <d3dx9math.h>
#include "IDxSound.h"
#include "CDx3DSoundListener.h"
#include "SDxListenerPose.h"

// CDxSound (RTTI .?AVCDxSound@@ : IDxSound, vftable 0xE0BDC0). DxSound.cpp. sizeof 0xE8. The concrete
// DirectSound8 engine: owns the IDirectSound8 device, an embedded 3D listener, and a cached listener
// pose. Allocated only by CResourceMgr::CreateDxSound (operator new 0xE8). All six IDxSound slots are
// overridden; no new virtuals are added.
class CDxSound : public IDxSound
{
public:
    // 0xBF7AC0.
    CDxSound();
    // 0xBF7C20 (+ 0xBF7D40 scalar-deleting thunk, slot 0).
    virtual ~CDxSound();

    // 0xBF81B0 (slot 1).
    virtual BOOL Create(HWND hWnd, DWORD dwCoopLevel, int nRateCode,
                        WORD wBitsPerSample, WORD wChannels, float fDistanceFactor);
    // 0xBF7840 (slot 2).
    virtual void Release();
    // 0xBF79F0 (slot 3).
    virtual void SetDistanceRange(float fMin, float fMax);
    // 0xBF7B40 (slot 4).
    virtual void SetListenerTransform(const D3DXVECTOR3* pPos, D3DXVECTOR3* pFront, D3DXVECTOR3* pUp);
    // 0xBF7B30 (slot 5).
    virtual IDirectSound8* GetDirectSound();

    // 0xBF7890: create a primary buffer and query its IDirectSound3DListener (used by the listener).
    BOOL Get3DListenerInterface(IDirectSound3DListener8** ppListener);

    // 0xBF7980 (adjustor thunk into 0xC5AA40): commit the listener's deferred 3D settings; TRUE when
    // the listener exists and the commit succeeded. CGlobalObj::AdvanceFrameClock runs it each frame.
    BOOL CommitDeferredSettings()   { return m_listener.CommitDeferredSettings(); }

private:
    // 0xBF7FF0: set the primary buffer to a PCM format derived from the rate code.
    BOOL SetPrimaryBufferFormat(int nRateCode, WORD wBitsPerSample, WORD wChannels);

    // Dead in the original (no callers): SetListenerPosition 0xBF79B0, SetListenerOrientation
    // 0xBF7C90. Skipped per the dead-code policy.

public:
    IDirectSound8*     m_pDirectSound;    // +0x04
    CDx3DSoundListener m_listener;        // +0x08
    BYTE               m_reserved[0x44];  // +0x50 never touched by any CDxSound method (listener tail / unused)
    DWORD              m_dw94;            // +0x94 no writer found; LogDirectSoundError prints it (second)
    DWORD              m_dw98;            // +0x98 no writer found; LogDirectSoundError prints it (first)
    BYTE               m_reserved9C[0x14];// +0x9C
    SDxListenerPose    m_pose;            // +0xB0
    float              m_fDistanceMin;    // +0xE0 (not initialised by the ctor)
    float              m_fDistanceMax;    // +0xE4 (not initialised by the ctor)
};

C_ASSERT(sizeof(CDxSound) == (sizeof(void*) == 8 ? 248 : 0xE8));
C_ASSERT(offsetof(CDxSound, m_pDirectSound) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CDxSound, m_listener) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CDxSound, m_reserved) == (sizeof(void*) == 8 ? 96 : 0x50));
C_ASSERT(offsetof(CDxSound, m_dw94) == (sizeof(void*) == 8 ? 164 : 0x94));
C_ASSERT(offsetof(CDxSound, m_pose) == (sizeof(void*) == 8 ? 192 : 0xB0));
C_ASSERT(offsetof(CDxSound, m_fDistanceMin) == (sizeof(void*) == 8 ? 240 : 0xE0));
C_ASSERT(offsetof(CDxSound, m_fDistanceMax) == (sizeof(void*) == 8 ? 244 : 0xE4));

// 0xBF7D60: log a DirectSound error code by its DSERR_ name ("Unknown Error" for others): "DirectSound
// Error: %s", with the audio device's two values (+0x98, +0x94) appended when g_GlobalObj has one.
void LogDirectSoundError(HRESULT hr);
