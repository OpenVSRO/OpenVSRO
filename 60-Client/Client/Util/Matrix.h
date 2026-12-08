#pragma once

#include <d3dx9math.h>

class Vector;

// Matrix (RTTI .?AVMatrix@@ as a template argument of the effect parameters and commands:
// SEEParameter<Matrix>, SEEConvertParameter<Vector,Matrix>, SEECCodeP1<Matrix>, std::n_vector<Matrix,..>;
// 0x40). The 4x4 matrix of the EasyFx library. Unlike D3DXMATRIX its default constructor makes the
// identity (every factory and every n_vector resize of the binary writes it: zeros, then 1.0 on the
// diagonal); the arithmetic is the D3DXMATRIX one.
class Matrix : public D3DXMATRIX
{
public:
    Matrix()
    {
        D3DXMatrixIdentity(this);
    }

    Matrix(const D3DXMATRIX& m)
        : D3DXMATRIX(m)
    {
    }

    // 0xC8FB10: the rotation part (the upper 3x3) set to the rotation by fAngle (radians) about the
    // axis pAxis (normalised here), clockwise looking down the axis; the rest is left alone.
    void SetRotationAxis(const Vector* pAxis, float fAngle);
};

C_ASSERT(sizeof(Matrix) == 0x40);
