#include "ModDataTexAni.h"
#include "CAniMixer.h"
#include "CRTModSet.h"
#include "CCompoundObj.h"
#include "CRTModTexAni.h"
#include "CGlobalObj.h"   // g_GlobalObj (0x01112FB0): the render context
#include "CRStateMgr.h"   // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include "ICompoundObj.h" // the owner the context pointer names
#include <string.h>

// The context object CRTMod::m_context08 points to is the owning compound object (ICompoundObj);
// Reserved04 reads its world transform (interface slot 6).

// The animated mesh/material subobject m_field04 points to. Only the fields the callbacks touch are
// modelled; a 4x4-aligned scroll block holds the per-tick texture-matrix velocities.


// The event sink reached through m_context08 when a one-shot animation finishes (m_context08+0xF8), keyed
// by m_field0C: its vtable slot 0 receives the finished notification.
struct TexAniEventVtbl { int (__thiscall* Notify)(void* self, int code, INT_PTR param, int flag); };
struct TexAniEventSink { TexAniEventVtbl* vtbl; };
static float FloatFromWord(DWORD word)
{
    float value;
    memcpy(&value, &word, sizeof(value));
    return value;
}

// 0xC82A00
CRTModTexAni::CRTModTexAni()
{
    // CRTMod::CRTMod ran first; the compiler installs the CRTModTexAni vftable.
    memset(m_texMatrix, 0, sizeof(m_texMatrix));
    m_texMatrix[0]  = 1.0f;   // identity diagonal
    m_texMatrix[5]  = 1.0f;
    m_texMatrix[10] = 1.0f;
    m_texMatrix[15] = 1.0f;
    m_active    = 1;
    m_dir       = 1;
    m_accumMs   = 0;
    m_frame     = 0;
    m_pUpdate[0] = &CRTModTexAni::TickFrames;
    m_pUpdate[1] = &CRTModTexAni::ScrollMatrix;
    m_field18   = 2;   // mod-type id
}

// 0xC825A0 (real dtor; scalar-deleting thunk 0xC82910 is slot 0).
CRTModTexAni::~CRTModTexAni() {}

// 0xC825B0 (vslot 1)
int CRTModTexAni::Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14)
{
    int result = CRTMod::Initialize(param0C, context08, param10, param04, param14);
    if (!result)
        return result;
    Reserved07();   // virtual Start (slot 7)
    return 1;
}

// 0xC82890 (vslot 2)
int CRTModTexAni::Reserved02(int deltaMs)
{
    int result = MeetsContextThreshold();
    if (!result)
        return result;
    const ModDataTexAni* mesh = reinterpret_cast<const ModDataTexAni*>(m_field04);
    return m_pUpdate[mesh->m_animParam1](this, deltaMs);
}

// 0xC825F0
int CRTModTexAni::UpdateCellUV()
{
    const ModDataTexAni* mesh = reinterpret_cast<const ModDataTexAni*>(m_field04);
    int cols = mesh->m_animParam4;
    int row  = m_frame / cols;
    int col  = m_frame % cols;
    m_texMatrix[8] = static_cast<float>(col) * (1.0f / static_cast<float>(cols));
    m_texMatrix[9] = static_cast<float>(row) * (1.0f / static_cast<float>(mesh->m_animParam3));
    return row;
}

// 0xC82930 (vslot 7): start/restart from the mesh's first cell.
int CRTModTexAni::Reserved07()
{
    const ModDataTexAni* mesh = reinterpret_cast<const ModDataTexAni*>(m_field04);
    m_active = 1;
    m_dir    = 1;
    m_frame  = mesh->m_byte1;
    if (mesh->m_byte1 > mesh->m_byte2)
        m_dir = -1;
    return UpdateCellUV();
}

