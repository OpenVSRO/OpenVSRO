#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LVector<T>::Type (the real pooled vector, 0x10 control block)
#include "CatmullRomSpline.h"
#include "SPosKey.h"

class CJArchiveFm;

// Position track (0x34; no RTTI, the name is ours): a vec3 Catmull-Rom spline over a vector of SPosKey.
// Users: CCameraWorking (the intro camera path) and SEnvironmentRecord (the day-time colour tracks of
// environment.ifo; its constructor 0xA24CD0 calls the out-of-line copy 0xA1BA30 of the constructor).
struct SCameraVecTrack
{
    // 0x4E6A40 / 0xA1BA30 (copy without the sampler argument) / init 0x4E62D0: empty keys, pfnPrepare
    // none, pfnInterpolate = the vec3 sampler.
    SCameraVecTrack();

    // 0x4E55E0: sample the spline at time t (clamped to the first/last key outside the range). Returns a
    // pointer to the cached result[3].
    const float* Evaluate(float t);

    // 0x4E4530: evaluate one segment (seg = the left key index), optionally running pfnPrepare on copies
    // of the 4 control points first. Writes result[3]; returns it.
    const float* EvaluateSegment(float alpha, int seg);

    // 0x4E6040 (index name InsertVec3Key): insert the key (pPosition, t) before the first key later than
    // t (keys of equal time keep their order). Returns its index.
    int InsertKey(float t, const float* pPosition);

    // 0xA19CE0 (index SerializeTrackVector; SEnvironmentRecord::Serialize): writing, the key count and
    // the keys; reading, the keys replaced by the count read.
    void Serialize(CJArchiveFm& ar);

    float                    m_initMinusOne;   // +0x00  = -1.0f (set by ctor; not read in dumped code)
    float                    m_initZero0;      // +0x04
    float                    m_initZero1;      // +0x08
    PFN_CamKeyPrepare        pfnPrepare;       // +0x0C  0, or the angle unwrapper on angle tracks
    PFN_CamKeyInterp         pfnInterpolate;   // +0x10  the spline sampler
    LVector<SPosKey>::Type   keys;             // +0x14  keyframes
    int                      cursor;           // +0x24  last matched key index (search hint)
    float                    result[3];        // +0x28  last evaluated position
};

C_ASSERT(offsetof(SCameraVecTrack, m_initZero0)     == 0x04);
C_ASSERT(offsetof(SCameraVecTrack, m_initZero1)     == 0x08);
C_ASSERT(offsetof(SCameraVecTrack, pfnPrepare) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(SCameraVecTrack, pfnInterpolate) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(SCameraVecTrack, keys) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SCameraVecTrack, cursor) == (sizeof(void*) == 8 ? 56 : 0x24));
C_ASSERT(offsetof(SCameraVecTrack, result) == (sizeof(void*) == 8 ? 60 : 0x28));
C_ASSERT(sizeof(SCameraVecTrack) == (sizeof(void*) == 8 ? 72 : 0x34));
