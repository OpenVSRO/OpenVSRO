#include "client/renderer/GfxTypes.h"
#include "CRStateMgr.h"
#include "BSLib/BSDebug.h"                      // BS_ASSERT_DIALOG
#include "EngineCommon/AllocPoolAlign16.h"      // CAllocPoolAlign16
#include <string.h>                             // memset

// 0x011123D8: the 192-byte pool of the transform block ("S00081"; built by the static initialiser
// 0xD79040, freed at exit by 0xD7E580).
CAllocPoolAlign16<0x5330303038310000ULL, 192, 1000, 1> g_transformPool192_11123D8;

// 0x011123D0
int CRStateMgr::s_nRef = 0;

// 0x01112428 (static initialiser 0xD79060, atexit 0xD7E5A0)
CRStateMgr g_RStateMgr;

// 0xBBEDB0
CRStateMgr::CRStateMgr()
{
    m_pDevice = NULL;
    m_bTextureEnabled = TRUE;
    ResetCachedStates();
    BS_ASSERT_DIALOG(s_nRef == 0);   // RStateMgr.cpp line 25
    ++s_nRef;
    m_pTransformCache = static_cast<STransformCache*>(g_transformPool192_11123D8.Alloc());
    memset(m_pTransformCache, 0, sizeof(STransformCache));
    m_nPrimitiveCount = 0;
    m_nDrawCallCount = 0;
    m_pVertexShader = NULL;
}

// 0xBBECB0 (the pending map is released by its own destructor)
CRStateMgr::~CRStateMgr()
{
    g_transformPool192_11123D8.Free(m_pTransformCache);
    m_pTransformCache = NULL;
}

// 0xBBEB40
void CRStateMgr::ResetCachedStates()
{
    for ( int nState = 0; nState < kMaxRenderState; ++nState )
        m_adwRenderState[nState] = kInvalidState;
    m_dwFVF = kInvalidState;
    // Not in the original (dx11): the D3D11 manager's ResetStates clears its bound shader, so the
    // cache must not keep believing the old one is bound (SetFVF would only cache, never reach the
    // manager, and skinned draws would silently use the fixed-function layout). Harmless on D3D9,
    // whose reset also unbinds the shader the cache then has to re-set.
    m_pVertexShader = NULL;

    for ( int nStage = 0; nStage < kMaxTextureStage; ++nStage )
    {
        m_apTexture[nStage] = reinterpret_cast<GfxBaseTexture*>(-1);
        for ( int nType = 0; nType < kStageStateStride; ++nType )
            m_adwTextureStageState[kStageStateStride * nStage + nType] = kInvalidState;
        for ( int nType = 0; nType < kSamplerStride; ++nType )
            m_adwSamplerState[kSamplerStride * nStage + nType] = kInvalidState;
    }

    for ( int nLight = 0; nLight < kMaxLight; ++nLight )
        m_adwLightEnable[nLight] = kInvalidState;

    m_mapPendingRenderState.clear();
}

// 0x471360
void CRStateMgr::SetRenderState(D3DRENDERSTATETYPE state, DWORD dwValue)
{
    LMap<DWORD, DWORD>::Type::iterator it = m_mapPendingRenderState.find(state);
    if ( m_adwRenderState[state] == dwValue )
    {
        // Back to the value the device has: the pending change is cancelled.
        if ( it != m_mapPendingRenderState.end() )
            m_mapPendingRenderState.erase(it);
    }
    else if ( it == m_mapPendingRenderState.end() )
    {
        m_mapPendingRenderState.insert(LMap<DWORD, DWORD>::Type::value_type(state, dwValue));
    }
    else
    {
        it->second = dwValue;
    }
}

// 0x478500
HRESULT CRStateMgr::GetRenderState(D3DRENDERSTATETYPE state, DWORD* pdwValue)
{
    LMap<DWORD, DWORD>::Type::iterator it = m_mapPendingRenderState.find(state);
    if ( it == m_mapPendingRenderState.end() )
        return Device()->GetRenderState(state, pdwValue);
    *pdwValue = it->second;
    return D3D_OK;
}

// 0x4700A0
void CRStateMgr::FlushRenderStates()
{
    for ( LMap<DWORD, DWORD>::Type::iterator it = m_mapPendingRenderState.begin();
          it != m_mapPendingRenderState.end(); ++it )
    {
        m_adwRenderState[it->first] = it->second;
        Device()->SetRenderState(static_cast<D3DRENDERSTATETYPE>(it->first), it->second);
    }
    m_mapPendingRenderState.clear();
}
