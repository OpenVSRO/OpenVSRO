#include "CVisibleChecker.h"
#include <string.h>                      // memcpy
#include "CFrustum.h"                    // g_matrixPool64_1112F10 (the 64-byte matrix pool)
#include "Client/Graphics/Shader/CRStateMgr.h"   // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device

// ---- shared engine globals / helpers (addresses in comments) -------------------------------------

namespace {
    const DWORD POINT_VERTEX_FVF = D3DFVF_XYZ | D3DFVF_DIFFUSE;   // 0x42 = 66
}

// ---- ctor / dtor ---------------------------------------------------------------------------------
CVisibleChecker::CVisibleChecker()
{
    m_pQuery = 0;
    m_vertex.color = 0xFFFFFFFF;
    m_pWorldMatrix = static_cast<D3DXMATRIX*>(g_matrixPool64_1112F10.Alloc());
    D3DXMatrixIdentity(m_pWorldMatrix);   // quirk 5: stays identity for the object's whole lifetime
}

CVisibleChecker::~CVisibleChecker()
{
    Release();
}

// ---- resource management -------------------------------------------------------------------------
void CVisibleChecker::ReleaseQuery()
{
    if (m_pQuery)
    {
        m_pQuery->Release();
        m_pQuery = 0;
    }
}

void CVisibleChecker::Release()
{
    ReleaseQuery();
    if (m_pWorldMatrix)
    {
        g_matrixPool64_1112F10.Free(m_pWorldMatrix);   // 0xBC0970
        m_pWorldMatrix = 0;
    }
}

bool CVisibleChecker::CreateQuery()
{
    HRESULT hr = g_RStateMgr.m_pDevice->CreateQuery(D3DQUERYTYPE_OCCLUSION, &m_pQuery);
    if (hr == D3DERR_NOTAVAILABLE)
    {
        m_pQuery = 0;
        return false;   // quirk 3: any other failure returns true with m_pQuery undefined
    }
    return true;
}

// ---- shared draw pass ----------------------------------------------------------------------------
void CVisibleChecker::BeginVisibilityPass()
{
    g_RStateMgr.m_pTransformCache->matWorld = *m_pWorldMatrix;   // the transform cache copy (64 bytes)
    g_RStateMgr.m_pDevice->SetTransform(D3DTS_WORLD, m_pWorldMatrix);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_COLORWRITEENABLE, 0);
    g_RStateMgr.SetFVF(POINT_VERTEX_FVF);
}

void CVisibleChecker::EndVisibilityPass()
{
    // quirk 2: only COLORWRITEENABLE is restored (to all channels); ZENABLE/ZWRITE/FVF are not.
    g_RStateMgr.SetRenderState(D3DRS_COLORWRITEENABLE, 0xF);
}

bool CVisibleChecker::TestPoint(const D3DXVECTOR3& point)
{
    m_vertex.x = point.x;
    m_vertex.y = point.y;
    m_vertex.z = point.z;
    m_pQuery->Issue(D3DISSUE_BEGIN);
    g_RStateMgr.DrawPrimitiveUP(D3DPT_POINTLIST, 1, &m_vertex, sizeof(SVisibleVertex));
    m_pQuery->Issue(D3DISSUE_END);
    DWORD dwPixels = 0;
    // quirk 6: the spin has no timeout (hangs if the device is lost).
    while (m_pQuery->GetData(&dwPixels, 4, D3DGETDATA_FLUSH) == S_FALSE)
        ;
    return dwPixels > 0;
}

// ---- test entry points ---------------------------------------------------------------------------
bool CVisibleChecker::IsPointVisible(const D3DXVECTOR3* pPos)
{
    if (!m_pQuery)
        return false;
    m_vertex.x = pPos->x;   // the vertex is copied before the pass (matches the original order)
    m_vertex.y = pPos->y;
    m_vertex.z = pPos->z;
    BeginVisibilityPass();
    bool bVisible = TestPoint(*pPos);
    EndVisibilityPass();
    return bVisible;
}

void CVisibleChecker::CheckVectorVisibility(LVector<D3DXVECTOR3>::Type* pVector)
{
    if (!m_pQuery || pVector->empty())
        return;
    BeginVisibilityPass();
    for (LVector<D3DXVECTOR3>::Type::iterator it = pVector->begin(); it != pVector->end(); ++it)
    {
        D3DXVECTOR3 point = *it;
        bool bVisible = TestPoint(point);
        it->x = bVisible ? 1.0f : 0.0f;   // quirk 1: result overwrites the element's x coordinate
    }
    EndVisibilityPass();
}

void CVisibleChecker::CheckListVisibility(LList<D3DXVECTOR3>::Type* pList)
{
    if (!m_pQuery || pList->empty())
        return;
    BeginVisibilityPass();
    for (LList<D3DXVECTOR3>::Type::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        D3DXVECTOR3 point = *it;
        bool bVisible = TestPoint(point);
        it->x = bVisible ? 1.0f : 0.0f;   // quirk 1: result overwrites the node's x coordinate
    }
    EndVisibilityPass();
}
