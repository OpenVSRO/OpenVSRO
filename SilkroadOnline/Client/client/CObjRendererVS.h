#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3d9.h>
#include <d3dx9math.h>
#include "BSLib/PoolStl.h"        // LHashMap / LVector
#include "CObjRenderer.h"

class CVertexShader;
class CRTGeometry;
class CRTSocket;
class CRTSocket;

// CObjRendererVS (RTTI .?AVCObjRendererVS@@, vftable 0xE0BC74, 39 slots) : public CObjRenderer. The
// vertex-shader object renderer (source "TOOLS & PLUGINS\SimpleViewer\objengine\ObjRendererVS.cpp"), the
// only concrete renderer: CGlobalObj::CreateObjectRenderer (0xBC13D0) creates it. It compiles the
// permutations of the object vertex shaders (shader\vss0.c / vss2.c, keyed technique / light / texture
// coordinates / fog), keeps the light and fog constants of the shaders and draws the models of the queue
// pass by pass (the mesh passes, RenderStaticMeshes .. RenderMeshTwoSided, are the second half of the
// port). sizeof 0x140 (the factory allocates 0x140).
class CObjRendererVS : public CObjRenderer
{
public:
    // The vertex-shader permutations: key = 1000 * technique + 100 * light + 10 * texture coordinates +
    // fog (CreateVertexShaders builds them, SelectVertexShader binds one).
    enum
    {
        TECHNIQUE_STATIC   = 0,     // "SKIN0": position, normal, one texture coordinate
        TECHNIQUE_SKINNED  = 1,     // "SKIN2": + blend weight / indices (vs_2_0 position path in software)
        TECHNIQUE_LIGHTMAP = 2,     // "SKIN0" with a float4 texture coordinate (VS_UV_..._LIGHTMAP)
        TECHNIQUE_COUNT    = 3,

        LIGHT_DIRECTIONAL  = 0,     // "DIRECT"
        LIGHT_POINT        = 1,     // "PLIGHT"
        LIGHT_NONE         = 2,     // "NOLIGHT" (always with FOG_NONE)
        LIGHT_COUNT        = 3,

        TEXCOORD_TEXTURE0  = 0,
        TEXCOORD_SPEC      = 1,     // sphere map
        TEXCOORD_MULTITEX  = 2,
        TEXCOORD_TEXANI0   = 3,
        TEXCOORD_TEXANI1   = 4,
        TEXCOORD_TEXANI1R  = 5,
        TEXCOORD_COUNT     = 6,     // TEXTURE0 SPEC MULTITEX TEXANI0 TEXANI1 TEXANI1R (the lightmap: 1)

        FOG_LINEAR         = 0,
        FOG_LINEAR_HEIGHT  = 1,
        FOG_EXP            = 2,
        FOG_EXP_HEIGHT     = 3,
        FOG_NONE           = 4,
        FOG_COUNT          = 5,

        NO_SHADER          = -1     // m_nCurrentShaderKey: nothing bound
    };

    // The vertex-shader constant registers the object passes write.
    enum
    {
        VSC_WORLD_VIEW_PROJECTION = 0,  // 4: transpose(world * view * projection)
        VSC_WORLD_VIEW            = 4,  // 4: transpose(world * view)
        VSC_LIGHT_DIRECTION       = 9,  // the negated light direction in object space
        VSC_MATERIAL_COLOR        = 10, // the object colour (times the light 0 ambient)
        VSC_MATERIAL_COLOR2       = 11,
        VSC_POINT_LIGHT_POSITION  = 12, // in object space
        VSC_POINT_LIGHT_COLOR     = 13, // ambient / 1.67
        VSC_POINT_LIGHT_MATERIAL  = 14, // the material colour times the light 1 diffuse
        VSC_POINT_LIGHT_ATTENUATION = 15,
        VSC_FOG                   = 16, // start, end, 1 / (end - start), density
        VSC_ENVIRONMENT_MATRIX    = 17, // 4: transpose(world * view * m_pEnvironmentMatrix), no translation
        VSC_WORLD_POSITION        = 21, // the world translation row
        VSC_HEIGHT_FOG            = 22, // bottom, top, 1 / scale, strength
        VSC_SCRATCH_MATRIX        = 26, // 3 (ResetShaderConstants: identity)
        VSC_BONE_MATRICES         = 29  // 3 per bone (UploadBoneMatrices)
    };

    enum
    {
        MAX_SCALED_SOCKETS = 200        // RenderScaledObject's saved socket scales (the sockets it scales)
    };

