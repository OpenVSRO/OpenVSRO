#include "CCObjAnimation.h"
#include "Client/Resource/Animation/AnimationSetNames.h"            // g_aAnimationSetNames (0x00EC6280)
#include "CCompoundObj.h"            // SCompoundBounds (the AABB record ICompoundObj::GetBounds returns)
#include "Client/Data/SObjectDefinition.h"  // m_pResData (strModelFile)
#include "Client/Data/RefShopLookups.h"     // g_GlobalDataManager.FindObjectRecordById (0x93F710)
#include "gfxmainframe/Time/FrameTime.h"   // g_dwElapsedTime / g_fElapsedTime / g_dwFrameTime
#include "EngineCommon/EngineMath.h"      // Vector3 / Matrix44 / NavTriangle (the ray / box test)
#include "Client/Graphics/Device/CGFXVideo3d.h"                // g_pCamera (0x0110F7EC): the view / projection and the viewport
#include "Client/Camera/SGFXCamera.h"
#include "Landscape/MapEngine/MapObject/ModelResourceCache.h" // the model instances (0x9EF0C0 / 0x9EF2F0)

// ---- engine / module helpers (index names sub_*; typed externs for readability) ------------------


namespace
{
    // ICompoundObj::GetAttachedOperationIndex (slot 28) kinds of an animation handle.
    const int kHandleKindNone     = -1;
    const int kHandleKindGeometry = 0;   // queue type-0 / type-2 / type-7 commands
    const int kHandleKindBlend    = 1;   // queue type-1 / type-5 commands

    const float kRayLength = 5000.0f;    // ScreenToWorldRay: the far point of the ray
}

// ---- ctor / dtor ---------------------------------------------------------------------------------
CCObjAnimation::CCObjAnimation()
    : m_pAnim(0), m_dwResKey(0), m_pResData(0), m_fAnimParam(0.0f)
{
    // m_strResName default-constructs empty.
}

CCObjAnimation::~CCObjAnimation()
{
    if (m_pAnim)
        AnimInstance_Release(m_pAnim, m_strResName.empty() ? 0 : &m_strResName);
    // quirk 6: m_pAnim is intentionally left dangling (never nulled). m_strResName tidies itself.
}

// ---- resource load / reset -----------------------------------------------------------------------
void CCObjAnimation::ResetAnimationResource()
{
    if (m_pAnim)
        AnimInstance_Release(m_pAnim, 0);   // null key => the model reports its own key (slot 56)
    m_pAnim = 0;
    m_strResName.clear();
}

void CCObjAnimation::LoadCharacterAnimationResource(DWORD dwRefObjId, int nFlags)
{
    m_pResData = g_GlobalDataManager.FindObjectRecordById(dwRefObjId);
    LoadAnimationByName(&m_pResData->strModelFile, nFlags);
}

void CCObjAnimation::LoadAnimationByName(LString* pPath, int nFlags)
{
    ResetAnimationResource();
    if (!pPath->empty())
    {
        m_pAnim = AnimInstance_Acquire(pPath, m_dwResKey, nFlags);
        const char chLast = (*pPath)[pPath->size() - 1];
        if (chLast == 'D' || chLast == 'd')
            m_strResName = *pPath;      // remember directory/default-marked names
        else
            m_strResName.clear();
    }
    // quirk 5: an empty path leaves m_pAnim at 0 and the name untouched.
}

// ---- play / find dispatch ------------------------------------------------------------------------
void* CCObjAnimation::PlayDefaultAnimation(int nIndex, DWORD dwMode, DWORD dwParam5, DWORD dwFlags,
                                           float fBlend, float fRange)
{
    return PlayNamedAnimationWithFallback(&g_aAnimationSetNames[ANIMSET_DEFAULT], nIndex,
                                          dwMode, dwParam5, dwFlags, fBlend, fRange);
}

