#include "Landscape/MapEngine/SWorldSlotArray.h"
#include <math.h>     // floor, ceil
#include <stdlib.h>   // free
#include <string.h>   // memset
#include <new>        // operator new

namespace
{
    // 0xA41C20: the near-plane outcode of a clip-space point (0x10: z at or behind 0).
    const int kOutcodeNear = 0x10;
    int GetNearOutcode(const D3DXVECTOR4& v)
    {
        return v.z > 0.0f ? 0 : kOutcodeNear;
    }

    // 0xA41C40: the segment clipped to the near plane; false when both ends are behind it.
    bool ClipSegmentToNearPlane(D3DXVECTOR4* pFrom, D3DXVECTOR4* pTo)
    {
        int nFrom = GetNearOutcode(*pFrom);
        int nTo = GetNearOutcode(*pTo);
        if ( !(nFrom | nTo) )
            return true;
        if ( nFrom & nTo )
            return false;

        D3DXVECTOR4 vDelta = *pTo - *pFrom;
        if ( nFrom & kOutcodeNear )
        {
            float fT = -pFrom->z / vDelta.z;
            pFrom->x = fT * vDelta.x + pFrom->x;
            pFrom->y = fT * vDelta.y + pFrom->y;
            pFrom->z = vDelta.z * fT + pFrom->z;
            pFrom->w = fT * vDelta.w + pFrom->w;
            return true;
        }
        if ( nTo & kOutcodeNear )
        {
            // The far end moves to the cut at z = 0, w interpolated too (the original takes the
            // parameter from the far end and sets w to the near end's z plus the z step).
            float fT = -pFrom->z / vDelta.z;
            pTo->x = fT * vDelta.x + pFrom->x;
            pTo->y = fT * vDelta.y + pFrom->y;
            pTo->z = fT * vDelta.z + pFrom->z;
            pTo->w = fT * vDelta.w + pFrom->w;
        }
        return true;
    }

    // 0xA41D40: a clip-space point to the fWidth x fHeight viewport (x, y; z and w kept).
    void ProjectToViewport(D3DXVECTOR4* pPoint, float fWidth, float fHeight)
    {
        float fRcpW = 1.0f / pPoint->w;
        float fX = pPoint->x * fRcpW;
        pPoint->x = (float)((fX + 1.0) * fWidth * 0.5);
        float fY = fRcpW * pPoint->y;
        pPoint->y = (float)((fY + 1.0) * fHeight * 0.5);
    }

    // 0xA41730 / 0xA417A0 (integer bit tricks on the float): floor and ceiling.
    int FloorToInt(float fValue)
    {
        return (int)floor(fValue);
    }
    int CeilToInt(float fValue)
    {
        return (int)ceil(fValue);
    }

    // The common setup of the two rasters: the ends ordered by x, clipped to the columns 0 .. nWidth - 1;
    // the first / last column covered (pixel centres), the y at the first and its step. False when the
    // segment misses the buffer (bTouchLastColumn: a segment starting on the last column still counts).
    struct SSegmentSpan
    {
        int     nFirst;
        int     nLast;
        float   fY;
        float   fSlope;
    };
    bool GetSegmentSpan(int nWidth, float fX0, float fY0, float fX1, float fY1, bool bTouchLastColumn,
                        SSegmentSpan* pSpan)
    {
        if ( fX1 < fX0 )
        {
            float fSwap = fX0; fX0 = fX1; fX1 = fSwap;
            fSwap = fY0; fY0 = fY1; fY1 = fSwap;
        }
        if ( fX1 < 0.0f )
            return false;
        double dLastColumn = (double)(unsigned int)(nWidth - 1);
        if ( bTouchLastColumn ? dLastColumn < fX0 : !(dLastColumn > fX0) )
            return false;

        float fSlope = (fY1 - fY0) / (fX1 - fX0);
        if ( fX0 < 0.0f )
        {
            fY0 = fY0 - fX0 * fSlope;
            fX0 = 0.0f;
        }
        float fMaxX = (float)((double)nWidth - 1.0);
        if ( fMaxX < fX1 )
            fX1 = fMaxX;
        pSpan->nLast = FloorToInt(fX1 - 0.5f);
        pSpan->nFirst = CeilToInt(fX0 - 0.5f);
        pSpan->fY = fY0;
        pSpan->fSlope = fSlope;
        return true;
    }
}

// 0x9EFB60
void SWorldSlotArray::Reset(int nNewWidth, int nNewHeight)
{
    nHeight = nNewHeight;
    float* pfOld = pfHorizon;
    nWidth = nNewWidth;
    if ( pfOld )
        free(pfOld);   // operator new (malloc) below
    pfHorizon = static_cast<float*>(operator new(sizeof(float) * nWidth));
    memset(pfHorizon, 0, sizeof(float) * nWidth);
}

// 0xA41820
int SWorldSlotArray::TestSegmentOccluded(float fX0, float fY0, float fX1, float fY1)
{
    SSegmentSpan span;
    if ( !GetSegmentSpan(nWidth, fX0, fY0, fX1, fY1, true, &span) )
        return 1;
    if ( span.nFirst > span.nLast )
        return 1;
    float fY = span.fY;
    for ( int nColumn = span.nFirst; pfHorizon[nColumn] >= fY; )
    {
        ++nColumn;
        fY = fY + span.fSlope;
        if ( nColumn > span.nLast )
            return 1;
    }
    return 0;
}

// 0xA419A0 (the column loop unrolled by four in the original)
void SWorldSlotArray::RasterizeSegment(float fX0, float fY0, float fX1, float fY1)
{
    SSegmentSpan span;
    if ( !GetSegmentSpan(nWidth, fX0, fY0, fX1, fY1, false, &span) )
        return;
    float fY = span.fY;
    for ( int nColumn = span.nFirst; nColumn <= span.nLast; ++nColumn )
    {
        if ( fY > pfHorizon[nColumn] )
            pfHorizon[nColumn] = ( (double)nHeight <= fY ) ? 9.9999997e37f : fY;
        fY = fY + span.fSlope;
    }
}

// 0xA41E20
BOOL SWorldSlotArray::TestClippedHorizonSegment(D3DXVECTOR4 vFrom, D3DXVECTOR4 vTo, float fWidth, float fHeight)
{
    if ( !ClipSegmentToNearPlane(&vFrom, &vTo) )
        return TRUE;
    ProjectToViewport(&vFrom, fWidth, fHeight);
    ProjectToViewport(&vTo, fWidth, fHeight);
    return TestSegmentOccluded(vFrom.x, vFrom.y, vTo.x, vTo.y) == 1;
}

// 0xA41DA0
void SWorldSlotArray::AccumulateClippedHorizonSegment(D3DXVECTOR4 vFrom, D3DXVECTOR4 vTo, float fWidth, float fHeight)
{
    if ( !ClipSegmentToNearPlane(&vFrom, &vTo) )
        return;
    ProjectToViewport(&vFrom, fWidth, fHeight);
    ProjectToViewport(&vTo, fWidth, fHeight);
    RasterizeSegment(vFrom.x, vFrom.y, vTo.x, vTo.y);
}
