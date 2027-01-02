#pragma once

#include <windows.h>
#include <d3d9types.h>      // D3DVERTEXELEMENT9
#include <d3d11.h>
#include <map>
#include <string>

// The D3D11 counterpart of CVertexShader: one permutation of the two mesh shaders CObjRendererVS
// assembles from the data pack (shader\vss0.c, shader\vss2.c, vs.1.1), rewritten in HLSL. It is used
// with CD3D11StateMgr::SetVertexShader; the constants are the original's registers
// (SetVertexShaderConstantF), and the fixed-function pixel pipeline follows it. Not used by the game
// yet (CVertexShader still creates the D3D9 shaders).
class CD3D11VertexShader
{
public:
    // The values of CObjRendererVS's permutation key.
    enum Technique { kStatic, kSkinned, kLightmap, kTechniques };
    enum Light { kDirectional, kPointLight, kNoLight, kLights };
    enum TexCoord { kTexture0, kSphereMap, kMultiTexture, kAnimated0, kAnimated1, kAnimated1Reverse, kTexCoords };
    enum Fog { kLinear, kLinearHeight, kExp, kExpHeight, kNoFog, kFogs };

    // The constant registers: the 256 of vs.1.1, and the bones software skinning puts after them.
    enum { kRegisters = 800 };

    // Compiled on first use. NULL for values out of range. texCoord is ignored for kLightmap.
    static CD3D11VertexShader* Create(ID3D11Device* device, int technique, int light, int texCoord, int fog);
    void Release();

    // NULL when the compilation failed.
    ID3D11VertexShader* Shader();
    // The layout of a vertex declaration (without D3DDECL_END) for this shader; NULL when the
    // declaration lacks an input of the shader or has a type it does not take.
    ID3D11InputLayout* InputLayout(const D3DVERTEXELEMENT9* elements, UINT count);

private:
    CD3D11VertexShader();
    ~CD3D11VertexShader();
    CD3D11VertexShader(const CD3D11VertexShader&);              // not defined
    CD3D11VertexShader& operator=(const CD3D11VertexShader&);   // not defined

    ID3D11Device* m_device;
    ID3D11VertexShader* m_shader;
    ID3DBlob* m_code;
    int m_technique, m_light, m_texCoord, m_fog;
    std::map<std::string, ID3D11InputLayout*> m_layouts;
};