void* CCObjAnimation::PlayNamedAnimationWithFallback(LString* pName, int nIndex, DWORD dwMode,
                                                     DWORD dwParam5, DWORD dwFlags, float fBlend,
                                                     float fRange)
{
    LString strLocal = *pName;                       // local copy (original keeps an SEH frame here)
    void* pHandle = FindAnimation(&strLocal, nIndex, 1);
    if (!pHandle)
    {
        strLocal = g_aAnimationSetNames[ANIMSET_DEFAULT];             // fall back to the default name and retry
        pHandle = FindAnimation(&strLocal, nIndex, 1);
    }
    if (!pHandle)
        return 0;

    OnAnimationPlay(&strLocal, nIndex);              // slot 7 hook
    if (fRange > 1.0f)
        fRange = 1.0f;
    const int nKind = m_pAnim->GetAttachedOperationIndex(pHandle);                       // slot 28
    if (nKind == kHandleKindGeometry)
        m_pAnim->QueueGeometryCommandTypeZero(pHandle, fRange, dwMode, fBlend, dwFlags);  // slot 29
    else if (nKind == kHandleKindBlend)
        m_pAnim->QueueGeometryCommandTypeOne(pHandle, dwMode, dwParam5, fBlend, dwFlags); // slot 30
    return pHandle;
}

void* CCObjAnimation::PlayNamedAnimation(LString* pName, int nIndex, DWORD dwMode, DWORD dwParam5,
                                         DWORD dwFlags, float fBlend, float fRange)
{
    void* pHandle = FindAnimation(pName, nIndex, 1);   // no fallback, no local copy
    if (!pHandle)
        return 0;

    OnAnimationPlay(pName, nIndex);
    if (fRange > 1.0f)
        fRange = 1.0f;
    const int nKind = m_pAnim->GetAttachedOperationIndex(pHandle);
    if (nKind == kHandleKindGeometry)
        m_pAnim->QueueGeometryCommandTypeZero(pHandle, fRange, dwMode, fBlend, dwFlags);
    else if (nKind == kHandleKindBlend)
        m_pAnim->QueueGeometryCommandTypeOne(pHandle, dwMode, dwParam5, fBlend, dwFlags);
    return pHandle;
}

void* CCObjAnimation::PlayAnimationOnChannel(int nChannel, int nIndex, DWORD dwMode, DWORD dwParam5,
                                             DWORD dwFlags, float fBlend, float fRange)
{
    void* pHandle = FindAnimation(&g_aAnimationSetNames[ANIMSET_DEFAULT], nIndex, nChannel);
    if (!pHandle)
        return 0;

    if (fRange > 1.0f)
        fRange = 1.0f;
    const int nKind = m_pAnim->GetAttachedOperationIndex(pHandle);
    if (nKind == kHandleKindGeometry)
        m_pAnim->QueueResourceCommandTypeSeven(nChannel, pHandle, fRange, dwMode, fBlend, dwFlags);  // slot 55
    else if (nKind == kHandleKindBlend)
        m_pAnim->QueueGeometryCommandTypeOne(pHandle, dwMode, dwParam5, fBlend, dwFlags);
    return pHandle;
}

int CCObjAnimation::SetAnimationOnHandle(LString* pName, int nIndex, DWORD dwParam, int bNoFallback)
{
    void* pHandle = FindAnimation(pName, nIndex, 1);
    if (!pHandle)
    {
        if (bNoFallback)
            return 0;
        pHandle = FindAnimation(&g_aAnimationSetNames[ANIMSET_DEFAULT], nIndex, 1);
        if (!pHandle)
            return 0;
    }
    const int nKind = m_pAnim->GetAttachedOperationIndex(pHandle);
    if (nKind == kHandleKindNone)
        return 0;   // quirk 3: the original re-calls slot 28 here with the same handle, ignoring it
    if (nKind == kHandleKindGeometry)
        m_pAnim->QueueGeometryCommandTypeTwo(pHandle, dwParam);     // slot 46
    else if (nKind == kHandleKindBlend)
        m_pAnim->QueueGeometryCommandTypeFive(pHandle, dwParam);    // slot 47
    return 1;
}

