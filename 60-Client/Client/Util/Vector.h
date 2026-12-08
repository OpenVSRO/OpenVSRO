#pragma once

#include <d3dx9math.h>

// Vector (RTTI .?AVVector@@ as a template argument of the effect parameters and blends:
// SEEParameter<Vector>, CEEBlend<Vector,defblend<Vector> >, std::n_vector<Vector,..>; 0x0C). The 3D
// vector of the EasyFx library. The binary has no member functions of its own: the default
// constructor leaves the components uninitialised (the parameter factories and the n_vector resizes
// never write them), the arithmetic is the D3DXVECTOR3 one (the weighted sum of the blends, 0xC87E20).
class Vector : public D3DXVECTOR3
{
public:
    Vector()
    {
    }

    Vector(float fx, float fy, float fz)
        : D3DXVECTOR3(fx, fy, fz)
    {
    }

    Vector(const D3DXVECTOR3& v)
        : D3DXVECTOR3(v)
    {
    }
};

C_ASSERT(sizeof(Vector) == 0x0C);
