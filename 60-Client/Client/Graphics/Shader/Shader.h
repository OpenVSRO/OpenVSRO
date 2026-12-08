#pragma once

#include <d3dx9shader.h>   // ID3DXBuffer

// The free helpers of objengine\Shader.cpp (names ours).

// 0xC81970: assemble the vertex-shader source pSrcData (nSrcLen bytes) with D3DXAssembleShader (no
// defines, include handler or flags) into *ppShader; a failure asserts (Shader.cpp line 11). The
// D3DXAssembleShader result.
HRESULT AssembleShader(const void* pSrcData, UINT nSrcLen, ID3DXBuffer** ppShader);
