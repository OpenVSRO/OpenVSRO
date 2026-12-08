#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof
#include <d3d9.h>                   // IDirect3D9, IDirect3DDevice9, D3DCAPS9, D3DFORMAT
#include <d3dx9math.h>              // D3DXVECTOR3, D3DXMATRIX
#include "Client/Resource/ResourceMgr.h"            // CResourceMgr
#include "Client/Graphics/IObjRenderer.h"
#include "Client/Effect/EasyFx/IEasyFxSystem.h"

class IDxSound;
class IFileManager;

// CGlobalObj (RTTI .?AVCGlobalObj@@, vftable 0xE0AD2C, one slot: the scalar deleting destructor
// 0xBC2050): the engine's render context. The only instance is g_GlobalObj (0x01112FB0, constructed by
// the static initializer 0xD79100, destroyed at exit by 0xD7E5F0); the game reaches it through
// one-instruction thunks (0xBBDA50 .. 0xBBDC00: mov ecx, offset g_GlobalObj / jmp member) that the
// callers inline. It owns the resource manager, the object renderer, the 4 MB texture scratch buffer
// and two matrix blocks, holds the D3D objects / capabilities of the device, the file managers of the
// packs, the effect manager (EasyFx) and the render options.
// sizeof 0x1EC: the constructor writes up to +0x1E8; the next global, the page pool 0x011131A0, starts
// at +0x1F0.
class CGlobalObj
{
public:
    enum
    {
        FILE_MANAGER_COUNT    = 3,          // 0 data, 1 particles, 2 data (the extra pack if any)
        SCRATCH_BUFFER_SIZE   = 0x400000,   // the texture scratch buffer (SetScratchBuffer)
        MAX_SKIN_BONES_LOW    = 20,         // the matrix palette of the software / low-caps skinning
        SKINNING_AUTO         = -1          // InitDeviceCaps: choose the skinning from the caps
    };

    // 0xBC1970: every pointer NULL, the view direction (0, 0, 1), the render options, the 192-byte
    // block of g_globalObjPool192, the 4 MB scratch buffer (published by SetScratchBuffer) and a new
    // CResourceMgr.
    CGlobalObj();
    // 0xBC1F90 (scalar deleting 0xBC2050, slot 0): ReleaseRendererResources, then the resource
    // manager is deleted.
    virtual ~CGlobalObj();

    // 0xBC1B30 (index InitDeviceCaps; CGame on GFXMSG 0x800 through the thunk 0xBBDB80): keep the D3D
    // objects, give the device to the render-state cache (CRStateMgr::SetDevice, inlined) and to the
    // texture page manager; then read the device caps: the matrix palette of the vertex-shader
    // skinning is (MaxVertexShaderConst - 26) / 3 - 1; without vs_1_1, with fewer than 20 bones, on a
    // software device (D3DDEVTYPE_SW) or when nSkinning forces it (neither -1 nor 0) the software
    // skinning is used (20 bones, the detail level 0). Then the two matrix blocks, the object
    // renderer and the bump-map format.
    void InitDeviceCaps(IDirect3D9* pD3D, IDirect3DDevice9* pDevice, int nSkinning);
    // 0xBC1E10 (index ReleaseRendererResources; CGame after GFXMSG 0x803, thunk 0xBBDB90, and the
    // destructor): destroy the object renderer, forget the device / audio device / file managers, give
    // the blocks back to their pools, free the scratch buffer and clear the resource manager.
    void ReleaseRendererResources();
    // 0xBC11C0 (CGame::ApplyGameOptions through the thunk 0xBBDAB0): the detail level of the option
    // dialog; always 0 with the software skinning.
    void SetDetailLevel(int nDetailLevel);
    // 0xBC12D0: the bump-map texture format: D3DFMT_V8U8 (60) with D3DTEXOPCAPS_BUMPENVMAP, else
    // D3DFMT_L6V5U5 (61) / D3DFMT_X8L8V8U8 (62) with D3DTEXOPCAPS_BUMPENVMAPLUMINANCE, else 0.
    void SelectBumpMapTextureFormat();
    // 0xBC13D0: replace the object renderer by a new CObjRendererVS (slot 1 creates it). FALSE (and
    // no renderer) when it cannot be created.
    BOOL CreateObjectRenderer();
    // 0xBC1490 (reached only through the thunk 0xBBDA80; CPSMission / CPSOuterInterface each frame):
    // count the frame (+0x188), commit the deferred 3D-listener settings of the audio device, then
    // advance the effect clock by nElapsedMs: the remainder (+0x168, reset by a negative time)
    // collects the milliseconds and m_dwEffectTime receives the whole 50 ms ticks taken from it
    // (0 when less than one tick); the time itself is kept at +0x1D8.
    void AdvanceFrameClock(int nElapsedMs);
    // 0xBC1690 (thunk 0xBBDBD0): the view and projection of the frame: to the effect manager, the
    // render-state cache's transform block and the device; the view kept, view * projection
    // computed. 0.
    int  SetViewProjectionMatrices(const D3DXMATRIX* pView, const D3DXMATRIX* pProjection);
    // 0xBC1FC0 (index SetEnvironmentParameter, thunk 0xBBDC00): the texture LOD option, applied to
    // every cached texture (CTextureRuntime::SetLOD). Nothing without a resource manager.
    void SetTextureLOD(int nLOD);

