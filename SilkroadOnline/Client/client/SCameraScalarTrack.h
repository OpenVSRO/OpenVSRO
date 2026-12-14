#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LVector<T>::Type
#include "CatmullRomSpline.h"
#include "SScalarKey.h"

class CJArchiveFm;

// Scalar track (0x2C; no RTTI, the name is ours): a scalar Catmull-Rom spline over a vector of
// SScalarKey. Users: CCameraWorking and SEnvironmentRecord (its constructor calls the out-of-line copy
// 0xA1BA90 of the constructor).
struct SCameraScalarTrack
{
    // 0x4E6AB0 / 0xA1BA90 (copy without the sampler argument) / init 0x4E6320: empty keys, pfnPrepare
    // none, pfnInterpolate = the scalar sampler.
    SCameraScalarTrack();

    // 0x4E5770: sample the spline at time t (clamped outside the range). Returns a pointer to result.
    const float* Evaluate(float t);

    // 0x4E4770: evaluate one segment (seg = the left key index), optionally running pfnPrepare first.
    const float* EvaluateSegment(float alpha, int seg);

    // 0x4E6170 (index name InsertFloatKey): insert the key (*pValue, t) before the first key later than
    // t. Returns its index.
    int InsertKey(float t, const float* pValue);

    // 0xA19DD0 (index SerializeTrackVector; SEnvironmentRecord::Serialize): writing, the key count and
    // the keys; reading, the keys replaced by the count read.
    void Serialize(CJArchiveFm& ar);

    float                      m_initMinusOne;   // +0x00  = -1.0f
    float                      m_initZero0;      // +0x04
    float                      m_initZero1;      // +0x08
    PFN_CamKeyPrepare          pfnPrepare;       // +0x0C
    PFN_CamKeyInterp           pfnInterpolate;   // +0x10
    LVector<SScalarKey>::Type  keys;             // +0x14
    int                        cursor;           // +0x24
    float                      result;           // +0x28
};

C_ASSERT(offsetof(SCameraScalarTrack, m_initZero0)     == 0x04);
C_ASSERT(offsetof(SCameraScalarTrack, m_initZero1)     == 0x08);
C_ASSERT(offsetof(SCameraScalarTrack, pfnPrepare) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(SCameraScalarTrack, pfnInterpolate) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(SCameraScalarTrack, keys) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SCameraScalarTrack, cursor) == (sizeof(void*) == 8 ? 56 : 0x24));
C_ASSERT(offsetof(SCameraScalarTrack, result) == (sizeof(void*) == 8 ? 60 : 0x28));
C_ASSERT(sizeof(SCameraScalarTrack) == (sizeof(void*) == 8 ? 64 : 0x2C));
