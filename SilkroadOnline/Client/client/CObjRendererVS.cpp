#include "CObjRendererVS.h"
#include <stdio.h>
#include <string.h>              // strlen
#include <intrin.h>              // __debugbreak
#include "BSLib/BSDebug.h"       // BSAssertDialog (0x49E490)
#include "CGlobalObj.h"          // g_GlobalObj (0x01112FB0): the render context
#include "CRStateMgr.h"          // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include "CFrustum.h"            // g_matrixPool64_1112F10 (the 64-byte matrix pool)
#include "CVertexShader.h"
#include "CShaderBlockManager.h"
#include "CAniMixer.h"
#include "CCompoundObj.h"
#include "ClothSimulation.h"   // UpdateMeshBlendedVertices (0xC526E0)
#include "CRTGeometry.h"
#include "CResObject.h"          // the geometry's resource: render passes, buffers, batch slots, materials
#include "CPrimMtrl.h"           // the resource materials
#include "CIBStatic.h"           // the resource's index buffers
#include "CRTSocket.h"
#include "CRTModDriver.h"
#include "CVBDynamic.h"          // m_pObjectVB: the object vertex stream of the dynamic batches
#include "CVBStatic.h"           // the resources' vertex buffers
#include <strsafe.h>             // StringCchPrintfA (last: it deprecates the unsafe CRT names)

class IFileManager;

// Unported callees of the object passes (VC2005 has no free __thiscall declaration: the receiver is the
// first parameter).

namespace
{
    const char s_szObjRendererVSFile[] = "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\ObjRendererVS.cpp";

    // SetPointLight: the point light's ambient colour is divided by this before it reaches the shader.
    const float POINT_LIGHT_COLOR_SCALE = 1.67f;

    // The shader sources (the data pack) and the #define names of the permutations.
    const char* const s_aszShaderFile[2] = { "shader\\vss0.c", "shader\\vss2.c" };
    const char* const s_aszTechnique[CObjRendererVS::TECHNIQUE_COUNT] = { "SKIN0", "SKIN2", "SKIN0" };
    const char* const s_aszLight[CObjRendererVS::LIGHT_COUNT] = { "DIRECT", "PLIGHT", "NOLIGHT" };
    const char* const s_aszTexCoord[CObjRendererVS::TEXCOORD_COUNT] =
        { "TEXTURE0", "SPEC", "MULTITEX", "TEXANI0", "TEXANI1", "TEXANI1R" };
    const char* const s_aszFog[CObjRendererVS::FOG_COUNT] =
        { "LINEAR", "LINEAR+HEIGHT", "EXP", "EXP+HEIGHT", "NO" };