    // The inline accessors (the thunks 0xBBDxxx inline them).
    CResourceMgr*        GetResourceManager() const          { return m_pResourceMgr; }        // 0xBC1020
    IObjRenderer*        GetRenderer() const                 { return m_pRenderer; }           // 0xBC1030
    IEasyFxSystem*  GetEffectManager() const            { return m_pEffectManager; }      // 0xBC1070
    void SetEffectManager(IEasyFxSystem* pManager)      { m_pEffectManager = pManager; }  // 0xBC1080
    IDxSound*            GetAudioDevice() const              { return m_pAudioDevice; }        // 0xBC10A0
    void SetAudioDevice(IDxSound* pAudioDevice)              { m_pAudioDevice = pAudioDevice; }// 0xBC1090
    IDirect3D9*          GetD3D() const                      { return m_pD3D; }                // 0xBC10D0
    LONG                 GetSoundVolume() const              { return m_lSoundVolume; }        // 0xBC10B0
    IFileManager* GetFileManager(int nIndex) const           { return m_apFileManager[nIndex]; }  // 0xBC1530
    void SetFileManager(int nIndex, IFileManager* pFM)       { m_apFileManager[nIndex] = pFM; }   // 0xBC1520
    D3DXVECTOR3*         GetViewDirectionAddress()           { return &m_vViewDirection; }     // 0xBC1060
    void SetViewDirection(const D3DXVECTOR3& vDirection)     { m_vViewDirection = vDirection; }// 0xBC1040
    D3DCAPS9*            GetCapsAddress()                    { return &m_caps; }               // 0xBC10E0
    D3DFORMAT            GetBumpMapFormat() const            { return m_bumpMapFormat; }       // 0xBC10F0
    DWORD                GetEffectTime() const               { return m_dwEffectTime; }        // 0xBC1100
    BYTE*                GetScratchBuffer() const            { return m_pScratchBuffer; }      // 0xBC0FC0
    DWORD                GetOption188() const                { return m_dwOption188; }         // 0xBC0FF0
    void SetProgramType(DWORD dwValue)                         { m_dwProgramType = dwValue; }      // 0xBC1000
    DWORD GetProgramType() const                             { return m_dwProgramType; }       // 0xBC1010 (0: PROGRAM_CLIENT)
    DWORD                GetOption1A8() const                { return m_dwOption1A8; }         // 0xBC0FD0
    void SetOption1A8(DWORD dwValue)                         { m_dwOption1A8 = dwValue; }      // 0xBC0FE0 (thunk 0xBBDBF0; SWorld::UpdateWorld: 1 at night)
    // 0xBC1240 (CObjRenderer::RestoreDeviceObjects): whether the device created the occlusion query.
    void SetOcclusionQueryAvailable(BOOL bAvailable)         { m_bOcclusionQueryAvailable = bAvailable; }
    BOOL IsOcclusionQueryAvailable() const                   { return m_bOcclusionQueryAvailable; }  // inlined reads
    // 0xBC1230 (thunk 0xBBDAD0; SWorld::SetOption 11): the occlusion test of the flare particles.
    void SetOption1A4(DWORD dwValue)                         { m_bParticleOcclusionTest = dwValue; }
    BOOL IsParticleOcclusionTestEnabled() const              { return m_bParticleOcclusionTest; }    // inlined reads
    // 0xBC1250 (thunk 0xBBDAF0; SWorld's reflection pass turns it off): the particles are drawn.
    void SetParticleRenderEnabled(BOOL bEnabled)             { m_bParticleRenderEnabled = bEnabled; }
    BOOL IsParticleRenderEnabled() const                     { return m_bParticleRenderEnabled; }    // 0xBBDF90 (inlined)
    // 0xBBDF80 (the free setter writes the field directly; SWorld from the light diffuse colour): the
    // object light colour (CRTModEnvMap's texture factor).
    void SetObjectLightColor(D3DCOLOR dwColor)               { m_dwObjectLightColor = dwColor; }
    D3DCOLOR GetObjectLightColor() const                     { return m_dwObjectLightColor; }
    // 0xBC1140 (thunk 0xBBDAA0; SWorld's scene): the light direction of the object shaders.
    void SetObjectLightDirection(const D3DXVECTOR3& vDirection) { m_vObjectLightDirection = vDirection; }
    // 0xBC11F0 (thunk 0xBBDB10; SWorld::SetOption 14): a changed value is kept and every object the
    // resource manager registered is notified (CResourceMgr::NotifyAllRegisteredObjects).
    void SetOption19C(DWORD dwValue);
    // The inlined reads of the object passes: the bump / environment passes of the CRTMod* modifiers
    // (+0x198), the CPU-blended dynamic meshes (+0x19C, SetOption19C) and the level of detail below which
    // they are blended (+0x1A0).
    BOOL                 IsBumpMappingEnabled() const        { return m_dw198; }
    BOOL                 IsDynamicBatchEnabled() const       { return m_dw19C; }
    int                  GetBlendLodThreshold() const        { return (int)m_dw1A0; }
    int                  GetDetailLevel() const              { return m_nDetailLevel; }
    const D3DXMATRIX*    GetViewProjection() const           { return m_pViewProjection; }   // 0xBBDF70
    const D3DXMATRIX*    GetView() const                     { return m_pView; }
    DWORD                GetOption1B4() const                { return m_dwOption1B4; }         // 0xBC1120
    // 0xBC1130 (thunk 0xBBDA70): 1 while the local player is created (CPSCharacterSelect /
    // CPSCharacterCreate* preview, the character data packet), read by CPrimTexture.
    void SetOption1B4(DWORD dwValue)                         { m_dwOption1B4 = dwValue; }
    DWORD                GetOption1D8() const                { return m_dwOption1D8; }         // 0xBC1110
    BOOL                 IsSoftwareSkinning() const          { return m_bSoftwareSkinning; }   // 0xBC0FB0
    // 0xBC1170: a copy of the object light direction.
    D3DXVECTOR3* GetObjectLightDirection(D3DXVECTOR3* pOut) const { *pOut = m_vObjectLightDirection; return pOut; }

public:
    IDirect3D9*          m_pD3D;                                  // +0x004
    IDirect3DDevice9*    m_pDevice;                               // +0x008
    IDxSound*            m_pAudioDevice;                          // +0x00C (CGame::Startup)
    IFileManager*        m_apFileManager[FILE_MANAGER_COUNT];     // +0x010
    CResourceMgr*        m_pResourceMgr;                          // +0x01C (owned)
    IObjRenderer*        m_pRenderer;                             // +0x020 the CObjRendererVS (owned)
    IEasyFxSystem*  m_pEffectManager;                        // +0x024 the EasyFx manager (InitializeEasyFx)
    D3DXVECTOR3          m_vViewDirection;                        // +0x028 the camera's normalized view direction
                                                                  //        (CGame::PrepareSceneRendering)
    D3DCAPS9             m_caps;                                  // +0x034 the device caps (InitDeviceCaps)
    D3DFORMAT            m_bumpMapFormat;                         // +0x164 SelectBumpMapTextureFormat
    DWORD                m_dw168;                                 // +0x168
    DWORD                m_dwEffectTime;                          // +0x16C the time the effects are advanced to
    LONG                 m_lSoundVolume;                          // +0x170 the effect-sound volume (DirectSound
                                                                  //        attenuation; inlined setter 0xBBDB30,
                                                                  //        CGEffSoundBody::SetMasterVolume)
    DWORD                m_dw174;                                 // +0x174
    DWORD                m_dw178;                                 // +0x178
    D3DXVECTOR3          m_vObjectLightDirection;                 // +0x17C (0x0111312C) not set by the constructor
    DWORD                m_dwOption188;                           // +0x188
    BYTE*                m_pScratchBuffer;                        // +0x18C SCRATCH_BUFFER_SIZE bytes (operator new)
    DWORD                m_dwProgramType;                         // +0x190 0: the client (PROGRAM_CLIENT); the tools set it
    int                  m_nDetailLevel;                          // +0x194 SetDetailLevel
    DWORD                m_dw198;                                 // +0x198
    DWORD                m_dw19C;                                 // +0x19C 1
    DWORD                m_dw1A0;                                 // +0x1A0 1
    BOOL                 m_bParticleOcclusionTest;                // +0x1A4 (0x01113154) 1
    DWORD                m_dwOption1A8;                           // +0x1A8
    BOOL                 m_bOcclusionQueryAvailable;              // +0x1AC (0x0111315C) 1
    BOOL                 m_bParticleRenderEnabled;                // +0x1B0 (0x01113160) 1
    DWORD                m_dwOption1B4;                           // +0x1B4 1
    DWORD                m_dw1B8;                                 // +0x1B8 2
    void*                m_pBlock192;                             // +0x1BC a zeroed 192-byte block of
                                                                  //        g_globalObjPool192 (CFrustum's scratch
                                                                  //        matrix, UpdateFromMatrices)
    D3DXMATRIX*          m_pViewProjection;                       // +0x1C0 view * projection (64-byte pool block)
    D3DXMATRIX*          m_pView;                                 // +0x1C4 the view (64-byte pool block)
    int                  m_nMaxBoneInfluences;                    // +0x1C8 2: the bone influences a skinned
                                                                  //        vertex keeps (MeshDataBlock)
    int                  m_nMaxSkinBones;                         // +0x1CC the matrix palette size (InitDeviceCaps)
    int                  m_nSoundVolumeMin;                       // +0x1D0 (0x01113180) -3000: the lowest 3D sound volume (CPrimSound)
    int                  m_nSoundVolumeMax;                       // +0x1D4 (0x01113184) 0: the highest 3D sound volume
    DWORD                m_dwOption1D8;                           // +0x1D8
    int                  m_nTextureLOD;                           // +0x1DC SetTextureLOD
    D3DCOLOR             m_dwObjectLightColor;                    // +0x1E0 (0x01113190) 0xFFFFFFFF
    DWORD                m_bManyCharacters;                       // +0x1E4 (0x01113194) 100+ characters exist: the
                                                                  //        animation frame skipping is on (inline setter 0xBBDB00)
    BOOL                 m_bSoftwareSkinning;                     // +0x1E8 (the buffer creation mode)

private:
    CGlobalObj(const CGlobalObj&);              // not defined
    CGlobalObj& operator=(const CGlobalObj&);   // not defined
};
C_ASSERT(offsetof(CGlobalObj, m_pD3D)              == 0x004);
C_ASSERT(offsetof(CGlobalObj, m_apFileManager)     == 0x010);
C_ASSERT(offsetof(CGlobalObj, m_pResourceMgr)      == 0x01C);
C_ASSERT(offsetof(CGlobalObj, m_pRenderer)         == 0x020);
C_ASSERT(offsetof(CGlobalObj, m_pEffectManager)    == 0x024);
C_ASSERT(offsetof(CGlobalObj, m_vViewDirection)    == 0x028);
C_ASSERT(offsetof(CGlobalObj, m_caps)              == 0x034);
C_ASSERT(offsetof(CGlobalObj, m_bumpMapFormat)     == 0x164);
C_ASSERT(offsetof(CGlobalObj, m_dwEffectTime)      == 0x16C);
C_ASSERT(offsetof(CGlobalObj, m_lSoundVolume)      == 0x170);
C_ASSERT(offsetof(CGlobalObj, m_vObjectLightDirection) == 0x17C);
C_ASSERT(offsetof(CGlobalObj, m_bParticleOcclusionTest) == 0x1A4);
C_ASSERT(offsetof(CGlobalObj, m_bOcclusionQueryAvailable) == 0x1AC);
C_ASSERT(offsetof(CGlobalObj, m_bParticleRenderEnabled) == 0x1B0);
C_ASSERT(offsetof(CGlobalObj, m_dwObjectLightColor) == 0x1E0);
C_ASSERT(offsetof(CGlobalObj, m_pScratchBuffer)    == 0x18C);
C_ASSERT(offsetof(CGlobalObj, m_nDetailLevel)      == 0x194);
C_ASSERT(offsetof(CGlobalObj, m_pBlock192)         == 0x1BC);
C_ASSERT(offsetof(CGlobalObj, m_pViewProjection)   == 0x1C0);
C_ASSERT(offsetof(CGlobalObj, m_nMaxSkinBones)     == 0x1CC);
C_ASSERT(offsetof(CGlobalObj, m_nTextureLOD)       == 0x1DC);
C_ASSERT(offsetof(CGlobalObj, m_bSoftwareSkinning) == 0x1E8);
C_ASSERT(sizeof(CGlobalObj)                        == 0x1EC);

// 0x01112FB0: the render context.
extern CGlobalObj g_GlobalObj;
