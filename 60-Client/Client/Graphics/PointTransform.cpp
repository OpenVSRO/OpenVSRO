#include "PointTransform.h"

// 0x854E30
D3DXVECTOR3* TransformPoint3Affine(D3DXVECTOR3* pPoint, const D3DXMATRIX* pMatrix)
{
    const D3DXMATRIX& m = *pMatrix;
    float x = pPoint->x * m._11 + pPoint->y * m._21 + pPoint->z * m._31 + m._41;
    float y = pPoint->x * m._12 + pPoint->y * m._22 + pPoint->z * m._32 + m._42;
    float z = pPoint->x * m._13 + pPoint->y * m._23 + pPoint->z * m._33 + m._43;
    pPoint->x = x;
    pPoint->y = y;
    pPoint->z = z;
    return pPoint;
}
