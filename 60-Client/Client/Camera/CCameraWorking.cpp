#include "CCameraWorking.h"

// The side of a region in world units (Advance carries the position across the region edges).
static const float kRegionSize = 1920.0f;

// ---------------- CCameraWorking ----------------

// 0x4E6C40
CCameraWorking::CCameraWorking()
{
    // The three angle channels (0..2) get the short-arc unwrapper; channel 3 (distance/FOV) does not.
    scalarTrack[0].pfnPrepare = UnwrapAngleSequence4;
    scalarTrack[1].pfnPrepare = UnwrapAngleSequence4;
    scalarTrack[2].pfnPrepare = UnwrapAngleSequence4;
    baseRegionId = 0;
    regionId     = 0;
    Reset();
}

// 0x4E6D10 (scalar deleting dtor 0x4E6E10)
CCameraWorking::~CCameraWorking()
{
    // The five key vectors tear themselves down (pool-free their storage).
}

// 0x4E6630
void CCameraWorking::Reset()
{
    posTrack.keys.clear();   // erase(begin,end): drops the keys, keeps the capacity
    posTrack.cursor = 0;
    for ( int i = 0; i < 4; ++i )
    {
        scalarTrack[i].keys.clear();
        scalarTrack[i].cursor = 0;
    }
    pos[0] = pos[1] = pos[2] = 0.0f;
    trackValue[0] = trackValue[1] = trackValue[2] = 0.0f;
    trackValue[3] = 10.0f;
    curTime  = 0.0f;
    loop     = 0;
    duration = 0.0f;
    // baseRegionId and regionId are intentionally left untouched.
}

// 0x7834E0
void CCameraWorking::OffsetPositions(const float* offset)
{
    for ( LVector<SPosKey>::Type::iterator it = posTrack.keys.begin();
          it != posTrack.keys.end(); ++it )
    {
        it->x += offset[0];
        it->y += offset[1];
        it->z += offset[2];
    }
}

// 0x4E67B0
int CCameraWorking::AddKey(float fTime, const float* pPosition, const float* pTrack)
{
    for ( int i = 0; i < 4; ++i )
        scalarTrack[i].InsertKey(fTime, &pTrack[i]);
    duration = scalarTrack[0].keys.empty() ? 0.0f : scalarTrack[0].keys.back().time;
    if ( posTrack.keys.empty() )
    {
        pos[0] = pPosition[0];
        pos[1] = pPosition[1];
        pos[2] = pPosition[2];
        for ( int i = 0; i < 4; ++i )
            trackValue[i] = pTrack[i];
    }
    return posTrack.InsertKey(fTime, pPosition);
}

// 0x4E68C0
int CCameraWorking::AddKeyInRegion(float fTime, WORD wRegionId, const float* pPosition, const float* pTrack)
{
    float position[3] = { pPosition[0], pPosition[1], pPosition[2] };
    if ( baseRegionId != wRegionId )
    {
        const int nDeltaX = (int)LOBYTE(wRegionId) - (int)LOBYTE(baseRegionId);
        const int nDeltaZ = (int)HIBYTE(wRegionId) - (int)HIBYTE(baseRegionId);
        position[0] = (float)nDeltaX * kRegionSize + position[0];
        position[2] = kRegionSize * (float)nDeltaZ + position[2];
    }
    return AddKey(fTime, position, pTrack);
}

// 0x4E5BF0
void CCameraWorking::Advance(float fSeconds)
{
    curTime += fSeconds;
    if ( duration < curTime )
    {
        if ( loop )
        {
            do
                curTime -= duration;
            while ( duration < curTime );
        }
        else
        {
            curTime = duration;
        }
    }

    const float* pSampled = posTrack.Evaluate(curTime);
    pos[0] = pSampled[0];
    pos[1] = pSampled[1];
    pos[2] = pSampled[2];
    for ( int i = 0; i < 4; ++i )
        trackValue[i] = *scalarTrack[i].Evaluate(curTime);

    // Carry the position into its region (x sector in the low byte, z sector in the high byte).
    regionId = baseRegionId;
    if ( regionId && !(regionId & 0x8000) )
    {
        BYTE bySectorX = LOBYTE(regionId);
        BYTE bySectorZ = HIBYTE(regionId);
        for ( ; pos[0] >= kRegionSize; pos[0] -= kRegionSize )
            ++bySectorX;
        for ( ; pos[2] >= kRegionSize; pos[2] -= kRegionSize )
            ++bySectorZ;
        for ( ; pos[0] < 0.0f; pos[0] += kRegionSize )
            --bySectorX;
        for ( ; pos[2] < 0.0f; pos[2] += kRegionSize )
            --bySectorZ;
        regionId = MAKEWORD(bySectorX, bySectorZ);
    }
}