    // The vertex declarations of the techniques.
    const D3DVERTEXELEMENT9 s_aStaticDecl[] =
    {
        { 0,  0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 0, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL,   0 },
        { 0, 24, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
        D3DDECL_END()
    };
    const D3DVERTEXELEMENT9 s_aSkinnedDecl[] =
    {
        { 0,  0, D3DDECLTYPE_FLOAT3,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION,     0 },
        { 0, 12, D3DDECLTYPE_FLOAT1,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDWEIGHT,  0 },
        { 0, 16, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDINDICES, 0 },
        { 0, 20, D3DDECLTYPE_FLOAT3,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL,       0 },
        { 0, 32, D3DDECLTYPE_FLOAT2,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD,     0 },
        D3DDECL_END()
    };
    const D3DVERTEXELEMENT9 s_aLightmapDecl[] =
    {
        { 0,  0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 0, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL,   0 },
        { 0, 24, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
        D3DDECL_END()
    };
    const D3DVERTEXELEMENT9* const s_apTechniqueDecl[CObjRendererVS::TECHNIQUE_COUNT] =
        { s_aStaticDecl, s_aSkinnedDecl, s_aLightmapDecl };

    void SetShaderConstant(UINT nRegister, const float* pfData, UINT nCount)
    {
        g_RStateMgr.m_pDevice->SetVertexShaderConstantF(nRegister, pfData, nCount);
    }

    // 0x410C30 (Vector3::TransformCoord): the point times the matrix, no perspective divide.
    D3DXVECTOR4 TransformPoint(const D3DXVECTOR3& v, const D3DXMATRIX& m)
    {
        return D3DXVECTOR4(v.x * m._11 + v.y * m._21 + v.z * m._31 + m._41,
                           v.x * m._12 + v.y * m._22 + v.z * m._32 + m._42,
                           v.x * m._13 + v.y * m._23 + v.z * m._33 + m._43,
                           0.0f);   // quirk: the original uploads an unset stack word as w
    }

    // Append "#define ..." built from a format to the defines of a permutation.
    void AppendDefine(LString& strDefines, const char* pszFormat, const char* pszFirst, const char* pszSecond)
    {
        char szLine[512];
        StringCchPrintfA(szLine, sizeof(szLine), pszFormat, pszFirst, pszSecond);
        strDefines.append(szLine, strlen(szLine));
    }

    // The geometries of a model (CCompoundObj slot 68, &m_geometry).
    typedef LMap<DWORD, CRTGeometry*>::Type GeometryMap;
    GeometryMap& GetGeometries(CCompoundObj* pModel)
    {
        return *static_cast<GeometryMap*>(pModel->GetGeometryStorage());
    }

    // ---- the mesh passes ----

    typedef LVector<SCRTGeometryMaterialSlotElem>::Type MaterialSlotVector;

    // A queue item's world matrix is followed by the item's blend colour (the items of the client never
    // carry a matrix, so the model's packed colour is used).
    struct SRenderItemWorld
    {
        D3DXMATRIX matWorld;         // +0x00
        D3DCOLOR   dwBlendColor;     // +0x40
    };
    C_ASSERT(offsetof(SRenderItemWorld, dwBlendColor) == 0x40);

    // The material records of a resource are D3DMATERIAL9 from their diffuse colour on (SetMaterial).
    const D3DMATERIAL9* AsD3DMaterial(const CPrimMtrl* pMaterial)
    {
        return &pMaterial->m_data.material;
    }
    // The model's material has the same layout.
    const D3DMATERIAL9* AsD3DMaterial(const SCompoundMaterial* pMaterial)
    {
        return reinterpret_cast<const D3DMATERIAL9*>(pMaterial);
    }
    C_ASSERT(sizeof(SCompoundMaterial) == sizeof(D3DMATERIAL9));

    // The material slots of the geometry's level of detail: its own coverage once built, else the
    // resource's.
    const MaterialSlotVector& GetMaterialSlots(const CRTGeometry* pGeometry)
    {
        const int nVariant = pGeometry->GetIndexBufferVariant();
        if (pGeometry->m_materialCoverageBuilt)
            return pGeometry->m_materialSlots[nVariant];
        return pGeometry->m_resource->m_avecBatches[nVariant];
    }

    // The lightmap slots of the level of detail (the base ones when that level has no index buffer).
    const MaterialSlotVector& GetLightmapMaterialSlots(const CRTGeometry* pGeometry)
    {
        const int nVariant = pGeometry->GetIndexBufferVariant();
        const CResObject* pResource = pGeometry->m_resource;
        if (pResource->m_apIndexBuffer[nVariant])
            return pResource->m_avecLightmapBatches[nVariant];
        return pResource->m_avecLightmapBatches[0];
    }

    int GetMaterialSlotCount(CRTGeometry* pGeometry)
    {
        return pGeometry->m_resource->GetMaterialCount(pGeometry->m_materialSet);
    }

    CPrimMtrl* FindMaterial(CRTGeometry* pGeometry, DWORD dwMaterialId)
    {
        return pGeometry->m_resource->GetMaterial(pGeometry->m_materialSet, dwMaterialId);
    }

    // Stream 0 from a resource's static vertex buffer.
    void SetVertexStream(CVBStatic* pVertexBuffer)
    {
        IVBStatic* pBuffer = pVertexBuffer;
        const UINT nStride = pBuffer->GetVertexStride();
        g_RStateMgr.m_pDevice->SetStreamSource(0, pBuffer->GetVertexBuffer(), 0, nStride);
    }

    // The texture coordinates of the material flags (the static pass; the skinned and dynamic passes
    // test MTRL_TEX_REVERSE first).
    int GetMaterialTexCoord(DWORD dwFlags)
    {
        if (dwFlags & CObjRendererVS::MTRL_TEX_SPHERE_MAP)
            return CObjRendererVS::TEXCOORD_SPEC;
        if (dwFlags & CObjRendererVS::MTRL_TEX_MULTI)
            return CObjRendererVS::TEXCOORD_MULTITEX;
        if (dwFlags & CObjRendererVS::MTRL_TEX_ANIMATED)
            return CObjRendererVS::TEXCOORD_TEXANI0;
        if (dwFlags & CObjRendererVS::MTRL_TEX_ANIMATED1)
            return CObjRendererVS::TEXCOORD_TEXANI1;
        return CObjRendererVS::TEXCOORD_TEXTURE0;
    }

    BOOL IsReverseAnimated(DWORD dwFlags)
    {
        return (dwFlags & CObjRendererVS::MTRL_TEX_REVERSE) && (dwFlags & CObjRendererVS::MTRL_TEX_ANIMATED);
    }

    // TEXCOORD_TEXANI1R of a model with its own colour: stage 1 modulates the texture with the diffuse 2x.
    void SetReverseAnimatedStage()
    {
        g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
        g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    }

    // The material texture on stage 0, or on stage 1 with MTRL_TEXTURE_STAGE1.
    void SetMaterialTexture(DWORD dwFlags, IDirect3DBaseTexture9* pTexture)
    {
        g_RStateMgr.SetTexture((dwFlags & CObjRendererVS::MTRL_TEXTURE_STAGE1) ? 1 : 0, pTexture);
    }

    // One index range of a material slot as a triangle list.
    void DrawRange(const SCRTGeometryRangeElem& range)
    {
        g_RStateMgr.DrawIndexedPrimitive(D3DPT_TRIANGLELIST, range.baseVertex, 0, range.vertexCount,
                                         range.firstIndex, range.indexCount / 3);
    }

    // Set a render state on the device at once: the pending change is dropped and the cache updated.
    void ForceRenderState(D3DRENDERSTATETYPE state, DWORD dwValue)
    {
        g_RStateMgr.m_mapPendingRenderState.erase(state);
        g_RStateMgr.m_adwRenderState[state] = dwValue;
        g_RStateMgr.m_pDevice->SetRenderState(state, dwValue);
    }

    // The end of the skinned passes: the fog start / end / colour reach the device again (zero first,
    // then their current values), around the cache.
    void ResendFogStates()
    {
        DWORD dwFogStart;
        DWORD dwFogEnd;
        DWORD dwFogColor;
        g_RStateMgr.GetRenderState(D3DRS_FOGSTART, &dwFogStart);
        g_RStateMgr.GetRenderState(D3DRS_FOGEND, &dwFogEnd);
        g_RStateMgr.GetRenderState(D3DRS_FOGCOLOR, &dwFogColor);
        ForceRenderState(D3DRS_FOGSTART, 0);
        ForceRenderState(D3DRS_FOGEND, 0);
        ForceRenderState(D3DRS_FOGCOLOR, 0);
        ForceRenderState(D3DRS_FOGSTART, dwFogStart);
        ForceRenderState(D3DRS_FOGEND, dwFogEnd);
        ForceRenderState(D3DRS_FOGCOLOR, dwFogColor);
    }

    void SetCompoundVec4(SCompoundVec4& v, const float* pf)
    {
        v.x = pf[0];
        v.y = pf[1];
        v.z = pf[2];
        v.w = pf[3];
    }
}

// ---- construction --------------------------------------------------------------------------------

// 0xBF7640
CObjRendererVS::CObjRendererVS()
{
    m_pEnvironmentMatrix = NULL;
    m_pLastBoneSet = NULL;
    m_dwFogOverrideFlags = 0;
    m_n10 = 0;
    m_nCurrentShaderKey = NO_SHADER;
}

// 0xBF7710 (scalar deleting destructor 0xBF77F0): the shader map is destroyed afterwards.
CObjRendererVS::~CObjRendererVS()
{
    CObjRendererVS::Release();
}

// slot 1 (0xBF77D0)
BOOL CObjRendererVS::Create()
{
    if (!CObjRenderer::Create())
        return FALSE;
    CreateVertexShaders();
    return TRUE;
}

// slot 2 (0xBF6560)
void CObjRendererVS::Release()
{
    CObjRenderer::Release();
    if (m_pObjectWorldMatrix)
    {
        g_matrixPool64_1112F10.Free(m_pObjectWorldMatrix);   // 0xBC0970
        m_pObjectWorldMatrix = NULL;
    }
    for (VertexShaderMap::iterator it = m_mapVertexShaders.begin(); it != m_mapVertexShaders.end(); ++it)
    {
        CVertexShader* pShader = it->second;
        pShader->Release();
        delete pShader;
    }
    m_mapVertexShaders.clear();
    if (m_pEnvironmentMatrix)
    {
        g_matrixPool64_1112F10.Free(m_pEnvironmentMatrix);
        m_pEnvironmentMatrix = NULL;
    }
    if (m_pMatrixE4)
    {
        g_matrixPool64_1112F10.Free(m_pMatrixE4);
        m_pMatrixE4 = NULL;
    }
}

// 0xBF67C0
void CObjRendererVS::CreateVertexShaders()
{
    if (!g_GlobalObj.GetFileManager(0))
        return;
    // (a log stub, nullsub_1, takes "Create Shader Start" here and "Create Shader End" at the end)

    CShaderBlockManager blockManager;
    LString astrShaderFile[2];
    for (int i = 0; i < 2; ++i)
    {
        astrShaderFile[i] = s_aszShaderFile[i];
        blockManager.GetOrLoadShaderBlock(g_GlobalObj.GetFileManager(0), &astrShaderFile[i]);   // 0xC59650
    }

    const BOOL bSoftware = g_GlobalObj.IsSoftwareSkinning();
    LString strSource;
    LString strDefines;
    for (int nTechnique = 0; nTechnique < TECHNIQUE_COUNT; ++nTechnique)
    {
        const int nTexCoordCount = (nTechnique == TECHNIQUE_LIGHTMAP) ? 1 : TEXCOORD_COUNT;
        const char* pszTechnique = s_aszTechnique[nTechnique];
        for (int nLight = 0; nLight < LIGHT_COUNT; ++nLight)
        {
            for (int nTexCoord = 0; nTexCoord < nTexCoordCount; ++nTexCoord)
            {
                for (int nFog = 0; nFog < FOG_COUNT; ++nFog)
                {
                    strSource.clear();
                    strDefines = g_GlobalObj.IsSoftwareSkinning() ? "#define VS_VER_2_SW\r\n" : "#define VS_VER_1_1\r\n";
                    strDefines.append("#define VS_CONSTANT\r\n");
                    AppendDefine(strDefines, "#define VS_DCL_%s\r\n", pszTechnique, NULL);
                    if (nTechnique == TECHNIQUE_SKINNED && bSoftware)
                        AppendDefine(strDefines, "#define VS_POS_NORMAL_%s_V2.0\r\n", s_aszTechnique[TECHNIQUE_SKINNED], NULL);
                    else
                        AppendDefine(strDefines, "#define VS_POS_NORMAL_%s\r\n", pszTechnique, NULL);
                    AppendDefine(strDefines, "#define VS_LIGHT_%s_%s\r\n", pszTechnique, s_aszLight[nLight]);
                    if (nTechnique == TECHNIQUE_LIGHTMAP)
                        AppendDefine(strDefines, "#define VS_UV_%s_LIGHTMAP\r\n", s_aszTechnique[TECHNIQUE_LIGHTMAP], NULL);
                    else
                        AppendDefine(strDefines, "#define VS_UV_%s_%s\r\n", pszTechnique, s_aszTexCoord[nTexCoord]);
                    AppendDefine(strDefines, "#define VS_FOG_%s_%s\r\n", pszTechnique, s_aszFog[nFog]);

                    if (!blockManager.ResolveDefines(&strDefines, &strSource))
                    {
                        // quirk: the original skips the dialog while a reused stack word (the previous
                        // permutation's key) equals 1.
                        char szTechnique[512];
                        StringCchPrintfA(szTechnique, sizeof(szTechnique), "Techniq : %d, %d, %d, %d",
                                         nTechnique, nLight, nTexCoord, nFog);
                        if (!BSAssertDialog(1149, s_szObjRendererVSFile, "Shader Error.\r\n%s", szTechnique))
                            __debugbreak();
                    }

                    CVertexShader* pShader = new CVertexShader;
                    pShader->Create(strSource, s_apTechniqueDecl[nTechnique]);
                    const int nKey = 1000 * nTechnique + 100 * nLight + 10 * nTexCoord + nFog;
                    if (m_mapVertexShaders.find(nKey) != m_mapVertexShaders.end()
                        && !BSAssertDialog(1157, s_szObjRendererVSFile, "m_VShaders.find(dwShaderID) == m_VShaders.end()"))
                        __debugbreak();
                    m_mapVertexShaders.insert(VertexShaderMap::value_type(nKey, pShader));
                }
            }
        }
    }

    if (!m_pEnvironmentMatrix)
    {
        m_pEnvironmentMatrix = static_cast<D3DXMATRIX*>(g_matrixPool64_1112F10.Alloc());
        *m_pEnvironmentMatrix = D3DXMATRIX(0.8f, 0.0f, 0.0f, 0.0f,
                                           0.0f, 0.8f, 0.0f, 0.0f,
                                           0.0f, 0.0f, 1.0f, 0.0f,
                                           0.0f, 0.0f, 0.0f, 1.0f);
    }
    if (!m_pMatrixE4)
        m_pMatrixE4 = static_cast<D3DXMATRIX*>(g_matrixPool64_1112F10.Alloc());
    ResetShaderConstants();
}

// ---- shaders and constants -----------------------------------------------------------------------

// 0xBF05E0
void CObjRendererVS::SelectVertexShader(int nTechnique, int nLight, int nTexCoord)
{
    int nFog = FOG_NONE;
    if (nLight != LIGHT_NONE)
        nFog = (GetRenderOption() ? FOG_EXP : FOG_LINEAR) + (GetRenderMode() ? 1 : 0);
    if (m_bPointLightDisabled && nLight == LIGHT_POINT)
        nLight = LIGHT_DIRECTIONAL;

    const int nKey = nFog + 10 * (nTexCoord + 10 * (nLight + 10 * nTechnique));
    if (m_nCurrentShaderKey == nKey)
        return;
    VertexShaderMap::iterator it = m_mapVertexShaders.find(nKey);
    if (it == m_mapVertexShaders.end()
        && !BSAssertDialog(705, s_szObjRendererVSFile, "Vertex Shader Not Find. - 0x%08x", nKey))
        __debugbreak();
    // quirk: a missing permutation dereferences end().
    it->second->Bind();
    m_nCurrentShaderKey = nKey;
}

// 0xBF0310
void CObjRendererVS::UploadBoneMatrices(const LVector<CRTSocket*>::Type* pBones, const LVector<WORD>::Type* pBoneIndices)
{
    if (pBoneIndices == m_pLastBoneSet)
        return;
    m_pLastBoneSet = pBoneIndices;

    UINT nRegister = VSC_BONE_MATRICES;
    for (LVector<WORD>::Type::const_iterator it = pBoneIndices->begin(); it != pBoneIndices->end(); ++it, nRegister += 3)
    {
        const CRTSocket* pBone = (*pBones)[*it];
        // A bone with its own world matrix (flag 2) uses it, the others the third matrix of the pose.
        const D3DXMATRIX* pMatrix = (pBone->m_flags & 2) ? pBone->m_pWorldMatrix : &pBone->m_pPose[2];
        D3DXMATRIX transposed;
        D3DXMatrixTranspose(&transposed, pMatrix);
        SetShaderConstant(nRegister, transposed, 3);
    }
}

// slot 36 (0xBEEAA0)
void CObjRendererVS::ResetShaderConstants()
{
    D3DXMATRIX* pScratch = static_cast<D3DXMATRIX*>(g_GlobalObj.m_pBlock192);
    D3DXMatrixIdentity(pScratch);
    SetShaderConstant(VSC_SCRATCH_MATRIX, *pScratch, 3);
    const D3DXVECTOR4 vAttenuation(0.0f, 0.0f, 0.001f, 0.0f);
    SetShaderConstant(VSC_POINT_LIGHT_ATTENUATION, vAttenuation, 1);
    SetFog(0.0f, 50.0f, 0.001f);
    SetHeightFog(0.0f, 999999.0f, 1.0f, 0.0f);
}

// slot 14 (0xBEEB80)
void CObjRendererVS::SetFog(float fStart, float fEnd, float fDensity)
{
    const float fRangeScale = (fStart >= fEnd) ? 0.1f : 1.0f / (fEnd - fStart);
    const D3DXVECTOR4 vFog(fStart, fEnd, fRangeScale, fDensity);
    SetShaderConstant(VSC_FOG, vFog, 1);
}

// slot 15 (0xBEEC30)
void CObjRendererVS::SetHeightFog(float fBottom, float fTop, float fScale, float fStrength)
{
    if (fStrength > 0.0f)
    {
        m_nRenderMode = 1;
        if (fScale == 0.0f)
            fScale = 1.0f;
        const D3DXVECTOR4 vHeightFog(fBottom, fTop, 1.0f / fScale, fStrength);
        SetShaderConstant(VSC_HEIGHT_FOG, vHeightFog, 1);
    }
    else
    {
        m_nRenderMode = 0;
    }
}

// ---- lights --------------------------------------------------------------------------------------

// slot 17 (0xBEE030): a point or a directional light; other types are ignored.
void CObjRendererVS::SetLight(const D3DLIGHT9* pLight)
{
    if (pLight->Type == D3DLIGHT_POINT)
        SetPointLight(pLight);
    else if (pLight->Type == D3DLIGHT_DIRECTIONAL)
        SetDirectionalLight(pLight);
}

// slot 25 (0xBEECC0): light 0 on, light 1 (the point light) off.
void CObjRendererVS::SetDirectionalLight(const D3DLIGHT9* pLight)
{
    if (!pLight && !BSAssertDialog(144, s_szObjRendererVSFile, "pLight"))
        __debugbreak();
    g_RStateMgr.m_pDevice->SetLight(0, pLight);
    g_RStateMgr.LightEnable(0, TRUE);
    g_RStateMgr.LightEnable(1, FALSE);
    m_bPointLight = FALSE;
    g_RStateMgr.m_light0Diffuse = pLight->Diffuse;
    g_RStateMgr.m_light0Ambient = pLight->Ambient;
    m_vNegatedLightDirection = -D3DXVECTOR3(pLight->Direction.x, pLight->Direction.y, pLight->Direction.z);
}

// slot 26 (0xBEEDE0): light 1; NULL turns it off.
void CObjRendererVS::SetPointLight(const D3DLIGHT9* pLight)
{
    if (!pLight)
    {
        g_RStateMgr.LightEnable(1, FALSE);
        m_bPointLight = FALSE;
        return;
    }
    g_RStateMgr.LightEnable(1, TRUE);
    g_RStateMgr.m_pDevice->SetLight(1, pLight);
    m_bPointLight = TRUE;
    m_vPointLightPosition = D3DXVECTOR3(pLight->Position.x, pLight->Position.y, pLight->Position.z);
    const D3DXVECTOR4 vAttenuation(pLight->Attenuation0, pLight->Attenuation1, pLight->Attenuation2, 0.0f);
    const D3DXVECTOR4 vColor(pLight->Ambient.r / POINT_LIGHT_COLOR_SCALE, pLight->Ambient.g / POINT_LIGHT_COLOR_SCALE,
                             pLight->Ambient.b / POINT_LIGHT_COLOR_SCALE, pLight->Ambient.a / POINT_LIGHT_COLOR_SCALE);
    SetShaderConstant(VSC_POINT_LIGHT_ATTENUATION, vAttenuation, 1);
    SetShaderConstant(VSC_POINT_LIGHT_COLOR, vColor, 1);
    g_RStateMgr.m_light1Diffuse = pLight->Diffuse;
}

// ---- render states -------------------------------------------------------------------------------

// 0xBEEF60
void CObjRendererVS::SetSoftwareVertexProcessing(BOOL bSoftware)
{
    DWORD& dwCached = g_RStateMgr.m_adwRenderState[CRStateMgr::kSoftwareVertexProcessingState];
    if (bSoftware && g_GlobalObj.IsSoftwareSkinning())
    {
        if (dwCached != TRUE)
        {
            dwCached = TRUE;
            g_RStateMgr.m_pDevice->SetSoftwareVertexProcessing(TRUE);
        }
    }
    else if (dwCached)
    {
        dwCached = FALSE;
        g_RStateMgr.m_pDevice->SetSoftwareVertexProcessing(FALSE);
    }
}

// slot 20 (0xBEEFD0)
void CObjRendererVS::ClearTexture()
{
    g_RStateMgr.SetTexture(0, NULL);
}

// slot 33 (0xBF3660): the overlay texture on stage 1 over the model's texture, blended with the
// texture factor, no lighting / fog / depth, two-sided.
void CObjRendererVS::BeginOverlayPass(IDirect3DBaseTexture9* pTexture)
{
    g_RStateMgr.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
    g_RStateMgr.SetFVF(D3DFVF_XYZ | D3DFVF_TEX2);
    g_RStateMgr.SetTexture(1, pTexture);
}

// slot 34 (0xBF38E0): the object pass states back.
void CObjRendererVS::EndOverlayPass()
{
    g_RStateMgr.SetFVF(OBJECT_VB_FVF);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
    g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAARG2, D3DTA_CURRENT);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTexture(1, NULL);
}

// slot 35 (0xBEE080)
void CObjRendererVS::RenderObjectEffects(ICompoundObj* pModel)
{
    static_cast<CCompoundObj*>(pModel)->RenderProjectedOverlays();   // 0xC30D50
}

// ---- the per-object passes -----------------------------------------------------------------------

// The point light and the light direction in object space (the scratch block holds the inverse world).
void CObjRendererVS::SetObjectLightConstants(const D3DXMATRIX* pWorld)
{
    D3DXMATRIX* pInverse = static_cast<D3DXMATRIX*>(g_GlobalObj.m_pBlock192);
    D3DXMatrixInverse(pInverse, NULL, pWorld);
    if (m_bPointLight == TRUE)
    {
        const D3DXVECTOR4 vPosition = TransformPoint(m_vPointLightPosition, *pInverse);
        SetShaderConstant(VSC_POINT_LIGHT_POSITION, vPosition, 1);
    }
    pInverse->_41 = 0.0f;
    pInverse->_42 = 0.0f;
    pInverse->_43 = 0.0f;
    const D3DXVECTOR4 vDirection = TransformPoint(m_vNegatedLightDirection, *pInverse);
    SetShaderConstant(VSC_LIGHT_DIRECTION, vDirection, 1);
}

// The world translation, transpose(world * view) and transpose(world * view * projection).
void CObjRendererVS::SetObjectTransformConstants(const D3DXMATRIX* pWorld)
{
    SetShaderConstant(VSC_WORLD_POSITION, &pWorld->_41, 1);
    D3DXMATRIX product;
    D3DXMATRIX transposed;
    D3DXMatrixMultiply(&product, pWorld, g_GlobalObj.m_pView);
    SetShaderConstant(VSC_WORLD_VIEW, *D3DXMatrixTranspose(&transposed, &product), 4);
    D3DXMatrixMultiply(&product, pWorld, g_GlobalObj.m_pViewProjection);
    SetShaderConstant(VSC_WORLD_VIEW_PROJECTION, *D3DXMatrixTranspose(&transposed, &product), 4);
}

void CObjRendererVS::EndObjectPass()
{
    m_nCurrentShaderKey = NO_SHADER;
    g_RStateMgr.SetVertexShader(NULL);
    SetSoftwareVertexProcessing(FALSE);
}

IIndexBuffer<unsigned short>* CObjRendererVS::SelectIndexBuffer(CRTGeometry* pGeometry)
{
    int nVariant = pGeometry->GetIndexBufferVariant();   // 0xC337C0
    CResObject* pResource = pGeometry->m_resource;
    if (!pResource->m_apIndexBuffer[nVariant])
        nVariant = 0;
    return pResource->m_apIndexBuffer[nVariant];
}

// slot 23 (0xBF5370): the model alone, two-sided, white, through the skinned and lightmap passes.
void CObjRendererVS::RenderObject(ICompoundObj* pModel)
{
    m_pItemWorldMatrix = NULL;
    m_bPointLightDisabled = FALSE;
    if (!pModel->GetBehaviorByte())
        return;
    SetSoftwareVertexProcessing(TRUE);
    m_pCurrentObject = pModel;
    g_RStateMgr.SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    const D3DXMATRIX* pWorld = static_cast<const D3DXMATRIX*>(pModel->GetTransform());
    g_RStateMgr.m_pTransformCache->matWorld = *pWorld;
    g_RStateMgr.m_pDevice->SetTransform(D3DTS_WORLD, pWorld);
    const D3DXVECTOR4 vWhite(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderConstant(VSC_MATERIAL_COLOR, vWhite, 1);
    SetShaderConstant(VSC_MATERIAL_COLOR2, vWhite, 1);
    SetObjectLightConstants(pWorld);
    SetObjectTransformConstants(pWorld);

    m_nCurrentShaderKey = NO_SHADER;
    GeometryMap& geometries = GetGeometries(static_cast<CCompoundObj*>(pModel));
    for (GeometryMap::iterator it = geometries.begin(); it != geometries.end(); ++it)
    {
        m_dwGeometryKey = it->first;
        m_pCurrentGeometry = it->second;
        m_pCurrentGeometryResource = m_pCurrentGeometry->m_resource;
        if (m_pCurrentGeometry->m_hasGeometryData)
            RenderDynamicMeshPass(TRUE);
        // The index buffer is set without BindIndexBuffer's check.
        m_pBoundIndexBuffer = SelectIndexBuffer(m_pCurrentGeometry);
        if (m_pBoundIndexBuffer)
            g_RStateMgr.m_pDevice->SetIndices(m_pBoundIndexBuffer->m_pIB);
        if (m_pCurrentGeometry->m_resource->m_dwRenderPasses & CResObject::PASS_MESH)
            RenderSkinnedPass(pWorld, TRUE);
        if (m_pCurrentGeometry->m_resource->m_dwRenderPasses & CResObject::PASS_LIGHTMAP)
            RenderLightmapPass(pWorld, TRUE);
    }
    EndObjectPass();
}

// slot 21 (0xBF4FB0): as RenderObject, at the origin (the world translation dropped; the shadow map).
void CObjRendererVS::RenderObjectWithoutTranslation(ICompoundObj* pModel)
{
    if (!pModel->GetBehaviorByte())
        return;
    m_pCurrentObject = pModel;
    m_pModDriver = static_cast<CCompoundObj*>(pModel)->GetModDriver();
    m_pItemWorldMatrix = NULL;
    m_bPointLightDisabled = FALSE;
    g_RStateMgr.SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    SetSoftwareVertexProcessing(TRUE);
    D3DXMATRIX* pWorld = m_pObjectWorldMatrix;
    *pWorld = *static_cast<const D3DXMATRIX*>(pModel->GetTransform());
    pWorld->_41 = 0.0f;
    pWorld->_42 = 0.0f;
    pWorld->_43 = 0.0f;
    g_RStateMgr.m_pTransformCache->matWorld = *pWorld;
    g_RStateMgr.m_pDevice->SetTransform(D3DTS_WORLD, pWorld);
    const D3DXVECTOR4 vWhite(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderConstant(VSC_MATERIAL_COLOR, vWhite, 1);
    SetShaderConstant(VSC_MATERIAL_COLOR2, vWhite, 1);
    SetObjectLightConstants(pWorld);
    SetObjectTransformConstants(pWorld);

    m_nCurrentShaderKey = NO_SHADER;
    GeometryMap& geometries = GetGeometries(static_cast<CCompoundObj*>(pModel));
    for (GeometryMap::iterator it = geometries.begin(); it != geometries.end(); ++it)
    {
        m_dwGeometryKey = it->first;
        m_pCurrentGeometry = it->second;
        m_pCurrentGeometryResource = m_pCurrentGeometry->m_resource;
        if (m_pCurrentGeometry->m_hasGeometryData)
            RenderDynamicMeshPass(TRUE);
        BindIndexBuffer(SelectIndexBuffer(m_pCurrentGeometry));
        if (m_pCurrentGeometry->m_resource->m_dwRenderPasses & CResObject::PASS_MESH)
            RenderSkinnedPass(m_pObjectWorldMatrix, TRUE);
        if (m_pCurrentGeometry->m_resource->m_dwRenderPasses & CResObject::PASS_LIGHTMAP)
            RenderLightmapPass(m_pObjectWorldMatrix, TRUE);
    }
    EndObjectPass();
}

// slot 22 (0xBF4B00): the model scaled by fScale (its skeleton's sockets, or its transform without
// one), drawn in depth-pass geometry blended with dwBlendColor; the scale is restored afterwards.
void CObjRendererVS::RenderScaledObject(ICompoundObj* pModel, float fScale, D3DCOLOR dwBlendColor)
{
    if (!pModel || !pModel->GetBehaviorByte())
        return;
    m_pCurrentObject = pModel;
    CCompoundObj* pObject = static_cast<CCompoundObj*>(pModel);
    CRTSkeleton* pSkeleton = pObject->m_pSkeleton;
    CAniMixer* pMixer = pObject->m_pMixer;
    const BOOL bSkeleton = pSkeleton && pMixer;

    float afSavedScale[MAX_SCALED_SOCKETS];
    D3DXMATRIX* pTransform = NULL;
    if (bSkeleton)
    {
        int nSocket = 0;
        for (CRTSkeleton::BranchMap::iterator itBranch = pSkeleton->m_branches.begin();
             itBranch != pSkeleton->m_branches.end(); ++itBranch)
        {
            LVector<CRTSocket*>::Type& sockets = itBranch->second->m_sockets;
            for (LVector<CRTSocket*>::Type::iterator it = sockets.begin(); it != sockets.end(); ++it, ++nSocket)
            {
                // Only the sockets the array holds are scaled (the original has no bound).
                if (nSocket >= MAX_SCALED_SOCKETS)
                    continue;
                CRTSocket* pSocket = *it;
                afSavedScale[nSocket] = pSocket->m_scale;
                pSocket->SetScale(pSocket->m_scale * fScale);   // 0xC4AAF0
            }
        }
        pMixer->ApplyAnimations(0, 0);   // 0xC54200
        if (g_GlobalObj.IsDynamicBatchEnabled())
        {
            CCompoundObj* pCurrent = static_cast<CCompoundObj*>(m_pCurrentObject);
            UpdateMeshBlendedVertices(pCurrent, pCurrent->m_lodIndex < g_GlobalObj.GetBlendLodThreshold());
        }
    }
    else
    {
        pTransform = static_cast<D3DXMATRIX*>(pModel->GetTransform());
        afSavedScale[0] = pTransform->_11;
        afSavedScale[1] = pTransform->_22;
        afSavedScale[2] = pTransform->_33;
        pTransform->_11 *= fScale;
        pTransform->_22 *= fScale;
        pTransform->_33 *= fScale;
    }

    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, dwBlendColor);
    RenderObjectDepthPass();
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);

    if (bSkeleton)
    {
        int nSocket = 0;
        for (CRTSkeleton::BranchMap::iterator itBranch = pSkeleton->m_branches.begin();
             itBranch != pSkeleton->m_branches.end(); ++itBranch)
        {
            LVector<CRTSocket*>::Type& sockets = itBranch->second->m_sockets;
            for (LVector<CRTSocket*>::Type::iterator it = sockets.begin(); it != sockets.end(); ++it, ++nSocket)
            {
                if (nSocket < MAX_SCALED_SOCKETS)
                    (*it)->SetScale(afSavedScale[nSocket]);   // 0xC4AAF0
            }
        }
        pMixer->ApplyAnimations(0, 0);   // 0xC54200
        if (g_GlobalObj.IsDynamicBatchEnabled())
        {
            CCompoundObj* pCurrent = static_cast<CCompoundObj*>(m_pCurrentObject);
            UpdateMeshBlendedVertices(pCurrent, pCurrent->m_lodIndex < g_GlobalObj.GetBlendLodThreshold());
        }
    }
    else
    {
        pTransform = static_cast<D3DXMATRIX*>(m_pCurrentObject->GetTransform());
        pTransform->_11 = afSavedScale[0];
        pTransform->_22 = afSavedScale[1];
        pTransform->_33 = afSavedScale[2];
    }
}

// slot 24 (0xBF1D90): the model in its colour times the light 0 ambient, the static meshes only (the
// world's detail objects).
void CObjRendererVS::RenderUnlitObject(ICompoundObj* pModel)
{
    CCompoundObj* pObject = static_cast<CCompoundObj*>(pModel);
    m_pCurrentObject = pModel;
    m_pItemWorldMatrix = NULL;
    m_bPointLightDisabled = FALSE;
    m_pModDriver = pObject->GetModDriver();
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    SetSoftwareVertexProcessing(TRUE);
    const SCompoundVec4& color = pObject->m_material.rgba[1];
    const D3DXVECTOR4 vColor(color.x * g_RStateMgr.m_light0Ambient.r, color.y * g_RStateMgr.m_light0Ambient.g,
                             color.z * g_RStateMgr.m_light0Ambient.b, 1.0f);
    const D3DXMATRIX* pWorld = static_cast<const D3DXMATRIX*>(pModel->GetTransform());
    SetObjectLightConstants(pWorld);
    SetShaderConstant(VSC_MATERIAL_COLOR, vColor, 1);
    SetObjectTransformConstants(pWorld);

    m_nCurrentShaderKey = NO_SHADER;
    GeometryMap& geometries = GetGeometries(pObject);
    for (GeometryMap::iterator it = geometries.begin(); it != geometries.end(); ++it)
    {
        m_dwGeometryKey = it->first;
        m_pCurrentGeometry = it->second;
        m_pCurrentGeometryResource = m_pCurrentGeometry->m_resource;
        m_dwModifierFlags = 4096;
        BindIndexBuffer(SelectIndexBuffer(m_pCurrentGeometry));
        if (m_pCurrentGeometry->m_resource->m_dwRenderPasses & CResObject::PASS_MESH)
            RenderStaticMeshes();
    }
    EndObjectPass();
}

// slot 37 (0xBEE060)
void CObjRendererVS::RenderQueuedObjects()
{
    RenderObjects(m_nQueuedCount, &m_queue);
}

// slot 38 (0xBF5830): the first nCount items of a queue: per model its light, colour and transform
// constants, then every geometry through RenderMesh / RenderMeshTwoSided with the model's modifiers, then
// its trail overlays.
void CObjRendererVS::RenderObjects(int nCount, const LVector<SRenderItem>::Type* pItems)
{
    if (!nCount)
        return;
    g_RStateMgr.GetRenderState(D3DRS_FOGENABLE, &m_dwSavedFogEnable);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    m_dwFogOverrideFlags = 0;
    for (unsigned int nItem = 0; nItem < (unsigned int)nCount; ++nItem)
    {
        const SRenderItem& item = (*pItems)[nItem];
        m_pCurrentObject = item.pModel;
        if (!m_pCurrentObject)
            continue;
        m_pItemWorldMatrix = item.pWorldMatrix;
        CCompoundObj* pObject = static_cast<CCompoundObj*>(m_pCurrentObject);
        if (pObject->m_emptyType)
        {
            // A fog-override model only sets the fog of the models after it.
            pObject->ApplyFogState(&m_dwFogOverrideFlags);   // 0xC31450
            continue;
        }

        m_bPointLightDisabled = pObject->m_movementEnabled;
        m_pModDriver = pObject->GetModDriver();
        const int nCallbackFlags = pObject->InvokeAttachedCallback(5);
        if (pObject->GetBehaviorByte() && pObject->m_packedColor)
        {
            const D3DXMATRIX* pWorld = m_pItemWorldMatrix ? m_pItemWorldMatrix
                                                          : static_cast<const D3DXMATRIX*>(pObject->GetTransform());
            if (pObject->m_flags & 4)
                g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
            else if (!(nCallbackFlags & 1) && pObject->m_pAuxiliaryLight)
                SetLight(reinterpret_cast<const D3DLIGHT9*>(pObject->m_pAuxiliaryLight));   // the model's own light
            if (m_pModDriver)
                ResetRenderPassCounter();

            const SCompoundVec4& color = pObject->m_material.rgba[1];
            D3DXVECTOR4 vColor(color.x, color.y, color.z, 1.0f);
            if (!(m_dwFogOverrideFlags & 1))
            {
                vColor.x *= g_RStateMgr.m_light0Ambient.r;
                vColor.y *= g_RStateMgr.m_light0Ambient.g;
                vColor.z *= g_RStateMgr.m_light0Ambient.b;
            }
            SetObjectLightConstants(pWorld);

            D3DXMATRIX worldView;
            D3DXMATRIX worldViewProjectionT;
            D3DXMATRIX transposed;
            D3DXMatrixMultiply(&worldView, pWorld, g_GlobalObj.m_pView);
            D3DXMatrixMultiplyTranspose(&worldViewProjectionT, pWorld, g_GlobalObj.m_pViewProjection);
            // The environment texture coordinates: transpose(world * view * scale), no translation.
            D3DXMatrixMultiplyTranspose(m_pMatrixE4, &worldView, m_pEnvironmentMatrix);
            m_pMatrixE4->_14 = 0.0f;
            m_pMatrixE4->_24 = 0.0f;
            m_pMatrixE4->_34 = 0.0f;
            SetShaderConstant(VSC_MATERIAL_COLOR, vColor, 1);
            SetShaderConstant(VSC_WORLD_POSITION, &pWorld->_41, 1);
            SetShaderConstant(VSC_WORLD_VIEW_PROJECTION, worldViewProjectionT, 4);
            SetShaderConstant(VSC_WORLD_VIEW, *D3DXMatrixTranspose(&transposed, &worldView), 4);
            SetShaderConstant(VSC_ENVIRONMENT_MATRIX, *m_pMatrixE4, 4);
            g_RStateMgr.m_pTransformCache->matWorld = *pWorld;
            g_RStateMgr.m_pDevice->SetTransform(D3DTS_WORLD, pWorld);
            SetSoftwareVertexProcessing(TRUE);

            m_nCurrentShaderKey = NO_SHADER;
            GeometryMap& geometries = GetGeometries(pObject);
            for (GeometryMap::iterator it = geometries.begin(); it != geometries.end(); ++it)
            {
                m_dwGeometryKey = it->first;
                m_pCurrentGeometry = it->second;
                m_pCurrentGeometryResource = m_pCurrentGeometry->m_resource;
                if (!m_pCurrentGeometry->m_field98)
                    continue;
                m_dwModifierFlags = 4096;
                if (m_pModDriver)
                    m_pModDriver->SetModifierRange(m_dwGeometryKey, &pObject->m_material, &m_dwModifierFlags);
                BindIndexBuffer(SelectIndexBuffer(m_pCurrentGeometry));
                if (m_pCurrentGeometryResource->m_dwFileFlags & CResObject::FILEFLAG_TWO_SIDED)
                    RenderMeshTwoSided();
                else
                    RenderMesh();
                if (m_pModDriver)
                    m_pModDriver->SetModifierValue(m_dwGeometryKey, &m_dwModifierFlags);
            }
            BindIndexBuffer(NULL);
            EndObjectPass();

            if (m_pModDriver)
                m_pModDriver->ResetModifiers();
            pObject->ProcessAttachedCallbacks();
            pObject->ResetActivePaletteModifiers();
            g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, m_dwSavedFogEnable);
            if (pObject->HasAnyTrailSource())
            {
                const D3DXMATRIX* pTransform = static_cast<const D3DXMATRIX*>(pObject->GetTransform());
                g_RStateMgr.m_pTransformCache->matWorld = *pTransform;
                g_RStateMgr.m_pDevice->SetTransform(D3DTS_WORLD, pTransform);
                pObject->RenderOverlays();   // 0xC30FA0
            }
            if (pObject->m_flags & 2)
                g_RStateMgr.SetRenderState(D3DRS_NORMALIZENORMALS, FALSE);
            g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
            if (pObject->m_flags & 4)
                g_RStateMgr.SetRenderState(D3DRS_LIGHTING, TRUE);
        }
        pObject->InvokeAttachedCallback(6);
    }
}