// 0xC82640: advance the frame cursor by the elapsed milliseconds (m_pUpdate[0]).
INT_PTR CRTModTexAni::TickFrames(CRTModTexAni* self, int deltaMs)
{
    if (deltaMs <= 0 || !self->m_active)
        return deltaMs;

    const ModDataTexAni* mesh = reinterpret_cast<const ModDataTexAni*>(self->m_field04);
    self->m_accumMs += deltaMs;

    int msPerFrame = static_cast<int>(1000.0 / static_cast<double>(mesh->m_animParam2));
    int steps      = static_cast<int>(static_cast<double>(static_cast<unsigned>(self->m_accumMs))
                                      / static_cast<double>(static_cast<unsigned>(msPerFrame)));
    self->m_accumMs -= msPerFrame * steps;
    if (!steps)
        return deltaMs;

    int start = mesh->m_byte1;
    int end   = mesh->m_byte2;
    if ((BYTE)start == (BYTE)end)
    {
        self->m_active = 0;
        return start;
    }

    int dir = self->m_dir;
    self->m_frame += steps * dir;
    int frame = self->m_frame;
    int hi    = mesh->m_byte2;
    int lo    = mesh->m_byte1;
    BYTE flags = mesh->m_byte3;

    if ((flags & 2) != 0)   // ping-pong
    {
        int bound = lo;
        bool reversed = false;
        if (dir * (bound - hi) > 0)
        {
            bound = hi;
            hi = lo;
            reversed = true;
        }
        if (dir * (frame - hi) > 0)
        {
            if ((mesh->m_byte3 & 1) != 0 || !reversed)
            {
                int ndir = -dir;
                self->m_frame = 2 * hi - frame;
                self->m_dir   = ndir;
                if (ndir * (2 * hi - frame - bound) > 0)
                {
                    self->m_frame = bound;
                    self->m_dir   = -ndir;
                }
            }
            else
            {
                self->m_frame = mesh->m_byte1;
                self->m_active = 0;
            }
        }
    }
    else                    // one-shot / wrap
    {
        if (dir * (frame - hi) > 0)
        {
            if ((flags & 1) != 0)   // wrap
            {
                int wrapped = mesh->m_byte1 - mesh->m_byte2 - dir + frame;
                self->m_frame = wrapped;
                if (dir * (wrapped - mesh->m_byte2) > 0)
                    self->m_frame = mesh->m_byte1;
            }
            else                    // clamp and stop
            {
                self->m_frame  = hi;
                self->m_active = 0;
            }
        }
    }

    int result = self->UpdateCellUV();
    if (!self->m_active)
    {
        // notify the owning context that this one-shot animation finished.
        const CCompoundObj* ctx = reinterpret_cast<const CCompoundObj*>(self->m_context08);
        if (ctx->m_pMixer && self->m_field0C)
        {
            TexAniEventSink* sink = reinterpret_cast<TexAniEventSink*>(ctx->m_pMixer->m_pEventSink);
            if (sink)
                result = sink->vtbl->Notify(sink, 104, reinterpret_cast<INT_PTR>(&reinterpret_cast<CRTModSet*>(self->m_field0C)->m_str0), 0);
        }
    }
    return result;
}

// 0xC82830: scroll the texture matrix by the mesh velocities (m_pUpdate[1]).
INT_PTR CRTModTexAni::ScrollMatrix(CRTModTexAni* self, int deltaMs)
{
    const ModDataTexAni* mesh = reinterpret_cast<const ModDataTexAni*>(self->m_field04);
    float dt = static_cast<float>(deltaMs) / 1000.0f;
    self->m_texMatrix[0] += mesh->m_texMatrix[0] * dt;
    self->m_texMatrix[1] += mesh->m_texMatrix[1] * dt;
    self->m_texMatrix[4] += mesh->m_texMatrix[4] * dt;
    self->m_texMatrix[5] += mesh->m_texMatrix[5] * dt;
    self->m_texMatrix[8] += mesh->m_texMatrix[8] * dt;
    self->m_texMatrix[9] += mesh->m_texMatrix[9] * dt;
    return reinterpret_cast<INT_PTR>(mesh);
}

// 0xC82970 (vslot 4): render pass.
INT_PTR CRTModTexAni::Reserved04(int id, INT_PTR /*param2*/, int* pStateFlags)
{
    if ((*pStateFlags & 0x80000) != 0 || !MeetsContextThreshold())
        return 0;

    const ModDataTexAni* mesh = reinterpret_cast<const ModDataTexAni*>(m_field04);
    if (mesh->m_word3 != id)
        return 0;

    if (mesh->m_animParam0 == FloatFromWord(1))
        *pStateFlags |= 0x400000u;
    else
        *pStateFlags |= 0x8000000u;

    // 0xAA37F1 = D3DXMatrixMultiply, 0xAA3AFE = D3DXMatrixTranspose (d3dx9 dispatch thunks).
    // The original computes world * view and never uses the product.
    ICompoundObj* pOwner = reinterpret_cast<ICompoundObj*>(m_context08);
    D3DXMATRIX matWorldView;
    D3DXMatrixMultiply(&matWorldView, static_cast<const D3DXMATRIX*>(pOwner->GetTransform()),
                       g_GlobalObj.GetView());   // 0x01113174 (g_GlobalObj + 0x1C4)
    D3DXMATRIX matTexT;
    const D3DXMATRIX* pTexT = D3DXMatrixTranspose(&matTexT, reinterpret_cast<const D3DXMATRIX*>(m_texMatrix));
    g_RStateMgr.m_pDevice->SetVertexShaderConstantF(23, *pTexT, 3);
    return 0;
}

// 0xC828C0 (vslot 5): render teardown.
INT_PTR CRTModTexAni::Reserved05(int id, int* pStateFlags)
{
    INT_PTR result = reinterpret_cast<INT_PTR>(pStateFlags);
    if ((*pStateFlags & 0x80000) == 0 && MeetsContextThreshold())
    {
        const ModDataTexAni* mesh = reinterpret_cast<const ModDataTexAni*>(m_field04);
        if (mesh->m_word3 == id && mesh->m_animParam0 == 0)
        {
            // The renderer's environment texture matrix back on stage 0 (IObjRenderer slot 11).
            g_GlobalObj.GetRenderer()->ApplyTextureTransform(0);   // 0xBC1030
            return 0;   // quirk: the original returns the slot's leftover eax
        }
    }
    return result;
}
