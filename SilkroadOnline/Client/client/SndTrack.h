#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"           // LString
#include "EngineCommon/MemPool.h"    // CMemPool

class CJArchiveFm;
class CPrimSound;
struct SPrimSoundDesc;

// SndTrack (RTTI name of its pool: .?AV?$CMemPool@...USndTrack@@; source objengine\IResModData.cpp).
// One sound of a sound set: an id, the sound primitive (kind 5, held with one resource-manager reference)
// and a name. Pooled in g_poolSndTrack (1000 per block).
struct SndTrack
{
    // The pool constructs it empty: id 0, no sound, empty name.
    SndTrack();
    // 0xC5F1B0: give the sound reference back to the resource manager; the name member frees its buffer.
    ~SndTrack();

    // 0xC5AD30: the DirectSound volume (attenuation) of the sound. (Named SetPlaybackMode in the index.)
    void SetAttenuation(LONG lVolume);
    // 0xC5AD50: the 3D minimum / maximum distance of the sound.
    void SetDistanceRange(float fMinDistance, float fMaxDistance);

    // 0xC60000: a DWORD "has sound" flag, then (with a sound) its lower-cased resource key, the id and
    // the name, each string as a length plus bytes. Returns 1.
    int Save(CJArchiveFm* pArchive) const;
    // 0xC614B0: read what Save wrote and acquire the sound (primitive kind 5, loaded with pDesc) from the
    // resource manager; 0 when the flag is not 1 or the acquire fails.
    int Load(CJArchiveFm* pArchive, SPrimSoundDesc* pDesc);
    // 0xC60290: with a sound in pSource, copy its id and name and acquire the same sound again.
    void CopyFrom(const SndTrack* pSource);

    int         m_id;        // +0x00 saved after the key
    CPrimSound* m_pSound;    // +0x04 the sound primitive (0 outside the editor tools)
    LString     m_name;      // +0x08
};

C_ASSERT(offsetof(SndTrack, m_id)     == 0x00);
C_ASSERT(offsetof(SndTrack, m_pSound) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SndTrack, m_name) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(sizeof(SndTrack) == (sizeof(void*) == 8 ? 48 : 0x24));

// 0x1114678 (static initialiser 0xD7A7E0)
extern CMemPool<0x5330303032330000ui64, SndTrack, 1000, 1> g_poolSndTrack;