// ---- the mesh passes -----------------------------------------------------------------------------

namespace
{
    // The bone palette of a skinned geometry: the sockets of the skeleton branch keyed like the geometry,
    // else of the skeleton's first branch (NULL without either).
    const LVector<CRTSocket*>::Type* GetBonePalette(CCompoundObj* pObject, DWORD dwBranchId)
    {
        CRTBranch* pBranch = pObject->m_pSkeleton->FindBranch(dwBranchId);
        if (!pBranch)
            pBranch = pObject->m_pSkeleton->GetPrimaryBranch();
        return pBranch ? &pBranch->m_sockets : NULL;
    }

    // The bones of an index range: its source range's in a built coverage, else its own.
    const LVector<WORD>::Type* GetRangeBones(const SCRTGeometryRangeElem& range)
    {
        return range.sourceRange ? &range.sourceRange->indices : &range.indices;
    }
}

void CObjRendererVS::SetMaterialColorConstants(const D3DCOLORVALUE& diffuse)
{
    D3DXVECTOR4 vColor(diffuse.r * g_RStateMgr.m_light0Diffuse.r, diffuse.g * g_RStateMgr.m_light0Diffuse.g,
                       diffuse.b * g_RStateMgr.m_light0Diffuse.b, 1.0f);
    SetShaderConstant(VSC_MATERIAL_COLOR2, vColor, 1);
    if (m_bPointLight == TRUE)
    {
        vColor.x = diffuse.r * g_RStateMgr.m_light1Diffuse.r;
        vColor.y = diffuse.g * g_RStateMgr.m_light1Diffuse.g;
        vColor.z = diffuse.b * g_RStateMgr.m_light1Diffuse.b;
        SetShaderConstant(VSC_POINT_LIGHT_MATERIAL, vColor, 1);
    }
}

