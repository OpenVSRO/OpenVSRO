#pragma once

#include <windows.h>
#include <stddef.h>
#include <mmsystem.h>       // WAVEFORMATEX, LPWAVEFORMATEX (dsound.h; WIN32_LEAN_AND_MEAN drops it)
#include <dsound.h>        // DS3DLISTENER, IDirectSound3DListener8
#include <d3dx9math.h>     // D3DXVECTOR3

class CDxSound;            // CDxSound.h (creates the listener from its primary buffer)

// CDx3DSoundListener (RTTI vftable 0xE0DF48, Dx3DSoundListener.cpp). Embedded in CDxSound at +8.
// Partial port: only the fields CDxSound touches are modelled (true sizeof is undetermined but the
// used extent is 0x48, which is exactly what CDxSound's layout requires between +8 and +0x50). It
// wraps the primary buffer's IDirectSound3DListener8 and mirrors its parameters in m_params. A vptr
// sits at +0 (slot 0 = the scalar-deleting destructor); the other methods are invoked directly by
// CDxSound, never dispatched through this vtable.
class CDx3DSoundListener
{
public:
    // 0xC5AA10: install the vftable, clear m_p3DListener (m_params left uninitialised).
    CDx3DSoundListener();
    // 0xC5ABE0 (+ 0xC5ACB0 scalar-deleting thunk): Release().
    virtual ~CDx3DSoundListener();

    // 0xC5AA20: release and drop the 3D-listener interface.
    void Release();
    // 0xC5AA60: mirror the position into m_params and forward to the interface.
    void SetPosition(const D3DXVECTOR3* pPos, DWORD dwApply);
    // 0xC5AB40: mirror the orientation into m_params and forward to the interface.
    void SetOrientation(const D3DXVECTOR3* pFront, const D3DXVECTOR3* pTop, DWORD dwApply);
    // 0xC5ABF0: obtain the 3D listener from the owning CDxSound and seed its parameters.
    BOOL Create(CDxSound* pDxSound);
    // 0xC5AA40: IDirectSound3DListener8::CommitDeferredSettings; TRUE only with a listener and DS_OK.
    BOOL CommitDeferredSettings();

    DS3DLISTENER             m_params;        // +0x04 cached listener parameters (dwSize 0x40)
    IDirectSound3DListener8* m_p3DListener;   // +0x44 the DirectSound 3D listener (NULL when absent)
};

C_ASSERT(sizeof(CDx3DSoundListener) == (sizeof(void*) == 8 ? 80 : 0x48));
C_ASSERT(offsetof(CDx3DSoundListener, m_params) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CDx3DSoundListener, m_p3DListener) == (sizeof(void*) == 8 ? 72 : 0x44));
