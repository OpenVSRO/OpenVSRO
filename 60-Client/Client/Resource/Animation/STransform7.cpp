#include "STransform7.h"
#include <math.h>   // acos / sin

// 0xBFC120
void QuaternionSlerp(float self[4], const float other[4], float t)
{
    float cosAngle = other[0] * self[0] + other[1] * self[1] + other[2] * self[2] + other[3] * self[3];
    bool flip = false;
    if (cosAngle < 0.0f)
    {
        flip = true;          // take the shorter arc: interpolate toward -other
        cosAngle = -cosAngle;
    }

    float selfWeight;
    float otherWeight;
    if (1.0f - cosAngle >= 0.000001f)
    {
        float angle = (float)acos(cosAngle);
        float invSin = 1.0f / (float)sin(angle);
        selfWeight = (float)sin((1.0f - t) * angle) * invSin;
        otherWeight = (float)sin(angle * t) * invSin;
    }
    else
    {
        otherWeight = t;      // nearly parallel: linear blend
        selfWeight = 1.0f - t;
    }
    if (flip)
        otherWeight = -otherWeight;

    self[0] = self[0] * selfWeight + other[0] * otherWeight;
    self[1] = selfWeight * self[1] + otherWeight * other[1];
    self[2] = self[2] * selfWeight + other[2] * otherWeight;
    self[3] = otherWeight * other[3] + selfWeight * self[3];
}

// 0xBFC280
void STransform7::Interpolate(float t, const STransform7& other)
{
    trans[0] = (other.trans[0] - trans[0]) * t + trans[0];
    trans[1] = (other.trans[1] - trans[1]) * t + trans[1];
    trans[2] = (other.trans[2] - trans[2]) * t + trans[2];
    QuaternionSlerp(quat, other.quat, t);
}

// 0xC48770 (cdecl): v rotated by the unit quaternion q (q * v * conj(q)) into out (x, y, z).
static void RotateVectorByQuaternion(float out[3], const float v[3], const float q[4])
{
    const float tx = q[3] * v[0] + v[2] * q[1] - v[1] * q[2];
    const float ty = v[1] * q[3] - q[0] * v[2] + q[2] * v[0];
    const float tz = v[1] * q[0] + q[3] * v[2] - v[0] * q[1];
    const float nx = -q[0];
    const float tw = nx * v[0] - v[1] * q[1] - q[2] * v[2];
    const float ny = -q[1];
    const float nz = -q[2];
    const float w = q[3];
    out[0] = w * tx + nx * tw + nz * ty - ny * tz;
    out[1] = ny * tw - nz * tx + w * ty + nx * tz;
    out[2] = tx * ny + tw * nz - nx * ty + w * tz;
}

// 0xC48A40 (thiscall on a): the quaternion product a * b into out.
static void MultiplyQuaternion(const float a[4], float out[4], const float b[4])
{
    out[0] = b[3] * a[0] + b[0] * a[3] + b[2] * a[1] - b[1] * a[2];
    out[1] = b[1] * a[3] - b[2] * a[0] + a[1] * b[3] + a[2] * b[0];
    out[2] = b[2] * a[3] + b[1] * a[0] - a[1] * b[0] + a[2] * b[3];
    out[3] = b[3] * a[3] - b[0] * a[0] - a[1] * b[1] - b[2] * a[2];
}

// 0xC48D50
void STransform7::Compose(STransform7* pOut, const STransform7* pParent, const STransform7* pLocal)
{
    RotateVectorByQuaternion(pOut->trans, pLocal->trans, pParent->quat);   // 0xC48770
    pOut->trans[0] = pParent->trans[0] + pOut->trans[0];
    pOut->trans[1] = pParent->trans[1] + pOut->trans[1];
    pOut->trans[2] = pParent->trans[2] + pOut->trans[2];
    float product[4];
    MultiplyQuaternion(pParent->quat, product, pLocal->quat);          // 0xC48A40
    pOut->quat[0] = product[0];
    pOut->quat[1] = product[1];
    pOut->quat[2] = product[2];
    pOut->quat[3] = product[3];
}