int CObjRendererVS::SelectMaterialLight(DWORD dwMaterialFlags) const
{
    if (g_GlobalObj.GetOption1A8() && (dwMaterialFlags & MTRL_SELF_LIT_AT_NIGHT))
        return LIGHT_NONE;
    return m_bPointLight ? LIGHT_POINT : LIGHT_DIRECTIONAL;
}

D3DCOLOR CObjRendererVS::GetBlendColor() const
{
    if (m_pItemWorldMatrix)
        return reinterpret_cast<const SRenderItemWorld*>(m_pItemWorldMatrix)->dwBlendColor;
    return static_cast<CCompoundObj*>(m_pCurrentObject)->m_packedColor;
}

// Stage 0 modulates the texture with the diffuse, stage 1 the result with the lightmap by the model's
// lightmap operation (CCompoundObj::m_dwLightmapColorOp, D3DTOP_MODULATE2X by default).
void CObjRendererVS::BeginLightmapStages()
{
    const DWORD dwLightmapOp = static_cast<CCompoundObj*>(m_pCurrentObject)->m_dwLightmapColorOp;
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, dwLightmapOp);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
}

// A material without a texture: stage 0 passes the diffuse, a 2x lightmap is modulated 1x.
void CObjRendererVS::SetUntexturedLightmapStages()
{
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    if (static_cast<CCompoundObj*>(m_pCurrentObject)->m_dwLightmapColorOp == D3DTOP_MODULATE2X)
        g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_MODULATE);
}

