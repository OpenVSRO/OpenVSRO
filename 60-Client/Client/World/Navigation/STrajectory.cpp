#include "STrajectory.h"
#include <math.h>        // sin, cos, sqrt
#include <stdlib.h>      // rand

namespace
{
    const DWORD TURN_STRAIGHT_AFTER_MS  = 2200;     // past dwDelay: fly straight at the target
    const DWORD FORCE_ARRIVAL_AFTER_MS  = 3500;     // past dwDelay: the flight ends at the target
    const float TURN_ACCELERATION       = 78.4f;    // per second, times fSpeed
    const float HOMING_ACCELERATION     = 392.0f;
    const float HOMING_ALIGNED_DOT      = 0.93f;    // closer than this the flight goes straight

    D3DXVECTOR3 ToD3DX(const Vector3& v)
    {
        return D3DXVECTOR3(v.x, v.y, v.z);
    }

    void Store(Vector3* pOut, const D3DXVECTOR3& v)
    {
        pOut->x = v.x;
        pOut->y = v.y;
        pOut->z = v.z;
    }
}

// 0x9EAA60
STrajectory::STrajectory()
{
    vVelocity.x = 0.0f;
    fSpeed = 1.0f;
    vVelocity.y = 0.0f;
    vVelocity.z = 0.0f;
    dwState = STATE_DONE;
    dwElapsed = 0;
    dwDelay = 0;
}

// 0x9EAAA0
void STrajectory::Initialize(const Vector3* pFrom, const Vector3* pTo, float fAngle, float fVelocityScale,
                             float fSpeedScale)
{
    vPos = *pFrom;
    // The direction away from the target in the X-Z plane, turned by fAngle.
    // BUG(CL-2044): the second line of the rotation uses the already rotated x.
    D3DXVECTOR3 vDirection(pFrom->x - pTo->x, 0.0f, pFrom->z - pTo->z);
    const float fSin = (float)sin(fAngle);
    const float fCos = (float)cos(fAngle);
    vDirection.x = vDirection.z * fSin + vDirection.x * fCos;
    vDirection.z = -fSin * vDirection.x + fCos * vDirection.z;
    vDirection.y = 0.0f;
    D3DXVec3Normalize(&vDirection, &vDirection);   // Vector3::Normalize 0x410CD0
    vDirection.y = (float)((double)(rand() % 400) / 1000.0 + 0.1f);
    D3DXVec3Normalize(&vDirection, &vDirection);
    const float fLaunchSpeed = (float)((double)(rand() % 25) + 50.0);
    Store(&vVelocity, vDirection * fLaunchSpeed * fVelocityScale);
    vTarget = *pTo;
    dwElapsed = 0;
    dwState = STATE_LAUNCH;
    dwDelay = rand() % 800;
    fSpeed = (float)(((double)(rand() % 400) / 1000.0 + 0.9f) * fSpeedScale);
}

// 0x9EAC50
int STrajectory::Update(DWORD dwElapsedMs)
{
    if ( dwState == STATE_DONE )
        return 0;
    if ( !dwElapsedMs )
        return 1;
    dwElapsed += dwElapsedMs;

    D3DXVECTOR3 vToTarget = ToD3DX(vTarget) - ToD3DX(vPos);
    const float fDistance = (float)sqrt(vToTarget.y * vToTarget.y + vToTarget.x * vToTarget.x
                                        + vToTarget.z * vToTarget.z);
    if ( fDistance == 0.0f )
    {
        dwState = STATE_DONE;
        return 0;
    }
    const D3DXVECTOR3 vDirection = vToTarget / fDistance;

    bool bStraight = false;
    if ( dwElapsed > dwDelay + TURN_STRAIGHT_AFTER_MS )
    {
        const D3DXVECTOR3 vVelocityNow = ToD3DX(vVelocity);
        const float fCurrentSpeed = D3DXVec3Length(&vVelocityNow);   // Vector3::Length 0x4109F0
        dwState = STATE_HOMING;
        bStraight = true;
        Store(&vVelocity, vDirection * fCurrentSpeed);
    }
    if ( dwElapsed > dwDelay + FORCE_ARRIVAL_AFTER_MS )
    {
        vPos = vTarget;
        dwState = STATE_DONE;
    }
    const float fSeconds = (float)((double)dwElapsedMs / 1000.0);

    if ( dwState == STATE_LAUNCH )
    {
        if ( dwElapsed >= dwDelay )
            dwState = STATE_TURN;
        return 1;
    }
    if ( dwState == STATE_TURN )
    {
        D3DXVECTOR3 vHeading = ToD3DX(vVelocity);
        D3DXVec3Normalize(&vHeading, &vHeading);
        if ( fSpeed * 0.5f < D3DXVec3Dot(&vHeading, &vDirection) )
            dwState = STATE_HOMING;
        const float fAcceleration = fSpeed * TURN_ACCELERATION * fSeconds;
        Store(&vVelocity, ToD3DX(vVelocity) + vDirection * fAcceleration);
        Store(&vPos, ToD3DX(vPos) + ToD3DX(vVelocity) * fSeconds);
        return 1;
    }
    if ( dwState != STATE_HOMING )
        return 1;

    const float fAcceleration = fSpeed * HOMING_ACCELERATION * fSeconds;
    Store(&vVelocity, ToD3DX(vVelocity) + vDirection * fAcceleration);
    const D3DXVECTOR3 vVelocityNow = ToD3DX(vVelocity);
    const float fCurrentSpeed = D3DXVec3Length(&vVelocityNow);
    // Half the current heading, half the target direction.
    D3DXVECTOR3 vHeading = (vVelocityNow / fCurrentSpeed) * 0.5f + vDirection * 0.5f;
    D3DXVec3Normalize(&vHeading, &vHeading);
    bool bMove = false;
    if ( !bStraight )
    {
        if ( D3DXVec3Dot(&vHeading, &vDirection) <= HOMING_ALIGNED_DOT )
            bMove = true;
        else
            vHeading = vDirection;
    }
    if ( !bMove && fCurrentSpeed * fSeconds >= fDistance )
    {
        vPos = vTarget;
        dwState = STATE_DONE;
        return 1;
    }
    Store(&vVelocity, vHeading * fCurrentSpeed);
    Store(&vPos, ToD3DX(vPos) + ToD3DX(vVelocity) * fSeconds);
    return 1;
}

// 0x9EB080
void STrajectory::Translate(const D3DXVECTOR3* pOffset)
{
    vPos.x += pOffset->x;
    vPos.y += pOffset->y;
    vPos.z += pOffset->z;
    vTarget.x += pOffset->x;
    vTarget.y += pOffset->y;
    vTarget.z += pOffset->z;
}
