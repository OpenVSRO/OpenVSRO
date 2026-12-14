#include "SBumpTexture.h"
#include "CPrimTexture.h"
#include <string.h>
#include "ModDataBumpEnv.h"
#include "CRTModBumpEnv.h"
#include "CGlobalObj.h"   // g_GlobalObj (0x01112FB0): the render context
#include "CRStateMgr.h"   // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device

extern "C" void __cdecl _invalid_parameter_noinfo(void);   // CRT: _SECURE_SCL range-check trap

// Module globals (addresses in comments; named, not raw g_dword_).
extern int g_renderPassCounter_11143BC;    // 0x11143BC  running stage-token allocation counter

// The animated mesh/material subobject m_field04 points to. Only the fields the passes touch are modeled.


static DWORD FloatBits(float value)
{
    DWORD bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

// 0xC83E20
CRTModBumpEnv::CRTModBumpEnv()
{
    // CRTMod::CRTMod ran first; the compiler installs the CRTModBumpEnv vftable.
    m_stage0 = 1;
    m_stage1 = 2;
    m_pApply[0] = &CRTModBumpEnv::ApplyBumpPass0;
    m_pApply[1] = &CRTModBumpEnv::ApplyBumpPass1;
    m_field18   = 4;    // mod-type id
}

// 0xC83AC0 (real dtor; scalar-deleting thunk 0xC83AE0 is compiler-generated).
CRTModBumpEnv::~CRTModBumpEnv() {}

// 0xC83C30 (vslot 4)
INT_PTR CRTModBumpEnv::Reserved04(int id, INT_PTR param2, int* /*pStateFlags*/)
{
    int result = MeetsContextThreshold();
    if (!result || !g_GlobalObj.IsBumpMappingEnabled())
        return result;

    const ModDataBumpEnv* pMesh = reinterpret_cast<const ModDataBumpEnv*>(m_field04);
    if (pMesh->m_word3 != id)
        return result;

    m_stage0 = ++g_renderPassCounter_11143BC;
    m_stage1 = ++g_renderPassCounter_11143BC;

    SBumpTexture* entry = pMesh->m_bumpTextures.at(id);
    if (!entry || !entry->pTexture)
        return result;
    IDirect3DBaseTexture9* bumpStage = entry->pTexture->m_runtime.GetTexture();
    g_RStateMgr.SetTexture(m_stage0, reinterpret_cast<IDirect3DBaseTexture9*>(bumpStage));
    g_RStateMgr.SetTextureStageState(m_stage0, D3DTSS_TEXCOORDINDEX, 0);
    if (g_GlobalObj.GetBumpMapFormat() == D3DFMT_V8U8)   // 0xBC10F0
        g_RStateMgr.SetTextureStageState(m_stage0, D3DTSS_COLOROP, 22);
    else
        g_RStateMgr.SetTextureStageState(m_stage0, D3DTSS_COLOROP, 23);
    g_RStateMgr.SetTextureStageState(m_stage0, D3DTSS_COLORARG1, 2);
    g_RStateMgr.SetTextureStageState(m_stage0, D3DTSS_COLORARG2, 1);
    g_RStateMgr.SetTextureStageState(m_stage0, D3DTSS_BUMPENVMAT00, FloatBits(pMesh->m_fBump34));
    g_RStateMgr.SetTextureStageState(m_stage0, D3DTSS_BUMPENVMAT01, FloatBits(pMesh->m_fBump38));
    g_RStateMgr.SetTextureStageState(m_stage0, D3DTSS_BUMPENVMAT10, FloatBits(pMesh->m_fBump3C));
    g_RStateMgr.SetTextureStageState(m_stage0, D3DTSS_BUMPENVMAT11, FloatBits(pMesh->m_fBump40));

    // The renderer's sphere-map environment texture (IObjRenderer slot 9).
    g_RStateMgr.SetTexture(m_stage1, g_GlobalObj.GetRenderer()->GetEnvironmentTexture(pMesh->m_param1));   // 0xBC1030
    g_RStateMgr.SetTextureStageState(m_stage1, D3DTSS_TEXCOORDINDEX, pMesh->m_param2);

    return m_pApply[pMesh->m_param3](this);
}

// 0xC83BA0 (vslot 5)
INT_PTR CRTModBumpEnv::Reserved05(int id, int* /*pStateFlags*/)
{
    int result = MeetsContextThreshold();
    if (result && g_GlobalObj.IsBumpMappingEnabled())
    {
        const ModDataBumpEnv* pMesh = reinterpret_cast<const ModDataBumpEnv*>(m_field04);
        if (pMesh->m_word3 == id)
        {
            g_RStateMgr.SetTexture(m_stage0, 0);
            g_RStateMgr.SetTexture(m_stage1, 0);
            g_RStateMgr.SetTextureStageState(m_stage1, D3DTSS_TEXCOORDINDEX, 1);
            g_RStateMgr.SetTextureStageState(m_stage0, D3DTSS_COLOROP, 1);
            g_RStateMgr.SetTextureStageState(m_stage1, D3DTSS_COLOROP, 1);
            g_renderPassCounter_11143BC -= 2;
            m_stage0 -= 2;
            m_stage1 -= 2;
            return -2;
        }
    }
    return result;
}

// 0xC83DD0: apply-states callback for material selector 0 (stored at m_pApply[0]).
int CRTModBumpEnv::ApplyBumpPass0(CRTModBumpEnv* self)
{
    g_RStateMgr.SetTextureStageState(self->m_stage1, D3DTSS_COLOROP, 14);
    const ModDataBumpEnv* pMesh = reinterpret_cast<const ModDataBumpEnv*>(self->m_field04);
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, pMesh->m_param4);
    return 0;   // the original returns what SetRenderState leaves in eax (no defined value)
}

// 0xC83B00: apply-states callback for material selector 1 (stored at m_pApply[1]): the mesh's value
// as the colour operation, texture * current as its arguments.
int CRTModBumpEnv::ApplyBumpPass1(CRTModBumpEnv* self)
{
    const ModDataBumpEnv* pMesh = reinterpret_cast<const ModDataBumpEnv*>(self->m_field04);
    g_RStateMgr.SetTextureStageState(self->m_stage1, D3DTSS_COLOROP, pMesh->m_param4);
    g_RStateMgr.SetTextureStageState(self->m_stage1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(self->m_stage1, D3DTSS_COLORARG2, D3DTA_CURRENT);
    return 0;   // the original returns the last state-cache slot address (no defined value)
}

// 0xC5AEE0
INT_PTR CRTModBumpEnv::VectorAt(void* pVec, unsigned int index)
{
    LVector<SBumpTexture*>::Type* values = static_cast<LVector<SBumpTexture*>::Type*>(pVec);
    return reinterpret_cast<INT_PTR>(&values->at(index));
}

// 0xC83AD0: orphan accessor, no call sites; reads a dword at +0x198 past the constructed object. Modeled
// through an offset view (see the matching note in CRTModEnvMap.cpp).
struct CRTModBumpEnvExtendedView
{
    BYTE _r00[0x198];
    int  field198;    // +0x198
};
C_ASSERT(offsetof(CRTModBumpEnvExtendedView, field198) == 0x198);

int CRTModBumpEnv::GetField198() const
{
    return reinterpret_cast<const CRTModBumpEnvExtendedView*>(this)->field198;
}