void CObjRendererVS::ResetLightmapStages()
{
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, static_cast<CCompoundObj*>(m_pCurrentObject)->m_dwLightmapColorOp);
}

// 0xBF0E20
void CObjRendererVS::RenderStaticMeshes()
{
    CCompoundObj* pObject = static_cast<CCompoundObj*>(m_pCurrentObject);
    if (m_bPointLightDisabled)
        pObject->ApplyLightingTextureState(&m_dwModifierFlags);
    SetVertexStream(m_pCurrentGeometry->m_resource->m_pVertexBuffer);

    const MaterialSlotVector& slots = GetMaterialSlots(m_pCurrentGeometry);
    for (int nMaterial = 0; nMaterial < GetMaterialSlotCount(m_pCurrentGeometry); ++nMaterial)
    {
        const SCRTGeometryMaterialSlotElem& slot = slots[nMaterial];
        if (!slot.triangleCount)
            continue;
        const CPrimMtrl* pMaterial = FindMaterial(m_pCurrentGeometry, nMaterial);
        DWORD dwFlags = m_dwModifierFlags | pMaterial->m_data.dwFlags;
        if (m_pModDriver)
            m_pModDriver->SetModifierParameters(m_dwGeometryKey, nMaterial, &pObject->m_material, &dwFlags);
        SelectVertexShader(TECHNIQUE_STATIC, SelectMaterialLight(dwFlags), GetMaterialTexCoord(dwFlags));
        if (m_bPointLightDisabled)
        {
            ApplyMaterialFlags(dwFlags);   // the model's own colour is in the constants already
        }
        else if (!(dwFlags & MTRL_KEEP_STATES))
        {
            ApplyMaterialFlags(dwFlags);
            SetMaterialColorConstants(pMaterial->m_data.material.Diffuse);
        }
        SetMaterialTexture(dwFlags, m_pCurrentGeometry->GetMaterialTexture(nMaterial));

        const D3DCOLOR dwBlendColor = GetBlendColor();
        ApplyColorBlend(dwBlendColor, dwFlags);
        for (LVector<SCRTGeometryRangeElem>::Type::const_iterator it = slot.ranges.begin(); it != slot.ranges.end(); ++it)
        {
            if (it->indexCount)
                DrawRange(*it);
        }
        RestoreColorBlend(dwBlendColor);
        if (!(dwFlags & MTRL_KEEP_STATES))
            RestoreMaterialFlags(dwFlags);
        if (m_pModDriver)
            m_pModDriver->SetModifierValues(m_dwGeometryKey, nMaterial, &dwFlags);
    }
    if (m_bPointLightDisabled)
        pObject->RestoreTextureState(&m_dwModifierFlags);
}