void* CCObjAnimation::SetNamedAnimationSpeed(LString* pName, int nIndex, float fWeight)
{
    void* pHandle = FindAnimation(pName, nIndex, 1);
    if (pHandle)
        m_pAnim->QueueWeightCommand(pHandle, fWeight);              // slot 48
    return pHandle;
}

int CCObjAnimation::FindDefaultAnimation(int nIndex, DWORD dwParam)
{
    return SetAnimationOnHandle(&g_aAnimationSetNames[ANIMSET_DEFAULT], nIndex, dwParam, 0);
}

void CCObjAnimation::SetDefaultAnimationSpeed(int nIndex, float fWeight)
{
    SetNamedAnimationSpeed(&g_aAnimationSetNames[ANIMSET_DEFAULT], nIndex, fWeight);
}

void* CCObjAnimation::FindAnimation(LString* pName, int nIndex, int nKind)
{
    return m_pAnim->FindOrCreateAnimation(nKind, *pName, nIndex);  // slot 42; no null guard (quirk 2)
}

bool CCObjAnimation::HasAnimation(LString* pName, int nIndex, int nKind)
{
    return FindAnimation(pName, nIndex, nKind) != 0;
}

// ---- guarded single-forwarders -------------------------------------------------------------------
int CCObjAnimation::AttachResource(void* pResource)
{
    if (m_pAnim)
        return m_pAnim->DispatchResourceOperation(pResource, 0, 0);    // slot 15
    return 0;
}

void CCObjAnimation::DetachResource(DWORD dwKey)
{
    if (m_pAnim)
        m_pAnim->RemoveResourceByKey(dwKey);                           // slot 61 (quirk 1 on the null path)
}

void CCObjAnimation::SetModelPosition(const D3DXVECTOR3* pPosition)
{
    if (m_pAnim)
        m_pAnim->SetPosition(pPosition);                               // slot 10
}

void CCObjAnimation::SetModelYaw(float fYaw)
{
    if (m_pAnim)
        m_pAnim->SetYaw(fYaw);                                         // slot 12
}

void CCObjAnimation::SetModelTransform(const D3DXMATRIX* pMatrix)
{
    if (m_pAnim)
        m_pAnim->SetTransform(pMatrix);                                // slot 3
}

void CCObjAnimation::RefreshAnimation()
{
    if (m_pAnim)
        m_pAnim->RefreshGeometryAndAnimation();                        // slot 27
}

void* CCObjAnimation::FindNodeTransform(const LString& strName)
{
    return m_pAnim->FindNodeTransform(strName);                         // slot 17; no null guard (quirk 2)
}

void CCObjAnimation::SetAnimationBlendTime(int bActive, float fEmissionScale)
{
    if (m_pAnim)
        m_fAnimParam = (float)m_pAnim->Update(g_dwElapsedTime, bActive, fEmissionScale);   // slot 14
}

void CCObjAnimation::SetAnimationBlendTimeEx(int bActive, int nElapsedMs, float fEmissionScale)
{
    if (m_pAnim)
        m_fAnimParam = (float)m_pAnim->Update(nElapsedMs, bActive, fEmissionScale);         // slot 14, explicit time
}

// ---- empty hook ----------------------------------------------------------------------------------
void CCObjAnimation::OnAnimationPlay(LString* pName, int nIndex)
{
    // slot 7 nullsub (empty); CCObjCharacter overrides it.
    (void)pName;
    (void)nIndex;
}

// ---- ray / bounds metric -------------------------------------------------------------------------
double CCObjAnimation::ComputeAnimationMetric(float* pRayOrigin, float* pRayEnd)
{
    if (!m_pAnim)
        return -1.0;
    const void* pTransform = m_pAnim->GetTransform();                                  // slot 6
    const SCompoundBounds* pBounds = static_cast<const SCompoundBounds*>(m_pAnim->GetBounds());  // slot 4
    D3DXVECTOR3 vOrigin(pRayOrigin);
    D3DXVECTOR3 vEnd(pRayEnd);
    return RayDistanceToBounds(&vOrigin, &vEnd, pBounds, pTransform);
}

