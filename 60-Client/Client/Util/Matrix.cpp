#include "Matrix.h"

#include <math.h>

#include "Vector.h"

// 0xC8FB10
void Matrix::SetRotationAxis(const Vector* pAxis, float fAngle)
{
    float fLength = sqrtf(pAxis->x * pAxis->x + pAxis->y * pAxis->y + pAxis->z * pAxis->z);
    float fX = pAxis->x / fLength;
    float fY = pAxis->y / fLength;
    float fZ = pAxis->z / fLength;
    float fCos = cosf(-fAngle);
    float fSin = sinf(-fAngle);
    float fOneMinusCos = 1.0f - fCos;

    _11 = fX * fX * fOneMinusCos + fCos;
    _12 = fX * fY * fOneMinusCos - fZ * fSin;
    _13 = fX * fZ * fOneMinusCos + fY * fSin;
    _21 = fX * fY * fOneMinusCos + fZ * fSin;
    _22 = fY * fY * fOneMinusCos + fCos;
    _23 = fY * fZ * fOneMinusCos - fX * fSin;
    _31 = fX * fZ * fOneMinusCos - fY * fSin;
    _32 = fY * fZ * fOneMinusCos + fX * fSin;
    _33 = fZ * fZ * fOneMinusCos + fCos;
}