// 0xBF0890
void CObjRendererVS::RenderLightmapPass(const D3DXMATRIX* pWorld, BOOL bSingleObject)
{
    UNREFERENCED_PARAMETER(pWorld);
    // The shader is unbound and its key forgotten (the original keeps the key, so the next pass of
    // the same permutation binds nothing).
    g_RStateMgr.SetVertexShader(NULL);
    m_nCurrentShaderKey = NO_SHADER;
    g_RStateMgr.SetFVF(D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX2);
    SetSoftwareVertexProcessing(FALSE);
    DWORD dwFlags = 0;
    if (bSingleObject)
        BeginLightmapStages();
    else
        ApplyMaterialFlags(MTRL_MODULATE2X);
    // quirk: set on the device past BindIndexBuffer, whose cache (m_pBoundIndexBuffer) goes stale.
    g_RStateMgr.m_pDevice->SetIndices(m_pCurrentGeometry->GetLightmapIndexBuffer()->m_pIB);
    SetVertexStream(m_pCurrentGeometry->m_resource->m_pLightmapVertexBuffer);

    const MaterialSlotVector& slots = GetLightmapMaterialSlots(m_pCurrentGeometry);
    for (int nMaterial = 0; nMaterial < GetMaterialSlotCount(m_pCurrentGeometry); ++nMaterial)
    {
        const SCRTGeometryMaterialSlotElem& slot = slots[nMaterial];
        if (!slot.triangleCount)
            continue;
        if (bSingleObject)
        {
            const CPrimMtrl* pMaterial = FindMaterial(m_pCurrentGeometry, nMaterial);
            g_RStateMgr.SetTexture(0, m_pCurrentGeometry->GetMaterialTexture(nMaterial));
            dwFlags = m_dwModifierFlags | (pMaterial->m_data.dwFlags & ~MTRL_TWO_SIDED);
            if (!(dwFlags & MTRL_KEEP_STATES))
            {
                ApplyMaterialFlags(dwFlags & ~MTRL_MODULATE2X);
                g_RStateMgr.m_pDevice->SetMaterial(AsD3DMaterial(pMaterial));
            }
            if (!m_pCurrentGeometry->GetMaterialTexture(nMaterial))
                SetUntexturedLightmapStages();
        }
        else
        {
            g_RStateMgr.SetTexture(0, NULL);
        }
        // (the original also reads D3DRS_CULLMODE into an unused local here)
        for (LVector<SCRTGeometryRangeElem>::Type::const_iterator it = slot.ranges.begin(); it != slot.ranges.end(); ++it)
        {
            if (!it->indexCount)
                continue;
            if (bSingleObject)
                g_RStateMgr.SetTexture(1, it->GetLightmapTexture());
            DrawRange(*it);
        }
        if (bSingleObject)
        {
            ResetLightmapStages();
            if (!(dwFlags & MTRL_KEEP_STATES))
                RestoreMaterialFlags(dwFlags);
        }
    }
    if (bSingleObject)
    {
        g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        g_RStateMgr.SetTexture(1, NULL);
    }
    SetSoftwareVertexProcessing(TRUE);
}

// 0xBF1250
void CObjRendererVS::RenderLightmappedMeshes()
{
    CCompoundObj* pObject = static_cast<CCompoundObj*>(m_pCurrentObject);
    BeginLightmapStages();
    SetVertexStream(m_pCurrentGeometry->m_resource->m_pLightmapVertexBuffer);

    const MaterialSlotVector& slots = GetLightmapMaterialSlots(m_pCurrentGeometry);
    for (int nMaterial = 0; nMaterial < GetMaterialSlotCount(m_pCurrentGeometry); ++nMaterial)
    {
        const SCRTGeometryMaterialSlotElem& slot = slots[nMaterial];
        if (!slot.triangleCount)
            continue;
        const CPrimMtrl* pMaterial = FindMaterial(m_pCurrentGeometry, nMaterial);
        g_RStateMgr.SetTexture(0, m_pCurrentGeometry->GetMaterialTexture(nMaterial));
        DWORD dwFlags = m_dwModifierFlags | pMaterial->m_data.dwFlags;
        SelectVertexShader(TECHNIQUE_LIGHTMAP, SelectMaterialLight(dwFlags), TEXCOORD_TEXTURE0);
        if (m_pModDriver)
            m_pModDriver->SetModifierParameters(m_dwGeometryKey, nMaterial, &pObject->m_material, &dwFlags);
        if (!(dwFlags & MTRL_KEEP_STATES))
        {
            ApplyMaterialFlags(dwFlags & ~MTRL_MODULATE2X);
            SetMaterialColorConstants(pMaterial->m_data.material.Diffuse);
        }
        if (!m_pCurrentGeometry->GetMaterialTexture(nMaterial))
            SetUntexturedLightmapStages();

        const D3DCOLOR dwBlendColor = GetBlendColor();
        ApplyColorBlend(dwBlendColor, dwFlags);
        for (LVector<SCRTGeometryRangeElem>::Type::const_iterator it = slot.ranges.begin(); it != slot.ranges.end(); ++it)
        {
            if (!it->indexCount)
                continue;
            g_RStateMgr.SetTexture(1, it->GetLightmapTexture());
            DrawRange(*it);
        }
        RestoreColorBlend(dwBlendColor);
        if (!(dwFlags & MTRL_KEEP_STATES))
            RestoreMaterialFlags(dwFlags);
        ResetLightmapStages();
        if (m_pModDriver)
        {
            m_pModDriver->SetModifierValues(m_dwGeometryKey, nMaterial, &dwFlags);
            g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        }
    }
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetTexture(1, NULL);
}