// ---- the ray / box test of CObjAnimation.cpp ------------------------------------------------------
// The corners of the box under test, rebuilt on every call (24 dwords at 0x110A9E0).
static Vector3 s_aBoxCorners[8];
// 0xEC6238: the box as 12 triangles, two per face, over s_aBoxCorners.
static const WORD s_aBoxTriangles[12 * 3] =
{
    0, 1, 2,   0, 2, 3,     // top    (max y)
    3, 2, 6,   3, 6, 7,     // front  (min z)
    2, 1, 5,   2, 5, 6,     // right  (max x)
    1, 0, 4,   1, 4, 5,     // back   (max z)
    0, 3, 7,   0, 7, 4,     // left   (min x)
    7, 6, 5,   7, 5, 4,     // bottom (min y)
};

// 0xA5ACF0: the eight corners of the axis-aligned box (min, max).
static void SetBoxCornerTable(float fMinX, float fMinY, float fMinZ, float fMaxX, float fMaxY, float fMaxZ)
{
    const Vector3 aCorners[8] =
    {
        { fMinX, fMaxY, fMaxZ },
        { fMaxX, fMaxY, fMaxZ },
        { fMaxX, fMaxY, fMinZ },
        { fMinX, fMaxY, fMinZ },
        { fMinX, fMinY, fMaxZ },
        { fMaxX, fMinY, fMaxZ },
        { fMaxX, fMinY, fMinZ },
        { fMinX, fMinY, fMinZ },
    };
    for (int i = 0; i < 8; ++i)
        s_aBoxCorners[i] = aCorners[i];
}

// 0xA5AF20: the segment vStart -> vEnd crosses one of the nTriangles index triples over pVertices;
// *pHit gets the crossing of the first one hit.
static bool RayHitsTriangleList(Vector3* pHit, const Vector3* pVertices, const WORD* pIndices,
                                int nTriangles, Vector3 vStart, Vector3 vEnd)
{
    for (int i = 0; i < nTriangles; ++i, pIndices += 3)
    {
        NavTriangle triangle;
        triangle.v[0] = pVertices[pIndices[0]];
        triangle.v[1] = pVertices[pIndices[1]];
        triangle.v[2] = pVertices[pIndices[2]];
        triangle.ComputePlane();                                // 0x45C420
        if (triangle.IntersectSegment(pHit, &vEnd, &vStart))   // 0x45C750
            return true;
    }
    return false;
}

