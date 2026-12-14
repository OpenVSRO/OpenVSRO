#pragma once
#include <windows.h>
#include <stddef.h>

#include "SCameraVecTrack.h"
#include "SCameraScalarTrack.h"

// CCameraWorking (vftable 0xD81A90, sole slot the virtual dtor; object extent 0x118, allocated with a
// plain operator new) — a camera keyframe animator. It holds one position track and four scalar tracks
// (three of them angle channels, the fourth a distance/FOV channel). Each track is a Catmull-Rom spline
// over its own pooled key vector; Evaluate samples a track at a time value, remembering the last segment.
// The tracks are SCameraVecTrack / SCameraScalarTrack (own files; SEnvironmentRecord uses them too).

class CCameraWorking
{
public:
    // 0x4E6C40: build the five tracks, set the angle unwrapper on scalar tracks 0..2, then Reset().
    CCameraWorking();

    // 0x4E6D10 (sole vftable slot via the scalar deleting dtor 0x4E6E10): the key vectors tear down.
    virtual ~CCameraWorking();

    // 0x4E6630: clear every track's keys and reset the sampled state (region ids are left untouched).
    void Reset();

    // 0x7834E0: shift every position keyframe by an offset (the sampled pos is not updated until the next
    // Advance). Caller: CGInterface::OffsetCameraPosition.
    void OffsetPositions(const float* offset);

    // 0x4E67B0 (index name AddCameraKey): a key of all five tracks at fTime (pTrack: pitch, yaw, roll,
    // distance); the duration becomes the last key time of track 0. The first position key also sets
    // the sampled state. Returns the position key's index.
    int AddKey(float fTime, const float* pPosition, const float* pTrack);
    // 0x4E68C0 (index AddCameraKeyRegionAdjusted): AddKey with pPosition (relative to the region
    // wRegionId) moved to baseRegionId's coordinates first (1920 units per sector of difference).
    int AddKeyInRegion(float fTime, WORD wRegionId, const float* pPosition, const float* pTrack);
    // 0x4E5BF0 (index name UpdateCameraPath): advance the time by fSeconds (wrapping when looping, else
    // stopping at the duration) and sample every track; the position is then carried into the region it
    // lies in (regionId) when the base region is a field region.
    void Advance(float fSeconds);

public:
    SCameraVecTrack    posTrack;         // +0x04
    SCameraScalarTrack scalarTrack[4];   // +0x38 / 0x64 / 0x90 / 0xBC
    float              curTime;          // +0xE8
    BYTE               loop;             // +0xEC
    float              duration;         // +0xF0
    WORD               baseRegionId;     // +0xF4
    float              pos[3];           // +0xF8  sampled position
    float              trackValue[4];    // +0x104 sampled scalar channels (default {0,0,0,10})
    WORD               regionId;         // +0x114 low byte = x sector, high byte = z sector
};

C_ASSERT(offsetof(CCameraWorking, posTrack) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CCameraWorking, scalarTrack) == (sizeof(void*) == 8 ? 80 : 0x38));
C_ASSERT(offsetof(CCameraWorking, curTime) == (sizeof(void*) == 8 ? 336 : 0xE8));
C_ASSERT(offsetof(CCameraWorking, loop) == (sizeof(void*) == 8 ? 340 : 0xEC));
C_ASSERT(offsetof(CCameraWorking, duration) == (sizeof(void*) == 8 ? 344 : 0xF0));
C_ASSERT(offsetof(CCameraWorking, baseRegionId) == (sizeof(void*) == 8 ? 348 : 0xF4));
C_ASSERT(offsetof(CCameraWorking, pos) == (sizeof(void*) == 8 ? 352 : 0xF8));
C_ASSERT(offsetof(CCameraWorking, trackValue) == (sizeof(void*) == 8 ? 364 : 0x104));
C_ASSERT(offsetof(CCameraWorking, regionId) == (sizeof(void*) == 8 ? 380 : 0x114));
C_ASSERT(sizeof(CCameraWorking) == (sizeof(void*) == 8 ? 384 : 0x118));