// 0xBF1840
void CObjRendererVS::RenderDynamicMeshes()
{
    CCompoundObj* pObject = static_cast<CCompoundObj*>(m_pCurrentObject);
    int nBaseVertex = 0;
    DWORD dwStartIndex = 0;
    g_RStateMgr.m_pDevice->SetStreamSource(0, m_pObjectVB->GetVertexBuffer(), 0, OBJECT_VB_STRIDE);
    BindIndexBuffer(m_pIndexBuffer);
    if (m_bPointLightDisabled)
        pObject->ApplyLightingTextureState(&m_dwModifierFlags);

    LVector<SCRTGeometryBatchElem*>::Type& batches = m_pCurrentGeometry->m_batches;
    for (LVector<SCRTGeometryBatchElem*>::Type::iterator it = batches.begin(); it != batches.end(); ++it)
    {
        SCRTGeometryBatchElem* pBatch = *it;
        if (!pBatch->usedVertexCount)
            continue;
        const CPrimMtrl* pMaterial = FindMaterial(m_pCurrentGeometry, pBatch->materialId);
        DWORD dwFlags = m_dwModifierFlags | pBatch->dwMaterialFlags;
        if (m_pModDriver)
            m_pModDriver->SetModifierParameters(m_dwGeometryKey, pBatch->materialId, &pObject->m_material, &dwFlags);
        int nTexCoord;
        if (IsReverseAnimated(dwFlags))
        {
            nTexCoord = TEXCOORD_TEXANI1R;
            if (m_bPointLightDisabled)
                SetReverseAnimatedStage();
        }
        else
        {
            nTexCoord = GetMaterialTexCoord(dwFlags);
        }
        SelectVertexShader(TECHNIQUE_STATIC, SelectMaterialLight(dwFlags), nTexCoord);
        if (m_bPointLightDisabled)
        {
            ApplyMaterialFlags(dwFlags);
        }
        else if (!(dwFlags & MTRL_KEEP_STATES))
        {
            ApplyMaterialFlags(dwFlags);
            SetMaterialColorConstants(pMaterial->m_data.material.Diffuse);
        }

        if (!pBatch->vertexBuffer && !BSAssertDialog(2174, s_szObjRendererVSFile, "pBatch->GetVB()"))
            __debugbreak();
        const int bVertices = m_pObjectVB->UploadVertices(pBatch->vertexBuffer, OBJECT_VB_STRIDE * pBatch->usedVertexCount,
                                                          &nBaseVertex);
        const BOOL bIndices = m_pIndexBuffer->SetData(pBatch->indexBuffer, sizeof(WORD) * pBatch->usedIndexCount,
                                                      &dwStartIndex);
        if (bVertices && bIndices)
        {
            SetMaterialTexture(dwFlags, m_pCurrentGeometry->GetMaterialTexture(pBatch->materialId));
            const D3DCOLOR dwBlendColor = GetBlendColor();
            ApplyColorBlend(dwBlendColor, dwFlags);
            g_RStateMgr.DrawIndexedPrimitive(D3DPT_TRIANGLELIST, nBaseVertex, 0, pBatch->usedVertexCount, dwStartIndex,
                                             pBatch->usedIndexCount / 3);
            RestoreColorBlend(dwBlendColor);
        }
        if (!(dwFlags & MTRL_KEEP_STATES))
            RestoreMaterialFlags(dwFlags);
        if (m_pModDriver)
            m_pModDriver->SetModifierValues(m_dwGeometryKey, pBatch->materialId, &dwFlags);
    }
    if (m_bPointLightDisabled)
        pObject->RestoreTextureState(&m_dwModifierFlags);
}

// 0xBF2360
void CObjRendererVS::RenderSkinnedPass(const D3DXMATRIX* pWorld, BOOL bSingleObject)
{
    UNREFERENCED_PARAMETER(pWorld);
    const LVector<CRTSocket*>::Type* pBones = NULL;
    int nTechnique = TECHNIQUE_STATIC;
    if (m_pCurrentGeometryResource->m_bSkinnedPass == 1)
    {
        pBones = GetBonePalette(static_cast<CCompoundObj*>(m_pCurrentObject), m_dwGeometryKey);
        nTechnique = TECHNIQUE_SKINNED;
    }
    SelectVertexShader(nTechnique, LIGHT_NONE, TEXCOORD_TEXTURE0);
    SetVertexStream(m_pCurrentGeometry->m_resource->m_pVertexBuffer);

    DWORD dwFlags = 0;
    const MaterialSlotVector& slots = GetMaterialSlots(m_pCurrentGeometry);
    for (int nMaterial = 0; nMaterial < GetMaterialSlotCount(m_pCurrentGeometry); ++nMaterial)
    {
        const SCRTGeometryMaterialSlotElem& slot = slots[nMaterial];
        if (!slot.triangleCount)
            continue;
        const CPrimMtrl* pMaterial = FindMaterial(m_pCurrentGeometry, nMaterial);
        if (bSingleObject)
        {
            g_RStateMgr.SetTexture(0, m_pCurrentGeometry->GetMaterialTexture(nMaterial));
            dwFlags = pMaterial->m_data.dwFlags & ~MTRL_TWO_SIDED;
            ApplyMaterialFlags(dwFlags | MTRL_MODULATE2X);
            SetMaterialColorConstants(pMaterial->m_data.material.Diffuse);
        }
        else
        {
            g_RStateMgr.SetTexture(0, NULL);
        }
        for (LVector<SCRTGeometryRangeElem>::Type::const_iterator it = slot.ranges.begin(); it != slot.ranges.end(); ++it)
        {
            if (!it->indexCount)
                continue;
            if (pBones)
                UploadBoneMatrices(pBones, GetRangeBones(*it));
            DrawRange(*it);
        }
        if (bSingleObject)
            RestoreMaterialFlags(dwFlags);
    }
    m_pLastBoneSet = NULL;
    ResendFogStates();
}

// 0xBF29A0
void CObjRendererVS::RenderSkinnedMeshes()
{
    CCompoundObj* pObject = static_cast<CCompoundObj*>(m_pCurrentObject);
    m_pLastBoneSet = NULL;
    if (m_bPointLightDisabled)
        pObject->ApplyLightingTextureState(&m_dwModifierFlags);
    const LVector<CRTSocket*>::Type* pBones = GetBonePalette(pObject, m_dwGeometryKey);
    SetVertexStream(m_pCurrentGeometry->m_resource->m_pVertexBuffer);

    const MaterialSlotVector& slots = GetMaterialSlots(m_pCurrentGeometry);
    for (int nMaterial = 0; nMaterial < GetMaterialSlotCount(m_pCurrentGeometry); ++nMaterial)
    {
        const SCRTGeometryMaterialSlotElem& slot = slots[nMaterial];
        if (!slot.triangleCount)
            continue;
        const CPrimMtrl* pMaterial = FindMaterial(m_pCurrentGeometry, nMaterial);
        DWORD dwFlags = m_dwModifierFlags | pMaterial->m_data.dwFlags;
        if (m_pModDriver)
            m_pModDriver->SetModifierParameters(m_dwGeometryKey, nMaterial, &pObject->m_material, &dwFlags);
        int nTexCoord;
        if (IsReverseAnimated(dwFlags))
        {
            nTexCoord = TEXCOORD_TEXANI1R;
            if (m_bPointLightDisabled)
                SetReverseAnimatedStage();
        }
        else if (dwFlags & MTRL_TEX_REVERSE)
        {
            nTexCoord = TEXCOORD_SPEC;
        }
        else
        {
            nTexCoord = GetMaterialTexCoord(dwFlags);
        }
        SelectVertexShader(TECHNIQUE_SKINNED, SelectMaterialLight(dwFlags), nTexCoord);
        if (m_bPointLightDisabled)
        {
            ApplyMaterialFlags(dwFlags);
        }
        else if (!(dwFlags & MTRL_KEEP_STATES))
        {
            ApplyMaterialFlags(dwFlags);
            SetMaterialColorConstants(pMaterial->m_data.material.Diffuse);
        }
        SetMaterialTexture(dwFlags, m_pCurrentGeometry->GetMaterialTexture(nMaterial));

        const D3DCOLOR dwBlendColor = GetBlendColor();
        ApplyColorBlend(dwBlendColor, dwFlags);
        for (LVector<SCRTGeometryRangeElem>::Type::const_iterator it = slot.ranges.begin(); it != slot.ranges.end(); ++it)
        {
            if (!it->indexCount)
                continue;
            UploadBoneMatrices(pBones, GetRangeBones(*it));   // quirk: pBones is not checked here
            DrawRange(*it);
        }
        RestoreColorBlend(dwBlendColor);
        if (!(dwFlags & MTRL_KEEP_STATES) || m_bPointLightDisabled)
            RestoreMaterialFlags(dwFlags);
        if (m_pModDriver)
            m_pModDriver->SetModifierValues(m_dwGeometryKey, nMaterial, &dwFlags);
    }
    if (m_bPointLightDisabled)
        pObject->RestoreTextureState(&m_dwModifierFlags);
    m_pLastBoneSet = NULL;
    ResendFogStates();
}