    // The material flags of the mesh passes (the material's / batch's dwMaterialFlags ORed with
    // m_dwModifierFlags) beyond CObjRenderer's MTRL_*: the texture coordinates of the shader and where
    // the material texture goes.
    enum
    {
        MTRL_TEX_REVERSE    = 0x00200000,  // with MTRL_TEX_ANIMATED: TEXCOORD_TEXANI1R (the skinned pass
                                           // alone: TEXCOORD_SPEC)
        MTRL_TEX_ANIMATED1  = 0x00400000,  // TEXCOORD_TEXANI1
        MTRL_TEX_SPHERE_MAP = 0x01000000,  // TEXCOORD_SPEC
        MTRL_TEX_MULTI      = 0x02000000,  // TEXCOORD_MULTITEX
        MTRL_TEX_ANIMATED   = 0x08000000,  // TEXCOORD_TEXANI0
        MTRL_KEEP_STATES    = 0x10000000,  // no ApplyMaterialFlags / material colour for this material
        MTRL_TEXTURE_STAGE1 = 0x80000000   // the material texture goes to stage 1, not 0
    };

    typedef LHashMap<int, CVertexShader*>::Type VertexShaderMap;

    CObjRendererVS();                                                                     // 0xBF7640
    virtual ~CObjRendererVS();                                                            // 0xBF7710 (scalar deleting 0xBF77F0)

    virtual BOOL Create();                                                                // slot 1  0xBF77D0
    virtual void Release();                                                               // slot 2  0xBF6560
    virtual void SetFog(float fStart, float fEnd, float fDensity);                        // slot 14 0xBEEB80
    virtual void SetHeightFog(float fBottom, float fTop, float fScale, float fStrength);   // slot 15 0xBEEC30
    virtual void SetLight(const D3DLIGHT9* pLight);                                       // slot 17 0xBEE030
    virtual void ClearTexture();                                                          // slot 20 0xBEEFD0
    virtual void RenderObjectWithoutTranslation(ICompoundObj* pModel);                    // slot 21 0xBF4FB0
    virtual void RenderScaledObject(ICompoundObj* pModel, float fScale, D3DCOLOR dwBlendColor); // slot 22 0xBF4B00
    virtual void RenderObject(ICompoundObj* pModel);                                      // slot 23 0xBF5370
    virtual void RenderUnlitObject(ICompoundObj* pModel);                                 // slot 24 0xBF1D90
    virtual void SetDirectionalLight(const D3DLIGHT9* pLight);                            // slot 25 0xBEECC0
    virtual void SetPointLight(const D3DLIGHT9* pLight);                                  // slot 26 0xBEEDE0
    virtual void BeginOverlayPass(IDirect3DBaseTexture9* pTexture);                       // slot 33 0xBF3660
    virtual void EndOverlayPass();                                                        // slot 34 0xBF38E0
    virtual void RenderObjectEffects(ICompoundObj* pModel);                               // slot 35 0xBEE080
    virtual void ResetShaderConstants();                                                  // slot 36 0xBEEAA0
    virtual void RenderQueuedObjects();                                                   // slot 37 0xBEE060
    virtual void RenderObjects(int nCount, const LVector<SRenderItem>::Type* pItems);     // slot 38 0xBF5830

    // 0xBEEF60 (free in the binary): software vertex processing on a mixed device while bSoftware and the
    // software skinning is on, else hardware; cached in g_RStateMgr.
    static void SetSoftwareVertexProcessing(BOOL bSoftware);

protected:
    // 0xBF67C0 (Create): compile every vertex-shader permutation into m_mapVertexShaders (only with the
    // data file manager), the environment / slot-12 matrix blocks, then ResetShaderConstants.
    void CreateVertexShaders();
    // 0xBF05E0: bind the permutation of nTechnique / nLight / nTexCoord; the fog follows the render
    // option (exp in a dungeon) and mode (height fog), none without lighting. Cached in m_nCurrentShaderKey.
    void SelectVertexShader(int nTechnique, int nLight, int nTexCoord);
    // 0xBF0310: the bone palette of a skinned mesh (the sockets pBoneIndices selects) from register 29, 3
    // registers a bone; skipped for the set uploaded last.
    void UploadBoneMatrices(const LVector<CRTSocket*>::Type* pBones, const LVector<WORD>::Type* pBoneIndices);

    // The object constants of the passes (shared by RenderObject .. RenderObjects): the point light
    // position and the light direction in object space (over the scratch inverse world), then the
    // world translation, world * view and world * view * projection.
    void SetObjectLightConstants(const D3DXMATRIX* pWorld);
    void SetObjectTransformConstants(const D3DXMATRIX* pWorld);
    // The end of every per-object pass: no shader bound, the hardware vertex processing back.
    void EndObjectPass();
    // The index buffer of the geometry's level of detail (the base one when that level has none).
    static IIndexBuffer<unsigned short>* SelectIndexBuffer(CRTGeometry* pGeometry);

