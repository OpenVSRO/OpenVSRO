#pragma once

#include <windows.h>

#include "BSLib/PoolStl.h"                      // LString, LMap
#include "CEFGlobal.h"
#include "IEasyFxSystem.h"
#include "Landscape/MapEngine/SRefCache.h"

class CEFStoredEffect;

// CEFSystem (RTTI .?AVCEFSystem@@, bases IEasyFxSystem (+0) and CEFGlobal (+4); vftables 0xE0ED18
// (6 slots) / 0xE0ED34 (CEFGlobal's: the deleting destructor 0xC90700); sizeof 8). The EasyFx library
// as the game sees it: the one instance g_EFSystem (0x01119E14, static initializer 0xD7B480) is handed
// out by InitializeEasyFx. It has no members of its own - the state of the library is in globals (the
// pools of the runtime objects, the effect-file and resource caches, the camera matrices).
//
// VTABLE (IEasyFxSystem, declaration order == slot order):
//   0 RestoreDeviceObjects 0xC8E800   1 InvalidateDeviceObjects 0xC8E810   2 CreateEffect 0xC9F5D0
//   3 SetViewMatrix 0xC908B0          4 SetProjectionMatrix 0xC908D0       5 Shutdown 0xC9A900
class CEFSystem : public IEasyFxSystem, public CEFGlobal
{
public:
    // 0xC906A0: no effect file manager yet; the random table filled.
    CEFSystem();
    // 0xC9BB00: Shutdown (the static destructor 0xD7EEC0 runs it again after ShutdownEasyFx).
    virtual ~CEFSystem();

    // 0xC8E800 (thunk to CreateEFDeviceObjects 0xCB1740)
    virtual void RestoreDeviceObjects();
    // 0xC8E810 (thunk to ReleaseEFDeviceObjects 0xCB0F60)
    virtual void InvalidateDeviceObjects();
    // 0xC9F5D0: the stored effect of the file (cached by name), a new running effect of it.
    virtual bool CreateEffect(const LString* pPath, IEasyFxEffect** ppEffect);
    // 0xC908B0
    virtual void SetViewMatrix(const D3DXMATRIX* pView);
    // 0xC908D0
    virtual void SetProjectionMatrix(const D3DXMATRIX* pProjection);
    // 0xC9A900: release every running effect, evict the retired cache entries, empty the pools of the
    // runtime objects and drop the particle shader.
    virtual void Shutdown();
};

C_ASSERT(sizeof(CEFSystem) == (sizeof(void*) == 8 ? 16 : 8));

// 0x01119E14
extern CEFSystem g_EFSystem;

// 0x01119E7C: the loaded effect files by file name (128 kept unreferenced; constructor 0xC9CC20, static
// initializer 0xD7B570 with the callbacks 0xC94730 / 0xC8F920).
extern SRefCache<LString, CEFStoredEffect*> g_EFStoredEffectCache;
// 0x01119E70: the file name of every cached effect file (for the release).
extern LMap<CEFStoredEffect*, LString>::Type g_EFStoredEffectNames;

// 0xCAD200: one reference of the effect file less (CEFEffect::Release); a file left without references
// is retired in the cache.
void ReleaseEFStoredEffect(CEFStoredEffect* pStored);

// 0x01114FF0 / 0x01119E10: the 5000 random values in [0, 1] of the effect programs and the cursor of
// the last one drawn.
extern float g_afEFRandom[5000];
extern int   g_nEFRandomCursor;

// 0xC877C0: the next value of the random table, in [0, 1].
float EFRandomFloat01();
// 0xC877F0: the next value of the random table mapped to [-1, 1].
float EFRandomFloatSigned();
