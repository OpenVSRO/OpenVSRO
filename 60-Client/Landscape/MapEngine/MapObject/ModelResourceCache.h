#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"   // LString

class ICompoundObj;

// The model instances of the effects and animated objects (free cdecl functions next to the SWorld cache
// code; the index names them AcquireModelResource / ReleaseModelResource). The first user of a model file
// gets the cached model of g_World.m_resourceCache itself; every further user (and a user of a retired
// cache entry) gets a fresh instance from SWorld::LoadObjectModel, which goes back to the resource manager
// on release.

// 0x9EF2F0: the model of *pPath (LoadObjectModel's dwOption / bPrepare while the cache loads it); NULL
// when it cannot be loaded.
ICompoundObj* AnimInstance_Acquire(LString* pPath, DWORD dwOption, int bPrepare);
// 0x9EF0C0: release the model pAnim of the cache key *pKey (NULL: the model's own cache key); an instance
// that is not the cached model itself is destroyed by the resource manager.
void AnimInstance_Release(ICompoundObj* pAnim, LString* pKey);
