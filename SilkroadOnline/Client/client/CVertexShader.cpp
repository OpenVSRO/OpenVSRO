#include "client/renderer/GfxShader.h"
#include "client/CVertexShader.h"
#include "client/Shader.h"   // AssembleShader (0xC81970)

#include <d3dx9.h>              // ID3DXBuffer (shader assembly blob)

#include "CRStateMgr.h"   // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include "BSLib/PoolStl.h"      // LString (c_str / size)
#include "BSLib/BSDebug.h"      // BSAssertDialog


static const char* const s_szVertexShaderFile =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\VertexShader.cpp";

// 0xC5A710
CVertexShader::CVertexShader()
    : m_pVertexShader(NULL), m_pVertexDeclaration(NULL)
{
}

// 0xC5A7B0: release the D3D objects (the CShader base destructor then reinstates its vptr, done by the
// compiler). operator new maps to CRT malloc here, so the scalar deleting thunk frees with CRT free.
CVertexShader::~CVertexShader()
{
    Release();
}

// 0xC5A8D0 (slot 1)
void CVertexShader::Bind()
{
    g_RStateMgr.SetVertexShader(m_pVertexShader);
    // quirk: invalidate the cached FVF after setting the shader, forcing the next FVF set to re-apply.
    g_RStateMgr.m_dwFVF = CRStateMgr::kInvalidState;
    g_RStateMgr.SetVertexDeclaration(m_pVertexDeclaration);
}

// 0xC5A730 (slot 2)
void CVertexShader::Release()
{
    if (m_pVertexShader)
    {
        m_pVertexShader->Release();
        m_pVertexShader = NULL;
    }
    if (m_pVertexDeclaration)
    {
        m_pVertexDeclaration->Release();
        m_pVertexDeclaration = NULL;
    }
}

#ifdef OPENVSRO_CLIENT_RENDERER_DX11
void CVertexShader::Create(int nTechnique, int nLight, int nTexCoord, int nFog,
                           const D3DVERTEXELEMENT9* pDecl)
{
    Release();
    gfx::CreateVertexDeclaration(g_RStateMgr.m_pDevice, pDecl, &m_pVertexDeclaration);
    m_pVertexShader = CD3D11VertexShader::Create(g_RStateMgr.m_pDevice, nTechnique, nLight, nTexCoord, nFog);
    if ((!m_pVertexDeclaration || !m_pVertexShader || !m_pVertexShader->Shader()) &&
        !BSAssertDialog(76, s_szVertexShaderFile, "Failed to create vertex VertexShader"))
    {
        __debugbreak();
    }
}
#else
// 0xC5A930
void CVertexShader::Create(const LString& shaderSource, const D3DVERTEXELEMENT9* pDecl)
{
    // quirk: Release first, so a re-create is leak-free.
    Release();

    ID3DXBuffer* pShaderBlob = NULL;

    gfx::CreateVertexDeclaration(g_RStateMgr.m_pDevice, pDecl, &m_pVertexDeclaration);
    if (!m_pVertexDeclaration &&
        !BSAssertDialog(70, s_szVertexShaderFile, "m_pVertexDeclaration"))
    {
        __debugbreak();
    }

    AssembleShader(shaderSource.c_str(), static_cast<UINT>(shaderSource.size()), &pShaderBlob);

    if (g_RStateMgr.m_pDevice->CreateVertexShader(
            static_cast<const DWORD*>(pShaderBlob->GetBufferPointer()), &m_pVertexShader) &&
        !BSAssertDialog(76, s_szVertexShaderFile, "Failed to create vertex VertexShader"))
    {
        __debugbreak();
    }

    if (pShaderBlob)
    {
        pShaderBlob->Release();
    }
}
#endif