// 0xA5B000
double RayDistanceToBounds(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pEnd,
                           const SCompoundBounds* pBounds, const void* pTransform)
{
    if (!pTransform || !pBounds
        || pBounds->min.x > pBounds->max.x || pBounds->min.y > pBounds->max.y || pBounds->min.z > pBounds->max.z)
        return -1.0;
    const Matrix44* pMatrix = static_cast<const Matrix44*>(pTransform);
    const Vector3 vOrigin = { pOrigin->x, pOrigin->y, pOrigin->z };
    const Vector3 vEnd    = { pEnd->x, pEnd->y, pEnd->z };

    // The bounding sphere: the box centre (0x854EB0) placed by the matrix (0x854E30) and the
    // squared half diagonal.
    Vector3 vCenter = { (pBounds->min.x + pBounds->max.x) * 0.5f,
                        (pBounds->min.y + pBounds->max.y) * 0.5f,
                        (pBounds->min.z + pBounds->max.z) * 0.5f };
    Vector3 vHalf = { pBounds->max.x - vCenter.x, pBounds->max.y - vCenter.y, pBounds->max.z - vCenter.z };
    float fRadiusSq = vHalf.LengthSq();
    Vector3 vPlaced;
    Vector3::TransformCoord(&vPlaced, &vCenter, pMatrix);

    Vector3 vToCenter = { vPlaced.x - vOrigin.x, vPlaced.y - vOrigin.y, vPlaced.z - vOrigin.z };
    Vector3 vDir      = { vEnd.x - vOrigin.x, vEnd.y - vOrigin.y, vEnd.z - vOrigin.z };
    float fDistSq = vToCenter.LengthSq();
    vToCenter.Normalize();
    vDir.Normalize();
    float fCos = vToCenter.x * vDir.x + vToCenter.y * vDir.y + vToCenter.z * vDir.z;

    // The squared distance of the centre from the ray line.
    bool  bSphereTest = true;
    float fLineDistSq = fDistSq;
    if (fCos <= -0.0049999999 || fCos >= 0.0049999999)
    {
        // BUG(CL-1901): meant to skip the sphere test for a nearly parallel ray, but the test
        // (cos <= -0.995 and cos >= 0.995) never holds.
        if (fCos <= -0.995f && fCos >= 0.995f)
            bSphereTest = false;
        else
            fLineDistSq = (1.0f - fCos * fCos) * fDistSq;
    }
    if (bSphereTest && fLineDistSq >= 0.0f && fRadiusSq < fLineDistSq)
        return -1.0;

    // The 12 triangles of the placed box.
    SetBoxCornerTable(pBounds->min.x, pBounds->min.y, pBounds->min.z,
                      pBounds->max.x, pBounds->max.y, pBounds->max.z);
    for (int i = 0; i < 8; ++i)
    {
        Vector3 vCorner;
        Vector3::TransformCoord(&vCorner, &s_aBoxCorners[i], pMatrix);
        s_aBoxCorners[i] = vCorner;
    }
    Vector3 vHit;
    if (!RayHitsTriangleList(&vHit, s_aBoxCorners, s_aBoxTriangles, 12, vOrigin, vEnd))
        return -1.0;
    Vector3 vOffset = { vHit.x - vOrigin.x, vHit.y - vOrigin.y, vHit.z - vOrigin.z };
    return vOffset.Length();
}

double CCObjAnimation::ComputeAnimationMetricFromPosition(int* pScreenXY)
{
    float rayOrigin[3];
    float rayEnd[3];
    ScreenToWorldRay(pScreenXY[0], pScreenXY[1], rayOrigin, rayEnd);
    return ComputeAnimationMetric(rayOrigin, rayEnd);
}

// 0xA5ADE0 (free, cdecl; index ScreenPointToRay): the world ray under the screen point (nScreenX, nScreenY)
// of the camera: *pOrigin = the eye (the inverse view's translation), *pFar = 5000 units along the ray.
// Returns pOrigin.
float* ScreenToWorldRay(int nScreenX, int nScreenY, float* pOrigin, float* pFar)
{
    const D3DXMATRIX matProj = g_pCamera->GetCamera()->matProj;
    const D3DXMATRIX matView = g_pCamera->GetCamera()->matView;
    D3DXMATRIX matInverseView;
    D3DXMatrixInverse(&matInverseView, NULL, &matView);
    const SIZE viewport = g_pCamera->GetViewportSize();

    // The point in view space at depth 1.
    const float fViewX = (float)(((double)nScreenX * 2.0 / (double)viewport.cx - 1.0) / matProj._11);
    const float fViewY = (float)-((2.0 * (double)nScreenY / (double)viewport.cy - 1.0) / matProj._22);

    pOrigin[0] = matInverseView._41;
    pOrigin[1] = matInverseView._42;
    pOrigin[2] = matInverseView._43;
    pFar[0] = pOrigin[0] + (matInverseView._11 * fViewX + matInverseView._21 * fViewY + matInverseView._31) * kRayLength;
    pFar[1] = (matInverseView._22 * fViewY + matInverseView._12 * fViewX + matInverseView._32) * kRayLength + pOrigin[1];
    pFar[2] = kRayLength * (fViewX * matInverseView._13 + fViewY * matInverseView._23 + matInverseView._33) + pOrigin[2];
    return pOrigin;
}
