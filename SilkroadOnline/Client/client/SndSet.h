#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"           // LVector
#include "EngineCommon/MemPool.h"    // CMemPool
#include "SndTrack.h"

class CJArchiveFm;
struct SPrimSoundDesc;

// SndSet (RTTI name of its pool: .?AV?$CMemPool@...USndSet@@; source objengine\IResModData.cpp): the sounds
// of one animation, at most MAX_SOUND_TRACK_PER_ANI (15). Each track is owned (g_poolSndTrack). Pooled in
// g_poolSndSet (1000 per block).
struct SndSet
{
    enum { MAX_SOUND_TRACK_PER_ANI = 15 };

    // 0xC5F630: every track goes back to its pool; the vector frees its buffer.
    ~SndSet();

    // 0xC5DDA0: set the attenuation of every track. (Named SetPlaybackMode in the index.)
    void SetAttenuation(LONG lVolume);
    // 0xC5DD40: set the 3D distance range of every track.
    void SetDistanceRange(float fMinDistance, float fMaxDistance);

    // 0xC60410: the track count (asserted <= 15), then every track saved. Returns 1.
    int Save(CJArchiveFm* pArchive) const;
    // 0xC62FF0: the track count (asserted in 0..15), then that many tracks built from the pool and loaded
    // with pDesc. Returns 1.
    int Load(CJArchiveFm* pArchive, SPrimSoundDesc* pDesc);
    // 0xC63160: pSource's tracks cloned into new pooled tracks.
    void CopyFrom(const SndSet* pSource);

    LVector<SndTrack*>::Type Tracks;     // +0x00
};

C_ASSERT(offsetof(SndSet, Tracks) == 0x00);
C_ASSERT(sizeof(SndSet) == (sizeof(void*) == 8 ? 24 : 0x10));

// 0x11146D0 (static initialiser 0xD7A820)
extern CMemPool<0x5330303032340000ui64, SndSet, 1000, 1> g_poolSndSet;