    // The mesh passes over m_pCurrentGeometry of m_pCurrentObject (the per-object slots above call them).
    // Each walks the material slots of the geometry's level of detail and draws every index range of a
    // used slot; the material, the modifier driver and the queue item's blend colour set the states.
    // 0xBF0E20: the static (vertex shader TECHNIQUE_STATIC) meshes from the resource's vertex buffer.
    void RenderStaticMeshes();
    // 0xBF0890: the lightmap meshes without a vertex shader (XYZ|NORMAL|TEX2); bSingleObject: with the
    // material textures, colours and the lightmaps, else untextured (the depth pass). pWorld is unused.
    void RenderLightmapPass(const D3DXMATRIX* pWorld, BOOL bSingleObject);
    // 0xBF1250: the lightmap meshes through the TECHNIQUE_LIGHTMAP shaders (RenderMesh).
    void RenderLightmappedMeshes();
    // 0xBF1840: the CPU-built batches of the geometry (dynamic batching), streamed through the object
    // vertex / index buffers. (__usercall in the binary: its bpl "argument" is garbage from the callers.)
    void RenderDynamicMeshes();
    // 0xBF2360: the static / skinned meshes unlit (LIGHT_NONE); bSingleObject: with the material
    // textures and colours, else untextured (the depth pass). pWorld is unused.
    void RenderSkinnedPass(const D3DXMATRIX* pWorld, BOOL bSingleObject);
    // 0xBF29A0: the skinned meshes (TECHNIQUE_SKINNED) with the bone palette of each range.
    void RenderSkinnedMeshes();
    // 0xBF3B70: the dynamic batches unlit; bSingleObject: the batches' textures and materials too.
    void RenderDynamicMeshPass(BOOL bSingleObject);
    // 0xBF3E00: RenderLightmappedMeshes with the fixed-function pipeline (software skinning).
    void RenderLightmappedMeshesFixedFunction();
    // 0xBF46B0 (RenderScaledObject): the current object untextured, depth-tested without depth writes.
    void RenderObjectDepthPass();
    // 0xBF5700 (RenderObjects): the passes of the geometry's resource. (__usercall, as RenderDynamicMeshes.)
    void RenderMesh();
    // 0xBF5780 (RenderObjects): RenderMesh's passes twice, culling clockwise then counter-clockwise.
    void RenderMeshTwoSided();

    // The helpers of the mesh passes (inlined in the binary).
    // The shader constants of a material colour: c11 = colour * light 0 diffuse, c14 (with the point
    // light) = colour * light 1 diffuse.
    void SetMaterialColorConstants(const D3DCOLORVALUE& diffuse);
    // LIGHT_DIRECTIONAL / LIGHT_POINT, LIGHT_NONE for a self-lit material at night.
    int  SelectMaterialLight(DWORD dwMaterialFlags) const;
    // The queue item's blend colour (the model's packed colour without an item matrix).
    D3DCOLOR GetBlendColor() const;
    // The model's lightmap stage-1 colour operation around the lightmap passes.
    void BeginLightmapStages();
    void SetUntexturedLightmapStages();
    void ResetLightmapStages();

public:
    VertexShaderMap             m_mapVertexShaders;         // +0xF0  key -> owned shader
    D3DXMATRIX*                 m_pEnvironmentMatrix;       // +0x118 matrix-pool block, scale 0.8 (CreateVertexShaders)
    const LVector<WORD>::Type*  m_pLastBoneSet;             // +0x11C UploadBoneMatrices' cache
    DWORD                       m_dwFogOverrideFlags;       // +0x120 the +0x74 of the last fog-override model
                                                            //        (bit 0: colour not lit by the light 0 ambient)
    D3DXVECTOR3                 m_vPointLightPosition;      // +0x124 SetPointLight
    D3DXVECTOR3                 m_vNegatedLightDirection;   // +0x130 SetDirectionalLight
    int                         m_nCurrentShaderKey;        // +0x13C NO_SHADER when none is bound
};

C_ASSERT(sizeof(LHashMap<int, CVertexShader*>::Type) == (sizeof(void*) == 8 ? 64 : 0x28));
C_ASSERT(offsetof(CObjRendererVS, m_mapVertexShaders) == (sizeof(void*) == 8 ? 344 : 0xF0));
C_ASSERT(offsetof(CObjRendererVS, m_pEnvironmentMatrix) == (sizeof(void*) == 8 ? 408 : 0x118));
C_ASSERT(offsetof(CObjRendererVS, m_pLastBoneSet) == (sizeof(void*) == 8 ? 416 : 0x11C));
C_ASSERT(offsetof(CObjRendererVS, m_dwFogOverrideFlags) == (sizeof(void*) == 8 ? 424 : 0x120));
C_ASSERT(offsetof(CObjRendererVS, m_vPointLightPosition) == (sizeof(void*) == 8 ? 428 : 0x124));
C_ASSERT(offsetof(CObjRendererVS, m_vNegatedLightDirection) == (sizeof(void*) == 8 ? 440 : 0x130));
C_ASSERT(offsetof(CObjRendererVS, m_nCurrentShaderKey) == (sizeof(void*) == 8 ? 452 : 0x13C));
C_ASSERT(sizeof(CObjRendererVS) == (sizeof(void*) == 8 ? 456 : 0x140));
