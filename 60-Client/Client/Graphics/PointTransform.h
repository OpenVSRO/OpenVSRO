#pragma once

#include <d3dx9math.h>      // D3DXVECTOR3, D3DXMATRIX

// 0x854E30 (free, __cdecl; name ours): *pPoint transformed in place by the 4x4 row matrix with its
// translation row and no division by w (an affine D3DXVec3TransformCoord); returns pPoint. Used by the
// effect elements and renderers (CEFElement / CEFUpdater) and by the model bounding spheres.
D3DXVECTOR3* TransformPoint3Affine(D3DXVECTOR3* pPoint, const D3DXMATRIX* pMatrix);