// 0xBF3B70
void CObjRendererVS::RenderDynamicMeshPass(BOOL bSingleObject)
{
    CCompoundObj* pObject = static_cast<CCompoundObj*>(m_pCurrentObject);
    int nBaseVertex = 0;
    DWORD dwStartIndex = 0;
    g_RStateMgr.m_pDevice->SetStreamSource(0, m_pObjectVB->GetVertexBuffer(), 0, OBJECT_VB_STRIDE);
    BindIndexBuffer(m_pIndexBuffer);
    SelectVertexShader(TECHNIQUE_STATIC, LIGHT_NONE, TEXCOORD_TEXTURE0);

    LVector<SCRTGeometryBatchElem*>::Type& batches = m_pCurrentGeometry->m_batches;
    for (LVector<SCRTGeometryBatchElem*>::Type::iterator it = batches.begin(); it != batches.end(); ++it)
    {
        SCRTGeometryBatchElem* pBatch = *it;
        if (!pBatch->usedVertexCount)
            continue;
        const DWORD dwFlags = pBatch->dwMaterialFlags & ~MTRL_TWO_SIDED;
        if (bSingleObject)
        {
            // The batch's texture, then the geometry's for its material (the original also looks the
            // material record up here and drops it).
            g_RStateMgr.SetTexture(0, pBatch->pTexture);
            g_RStateMgr.SetTexture(0, m_pCurrentGeometry->GetMaterialTexture(pBatch->materialId));
            ApplyMaterialFlags(dwFlags | MTRL_MODULATE2X);
            // The batch's material becomes the model's (diffuse, specular, power).
            SetCompoundVec4(pObject->m_material.rgba[0], pBatch->diffuse);
            SetCompoundVec4(pObject->m_material.rgba[2], pBatch->specular);
            pObject->m_material.power = pBatch->power;
        }

        if (!pBatch->vertexBuffer && !BSAssertDialog(1469, s_szObjRendererVSFile, "pBatch->GetVB()"))
            __debugbreak();
        const int bVertices = m_pObjectVB->UploadVertices(pBatch->vertexBuffer, OBJECT_VB_STRIDE * pBatch->usedVertexCount,
                                                          &nBaseVertex);
        const BOOL bIndices = m_pIndexBuffer->SetData(pBatch->indexBuffer, sizeof(WORD) * pBatch->usedIndexCount,
                                                      &dwStartIndex);
        if (bVertices && bIndices)
        {
            g_RStateMgr.SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
            g_RStateMgr.DrawIndexedPrimitive(D3DPT_TRIANGLELIST, nBaseVertex, 0, pBatch->usedVertexCount, dwStartIndex,
                                             pBatch->usedIndexCount / 3);
        }
        if (bSingleObject)
            RestoreMaterialFlags(dwFlags);
    }
}

// 0xBF3E00
void CObjRendererVS::RenderLightmappedMeshesFixedFunction()
{
    CCompoundObj* pObject = static_cast<CCompoundObj*>(m_pCurrentObject);
    // The shader is unbound and its key forgotten, as in RenderLightmapPass.
    g_RStateMgr.SetVertexShader(NULL);
    m_nCurrentShaderKey = NO_SHADER;
    g_RStateMgr.SetFVF(D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX2);
    SetSoftwareVertexProcessing(FALSE);
    BeginLightmapStages();
    g_RStateMgr.SetRenderState(D3DRS_FOGVERTEXMODE, GetRenderOption() ? D3DFOG_EXP : D3DFOG_LINEAR);
    g_RStateMgr.SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
    SetVertexStream(m_pCurrentGeometry->m_resource->m_pLightmapVertexBuffer);
    BindIndexBuffer(m_pCurrentGeometry->GetLightmapIndexBuffer());

    // m_dwFogOverrideFlags bit 0: the model's own material, unlit by light 0, under a full ambient.
    const BOOL bOwnMaterial = (m_dwFogOverrideFlags & 1) != 0;
    const MaterialSlotVector& slots = GetLightmapMaterialSlots(m_pCurrentGeometry);
    for (int nMaterial = 0; nMaterial < GetMaterialSlotCount(m_pCurrentGeometry); ++nMaterial)
    {
        const SCRTGeometryMaterialSlotElem& slot = slots[nMaterial];
        if (!slot.triangleCount)
            continue;
        const CPrimMtrl* pMaterial = FindMaterial(m_pCurrentGeometry, nMaterial);
        g_RStateMgr.SetTexture(0, m_pCurrentGeometry->GetMaterialTexture(nMaterial));
        DWORD dwFlags = m_dwModifierFlags | pMaterial->m_data.dwFlags;
        if (g_GlobalObj.GetOption1A8() && (dwFlags & MTRL_SELF_LIT_AT_NIGHT))
            g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
        if (m_pModDriver)
            m_pModDriver->SetModifierParameters(m_dwGeometryKey, nMaterial, &pObject->m_material, &dwFlags);
        if (!(dwFlags & MTRL_KEEP_STATES))
        {
            ApplyMaterialFlags(dwFlags & ~MTRL_MODULATE2X);
            if (bOwnMaterial)
            {
                g_RStateMgr.m_pDevice->SetMaterial(AsD3DMaterial(&pObject->m_material));
                g_RStateMgr.LightEnable(0, FALSE);
                g_RStateMgr.SetRenderState(D3DRS_AMBIENT, 0xFFFFFFFF);
            }
            else
            {
                g_RStateMgr.m_pDevice->SetMaterial(AsD3DMaterial(pMaterial));
            }
        }
        if (!m_pCurrentGeometry->GetMaterialTexture(nMaterial))
            SetUntexturedLightmapStages();

        const D3DCOLOR dwBlendColor = GetBlendColor();
        ApplyColorBlend(dwBlendColor, dwFlags);
        for (LVector<SCRTGeometryRangeElem>::Type::const_iterator it = slot.ranges.begin(); it != slot.ranges.end(); ++it)
        {
            if (!it->indexCount)
                continue;
            g_RStateMgr.SetTexture(1, it->GetLightmapTexture());
            DrawRange(*it);
        }
        RestoreColorBlend(dwBlendColor);
        if (bOwnMaterial)
        {
            g_RStateMgr.SetRenderState(D3DRS_AMBIENT, 0);
            g_RStateMgr.LightEnable(0, TRUE);
        }
        if (!(dwFlags & MTRL_KEEP_STATES))
            RestoreMaterialFlags(dwFlags);
        ResetLightmapStages();
        if (m_pModDriver)
        {
            m_pModDriver->SetModifierValues(m_dwGeometryKey, nMaterial, &dwFlags);
            g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        }
    }
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetTexture(1, NULL);
    SetSoftwareVertexProcessing(TRUE);
    BindIndexBuffer(SelectIndexBuffer(m_pCurrentGeometry));
}

// 0xBF46B0
void CObjRendererVS::RenderObjectDepthPass()
{
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    g_RStateMgr.SetTexture(0, NULL);
    CCompoundObj* pObject = static_cast<CCompoundObj*>(m_pCurrentObject);
    m_pModDriver = pObject->GetModDriver();
    m_pItemWorldMatrix = NULL;
    m_bPointLightDisabled = FALSE;
    g_RStateMgr.SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    SetSoftwareVertexProcessing(TRUE);
    D3DXMATRIX* pWorld = m_pObjectWorldMatrix;
    *pWorld = *static_cast<const D3DXMATRIX*>(pObject->GetTransform());
    g_RStateMgr.m_pTransformCache->matWorld = *pWorld;
    g_RStateMgr.m_pDevice->SetTransform(D3DTS_WORLD, pWorld);
    const D3DXVECTOR4 vWhite(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderConstant(VSC_MATERIAL_COLOR, vWhite, 1);
    SetShaderConstant(VSC_MATERIAL_COLOR2, vWhite, 1);
    SetObjectLightConstants(pWorld);
    SetObjectTransformConstants(pWorld);

    m_nCurrentShaderKey = NO_SHADER;
    GeometryMap& geometries = GetGeometries(pObject);
    for (GeometryMap::iterator it = geometries.begin(); it != geometries.end(); ++it)
    {
        m_dwGeometryKey = it->first;
        m_pCurrentGeometry = it->second;
        m_pCurrentGeometryResource = m_pCurrentGeometry->m_resource;
        if (m_pCurrentGeometry->m_hasGeometryData)
            RenderDynamicMeshPass(FALSE);
        BindIndexBuffer(SelectIndexBuffer(m_pCurrentGeometry));
        if (m_pCurrentGeometry->m_resource->m_dwRenderPasses & CResObject::PASS_MESH)
            RenderSkinnedPass(m_pObjectWorldMatrix, FALSE);
        if (m_pCurrentGeometry->m_resource->m_dwRenderPasses & CResObject::PASS_LIGHTMAP)
            RenderLightmapPass(m_pObjectWorldMatrix, FALSE);
    }
    EndObjectPass();
    g_RStateMgr.SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
    g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
}

// 0xBF5700: the static / skinned pass, the lightmap pass (fixed function with software skinning) and
// the dynamic batches.
void CObjRendererVS::RenderMesh()
{
    if (m_pCurrentGeometry->m_resource->m_dwRenderPasses & CResObject::PASS_MESH)
    {
        if (m_pCurrentGeometryResource->m_bSkinnedPass == 1)
            RenderSkinnedMeshes();
        else
            RenderStaticMeshes();
    }
    if (m_pCurrentGeometry->m_resource->m_dwRenderPasses & CResObject::PASS_LIGHTMAP)
    {
        if (g_GlobalObj.IsSoftwareSkinning())
            RenderLightmappedMeshesFixedFunction();
        else
            RenderLightmappedMeshes();
    }
    if (m_pCurrentGeometry->m_hasGeometryData)
        RenderDynamicMeshes();
}

// 0xBF5780
void CObjRendererVS::RenderMeshTwoSided()
{
    static const DWORD s_adwCullMode[2] = { D3DCULL_CW, D3DCULL_CCW };
    for (int nSide = 0; nSide < 2; ++nSide)
    {
        g_RStateMgr.SetRenderState(D3DRS_CULLMODE, s_adwCullMode[nSide]);
        RenderMesh();
    }
}
