#include "CCameraSlid.h"

#include <math.h>

#include "SGFXCamera.h"

namespace
{
    // 2pi and pi as the floats the original compares and subtracts with.
    const double kTwoPi = 6.2831854820251465;
    const double kPi    = 3.1415927410125732;

    // The angle brought into 0..2pi (the quotient is truncated, one less for a negative angle).
    float WrapAngle(float fAngle)
    {
        int nTurns = (int)(fAngle / kTwoPi);
        if ( fAngle < 0.0 )
            --nTurns;
        return (float)(fAngle - kTwoPi * (double)nTurns);
    }
}

// 0x004DE880
CCameraSlid::CCameraSlid()
{
    // The compiler installs the vftable; the body zeroes the byte, dword, three x87 floats and the
    // +0x28 byte exactly as the original (which interleaves the vptr store among the float zeroes).
    m_bTurning  = 0;
    m_pCamera = NULL;
    m_byTurnFlags = 0;
    m_fPitchStep = 0.0f;
    m_fYawStep = 0.0f;
    m_float20 = 0.0f;
}

// 0x004DE7C0 (scalar deleting destructor 0x004DE8C0 frees through j__free when flags bit 0 is set)
CCameraSlid::~CCameraSlid()
{
    // Reset the vftable only; no field cleanup and no free in the non-deleting destructor.
}

// 0x004DEAC0
bool CCameraSlid::SetTurnTargetYawPitch(float fFromX, float /*fFromY*/, float fFromZ, float fToX,
                                        float /*fToY*/, float fToZ, float fTargetPitch, DWORD dwDuration)
{
    float fDeltaX = fToX - fFromX;
    float fDeltaZ = fToZ - fFromZ;
    m_pCamera->fYaw = WrapAngle(m_pCamera->fYaw);
    m_fTargetYaw = WrapAngle((float)atan2((double)fDeltaX, (double)fDeltaZ));
    m_fTargetPitch = fTargetPitch;
    if ( m_pCamera->fYaw != m_fTargetYaw )
    {
        m_byTurnFlags |= 2;
        float fStep = (float)(NormalizeAngleDelta(&m_pCamera->fYaw, &m_fTargetYaw) / ((double)m_dwStepUnit * 5.0));
        m_fYawStep = (float)(fStep * (double)dwDuration);
    }
    if ( fTargetPitch != 0.0f )
    {
        m_byTurnFlags |= 1;
        float fStep = (float)(NormalizeAngleDelta(&m_pCamera->fPitch, &m_fTargetPitch) / ((double)m_dwStepUnit * 5.0));
        m_fPitchStep = (float)(fStep * (double)dwDuration);
    }
    m_bTurning = 1;
    return true;
}

// 0x004DE7D0
float __stdcall NormalizeAngleDelta(float* pFrom, float* pTo)
{
    double dDelta = *pTo - *pFrom;
    if ( dDelta <= kPi )
    {
        if ( dDelta < -kPi )
            *pFrom = (float)(*pFrom - kTwoPi);
    }
    else
    {
        *pTo = (float)(*pTo - kTwoPi);
    }
    return (float)(*pTo - *pFrom);
}

// 0x004DEDD0
bool CCameraSlid::UpdateTurn()
{
    if ( m_byTurnFlags & 1 )
    {
        if ( fabs(m_fPitchStep) <= fabs(m_fTargetPitch - m_pCamera->fPitch) )
        {
            m_pCamera->fPitch += m_fPitchStep;
        }
        else
        {
            m_pCamera->fPitch = m_fTargetPitch;
            m_fPitchStep = 0.0f;
            m_byTurnFlags &= ~1;
        }
    }
    if ( m_byTurnFlags & 2 )
    {
        if ( fabs(m_fYawStep) <= fabs(m_fTargetYaw - m_pCamera->fYaw) )
        {
            m_pCamera->fYaw += m_fYawStep;
        }
        else
        {
            m_pCamera->fYaw = m_fTargetYaw;
            m_fYawStep = 0.0f;
            m_byTurnFlags &= ~2;
        }
    }
    m_bTurning = m_byTurnFlags != 0;
    return m_bTurning != 0;
}
