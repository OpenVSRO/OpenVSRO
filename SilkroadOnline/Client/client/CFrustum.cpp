#include "CFrustum.h"
#include "CGlobalObj.h"                    // g_GlobalObj.m_pBlock192 (the scratch matrix)
#include "EngineCommon/AllocPoolAlign16.h"   // CAllocPoolAlign16 (the pooled view-projection matrix)
#include <d3d9.h>        // D3DMATERIAL9 (debug material written by the ctor)
#include <string.h>      // memcpy, memset
#include <stdlib.h>      // free
#include <new>           // operator new

// --- globals of the frustum translation unit (Frustum.cpp: its .bss block 0x1112E68..0x1112F60 sits
// between g_RStateMgr's and CGlobalObj's, as its code between theirs) ---
// 0x1112E68: debug-draw material, written by the ctor (consumed only by the dead debug-draw path).
D3DMATERIAL9 g_debugMaterial_1112E68;
// 0x1112EB0: the eight unit-NDC-cube corners, (re)written by every CFrustum ctor and read by
// UpdateFromMatrices to produce the world-space frustum corners.
D3DXVECTOR3 g_ndcCorners_1112EB0[8];
// 0x1112F10 (static initialiser 0xD79080, destroyed at exit 0xD7E5B0).
CAllocPoolAlign16<0x5330303037380000ULL, 64, 1000, 1> g_matrixPool64_1112F10;

#include "CCompoundObj.h"   // SCompoundBounds::IntersectsSegment (0x9FC580): the exact AABB test

// 0xBBEEC0 EvaluatePoint: signed distance of a point from a plane (inside = result >= 0).
static float PlaneDistance(const D3DXPLANE& p, const D3DXVECTOR3& pt)
{
    return p.a * pt.x + p.b * pt.y + p.c * pt.z + p.d;
}

static float PlaneDistanceXYZ(const D3DXPLANE& p, float x, float y, float z)
{
    return p.a * x + p.b * y + p.c * z + p.d;
}

// Shared box-vs-frustum cull: every box corner behind one plane means the box is outside (conservative).
static bool AnyPlaneCullsCorners(const D3DXPLANE* planes, const D3DXVECTOR3* corners, int count)
{
    for (int i = 0; i < 6; ++i)
    {
        bool allOutside = true;
        for (int c = 0; c < count; ++c)
        {
            if (PlaneDistance(planes[i], corners[c]) >= 0.0f)
            {
                allOutside = false;
                break;
            }
        }
        if (allOutside)
            return true;   // fully outside this plane -> outside the frustum
    }
    return false;
}

// 0xBC0750
CFrustum::CFrustum()
    : IFrustum()
{
    m_pDebugVerts = 0;
    m_pViewProj = (D3DXMATRIX*)g_matrixPool64_1112F10.Alloc();
    memset(m_pViewProj, 0, 0x40);   // quirk: no null check (matches the original)

    // Re-seed the shared NDC-corner table (idempotent; bit0->x, bit1->y, bit2->near/far).
    static const float ndc[8][3] =
    {
        { -1, -1, 0 }, { 1, -1, 0 }, { -1, 1, 0 }, { 1, 1, 0 },
        { -1, -1, 1 }, { 1, -1, 1 }, { -1, 1, 1 }, { 1, 1, 1 },
    };
    for (int i = 0; i < 8; ++i)
        g_ndcCorners_1112EB0[i] = D3DXVECTOR3(ndc[i][0], ndc[i][1], ndc[i][2]);

    // Re-seed the debug material (white, half alpha). Consumed only by the dead debug-draw path.
    memset(&g_debugMaterial_1112E68, 0, sizeof(D3DMATERIAL9));
    g_debugMaterial_1112E68.Diffuse.r = 1.0f; g_debugMaterial_1112E68.Diffuse.g = 1.0f;
    g_debugMaterial_1112E68.Diffuse.b = 1.0f; g_debugMaterial_1112E68.Diffuse.a = 0.5f;
    g_debugMaterial_1112E68.Ambient.r = 1.0f; g_debugMaterial_1112E68.Ambient.g = 1.0f;
    g_debugMaterial_1112E68.Ambient.b = 1.0f; g_debugMaterial_1112E68.Ambient.a = 0.5f;

    // m_planes[] and m_corners[] start at 0 until UpdateFromMatrices (the original leaves them).
    memset(m_planes, 0, sizeof(m_planes));
    memset(m_corners, 0, sizeof(m_corners));
}

// slot 0 body: 0xBC09C0
CFrustum::~CFrustum()
{
    if (m_pDebugVerts)
    {
        free(m_pDebugVerts);   // paired with operator new in CopyFrom (VC2005 new == malloc)
        m_pDebugVerts = 0;
    }
    if (m_pViewProj)
    {
        g_matrixPool64_1112F10.Free(m_pViewProj);
        m_pViewProj = 0;
    }
    // base ~IFrustum restores the IFrustum vptr (automatic).
}

// slot 1: 0xBBF050 — rebuild planes/corners from projection and view.
bool CFrustum::UpdateFromMatrices(const D3DXMATRIX* pProj, const D3DXMATRIX* pView, float fFarOverride)
{
    // quirk: clobbers the render context's shared 192-byte block (0x111316C = g_GlobalObj + 0x1BC).
    D3DXMATRIX* scratch = static_cast<D3DXMATRIX*>(g_GlobalObj.m_pBlock192);
    *scratch = *pProj;

    if (fFarOverride != 0.0f)
    {
        // Re-derive the LH projection with a new far plane (near kept from the input matrix).
        float nearPlane = -scratch->_43 / scratch->_33;
        scratch->_33 = fFarOverride / (fFarOverride - nearPlane);
        scratch->_43 = nearPlane * -scratch->_33;
    }

    D3DXMatrixMultiply(m_pViewProj, pView, scratch);

    D3DXMATRIX inverse;
    D3DXMatrixInverse(&inverse, 0, m_pViewProj);
    for (int i = 0; i < 8; ++i)
        D3DXVec3TransformCoord(&m_corners[i], &g_ndcCorners_1112EB0[i], &inverse);

    // Extract planes as combinations of the view-projection rows (D3D clip-space columns). The near
    // plane is c3 + c2 (an offset behind the real near plane, a preserved quirk).
    const D3DXMATRIX& M = *m_pViewProj;
    // Each plane = clip column 3 (+/-) clip column k, component by component (rows 0..3 = a,b,c,d).
    #define PLANE_COMBINE(sign, k) D3DXPLANE(M.m[0][3] sign M.m[0][k], M.m[1][3] sign M.m[1][k], \
                                             M.m[2][3] sign M.m[2][k], M.m[3][3] sign M.m[3][k])
    m_planes[0] = PLANE_COMBINE(+, 2);   // near   (c3 + c2)
    m_planes[1] = PLANE_COMBINE(-, 2);   // far    (c3 - c2)
    m_planes[2] = PLANE_COMBINE(+, 0);   // left   (c3 + c0)
    m_planes[3] = PLANE_COMBINE(-, 0);   // right  (c3 - c0)
    m_planes[4] = PLANE_COMBINE(-, 1);   // top    (c3 - c1)
    m_planes[5] = PLANE_COMBINE(+, 1);   // bottom (c3 + c1)
    #undef PLANE_COMBINE
    for (int i = 0; i < 6; ++i)
        D3DXPlaneNormalize(&m_planes[i], &m_planes[i]);

    return true;   // the original always returns 1
}

// slot 2: 0xBBF780
bool CFrustum::ContainsPoint(const D3DXVECTOR3* pt)
{
    for (int i = 0; i < 6; ++i)
    {
        if (PlaneDistance(m_planes[i], *pt) < 0.0f)
            return false;
    }
    return true;
}

// slot 3: 0xBBF7E0 — cube centered at `center`, half-extent on every axis.
bool CFrustum::IntersectsCube(const D3DXVECTOR3* center, float halfExtent)
{
    D3DXVECTOR3 corners[8];
    for (int i = 0; i < 8; ++i)
    {
        corners[i].x = center->x + ((i & 1) ? halfExtent : -halfExtent);
        corners[i].y = center->y + ((i & 2) ? halfExtent : -halfExtent);
        corners[i].z = center->z + ((i & 4) ? halfExtent : -halfExtent);
    }
    return !AnyPlaneCullsCorners(m_planes, corners, 8);
}

// slot 4: 0xBBFAB0 — box centered at `center`, per-axis half-extents.
bool CFrustum::IntersectsCenteredBox(const D3DXVECTOR3* center, const D3DXVECTOR3* halfExtents)
{
    D3DXVECTOR3 corners[8];
    for (int i = 0; i < 8; ++i)
    {
        corners[i].x = center->x + ((i & 1) ? halfExtents->x : -halfExtents->x);
        corners[i].y = center->y + ((i & 2) ? halfExtents->y : -halfExtents->y);
        corners[i].z = center->z + ((i & 4) ? halfExtents->z : -halfExtents->z);
    }
    return !AnyPlaneCullsCorners(m_planes, corners, 8);
}

// slot 5: 0xBBFDD0 — conservative AABB {min.xyz, max.xyz}.
bool CFrustum::IntersectsAxisAlignedBox(const float aabb[6])
{
    D3DXVECTOR3 corners[8];
    for (int i = 0; i < 8; ++i)
    {
        corners[i].x = (i & 1) ? aabb[3] : aabb[0];
        corners[i].y = (i & 2) ? aabb[4] : aabb[1];
        corners[i].z = (i & 4) ? aabb[5] : aabb[2];
    }
    return !AnyPlaneCullsCorners(m_planes, corners, 8);
}

// slot 7: 0xBBFD70 — sphere test (planes normalized).
bool CFrustum::IntersectsSphere(const D3DXVECTOR3* center, float radius)
{
    for (int i = 0; i < 6; ++i)
    {
        if (PlaneDistance(m_planes[i], *center) < -radius)
            return false;
    }
    return true;
}

// slot 8: 0xBC0030 — conservative oriented-box test (its eight corners); the leading AABB is ignored.
bool CFrustum::IntersectsOrientedBox(const SOrientedBox* box)
{
    return !AnyPlaneCullsCorners(m_planes, box->corners, 8);
}

// Box edges / frustum edges (corner index pairs, bit0=x bit1=y bit2=z), and the six frustum face quads
// (indices into m_corners; face k uses plane k).
static const int kEdgePairs[12][2] =
{
    { 0, 1 }, { 2, 3 }, { 0, 2 }, { 1, 3 }, { 4, 5 }, { 6, 7 },
    { 4, 6 }, { 5, 7 }, { 0, 4 }, { 2, 6 }, { 1, 5 }, { 3, 7 },
};
static const int kFaceQuads[6][4] =
{
    { 0, 2, 3, 1 }, { 4, 5, 7, 6 }, { 0, 4, 6, 2 },
    { 1, 3, 7, 5 }, { 2, 6, 7, 3 }, { 0, 4, 5, 1 },
};

// 0xBBF230 — does the segment (p0..p1) cross the planar quad? Intersect the segment with the quad's
// plane, then a 2D point-in-quad winding test on the plane's dominant axis.
static int IntersectSegmentWithQuad(const D3DXVECTOR3& p0, const D3DXVECTOR3& p1,
                                    const D3DXVECTOR3* const quad[4], const D3DXPLANE* plane)
{
    float d0 = PlaneDistance(*plane, p0);
    float d1 = PlaneDistance(*plane, p1);
    if (d0 < 0.0f && d1 < 0.0f)
        return 0;   // both endpoints strictly behind the quad plane

    D3DXVECTOR3 hit;
    if (!D3DXPlaneIntersectLine(&hit, plane, &p0, &p1))
        return 0;   // segment parallel to the plane

    // Drop the dominant axis of the plane normal; keep the other two as 2D coordinates.
    float ax = plane->a < 0 ? -plane->a : plane->a;
    float ay = plane->b < 0 ? -plane->b : plane->b;
    float az = plane->c < 0 ? -plane->c : plane->c;
    int u, v;
    if (ax >= ay && ax >= az) { u = 1; v = 2; }        // drop x
    else if (ay >= az)        { u = 0; v = 2; }        // drop y
    else                      { u = 0; v = 1; }        // drop z

    const float hitUV[3] = { hit.x, hit.y, hit.z };
    float hu = hitUV[u], hv = hitUV[v];

    // Consistent-sign cross products against the four quad edges.
    float firstSign = 0.0f;
    for (int i = 0; i < 4; ++i)
    {
        const D3DXVECTOR3& a = *quad[i];
        const D3DXVECTOR3& b = *quad[(i + 1) & 3];
        const float au[3] = { a.x, a.y, a.z };
        const float bu[3] = { b.x, b.y, b.z };
        float ex = bu[u] - au[u];
        float ey = bu[v] - au[v];
        float cross = ex * (hv - au[v]) - ey * (hu - au[u]);
        if (i == 0)
            firstSign = cross;
        else if (cross * firstSign < 0.0f)
            return 0;   // hit point on the outside of this edge
    }
    return 1;
}

// slot 6: 0xBC01B0 — exact AABB test.
bool CFrustum::IntersectsAxisAlignedBoxExact(const float aabb[6])
{
    // 1) Build the eight box corners (bit0=x, bit1=y, bit2=z).
    D3DXVECTOR3 boxCorners[8];
    for (int i = 0; i < 8; ++i)
    {
        boxCorners[i].x = (i & 1) ? aabb[3] : aabb[0];
        boxCorners[i].y = (i & 2) ? aabb[4] : aabb[1];
        boxCorners[i].z = (i & 4) ? aabb[5] : aabb[2];
    }

    // 2) Outcodes: bit p set when the corner is behind plane p.
    int outcodeAnd = 0x3F;
    for (int i = 0; i < 8; ++i)
    {
        int outcode = 0;
        for (int p = 0; p < 6; ++p)
        {
            if (PlaneDistance(m_planes[p], boxCorners[i]) < 0.0f)
                outcode |= (1 << p);
        }
        if (outcode == 0)
            return true;          // corner inside all planes
        outcodeAnd &= outcode;
    }
    if (outcodeAnd != 0)
        return false;             // all corners share a culling plane

    // 3) Any frustum edge crossing the box?
    for (int e = 0; e < 12; ++e)
    {
        if (reinterpret_cast<const SCompoundBounds*>(aabb)->IntersectsSegment(&m_corners[kEdgePairs[e][0]], &m_corners[kEdgePairs[e][1]]))
            return true;
    }

    // 4) Any box edge crossing a frustum face quad?
    for (int e = 0; e < 12; ++e)
    {
        const D3DXVECTOR3& a = boxCorners[kEdgePairs[e][0]];
        const D3DXVECTOR3& b = boxCorners[kEdgePairs[e][1]];
        for (int f = 0; f < 6; ++f)
        {
            const D3DXVECTOR3* quad[4] =
            {
                &m_corners[kFaceQuads[f][0]], &m_corners[kFaceQuads[f][1]],
                &m_corners[kFaceQuads[f][2]], &m_corners[kFaceQuads[f][3]],
            };
            if (IntersectSegmentWithQuad(a, b, quad, &m_planes[f]))
                return true;
        }
    }

    // 5) Fallback containment: does frustum corner 0 lie inside all six box planes? (The original tests
    // only corner 0 for "box contains frustum", a preserved limitation.)
    D3DXPLANE boxPlanes[6];
    // +x, -x, +y, -y, +z, -z faces built from box-corner triples.
    D3DXPlaneFromPoints(&boxPlanes[0], &boxCorners[1], &boxCorners[3], &boxCorners[7]); // x = max
    D3DXPlaneFromPoints(&boxPlanes[1], &boxCorners[0], &boxCorners[4], &boxCorners[6]); // x = min
    D3DXPlaneFromPoints(&boxPlanes[2], &boxCorners[2], &boxCorners[6], &boxCorners[7]); // y = max
    D3DXPlaneFromPoints(&boxPlanes[3], &boxCorners[0], &boxCorners[1], &boxCorners[5]); // y = min
    D3DXPlaneFromPoints(&boxPlanes[4], &boxCorners[4], &boxCorners[5], &boxCorners[7]); // z = max
    D3DXPlaneFromPoints(&boxPlanes[5], &boxCorners[0], &boxCorners[2], &boxCorners[3]); // z = min
    for (int p = 0; p < 6; ++p)
    {
        if (PlaneDistance(boxPlanes[p], m_corners[0]) < 0.0f)
            return false;
    }
    return true;
}

// slot 10: 0xBBF560 — copy planes/corners/matrix, and optionally the debug mesh.
void CFrustum::CopyFrom(const CFrustum* src, BOOL copyDebug)
{
    memcpy(m_planes, src->m_planes, 0xC0);          // planes (0x60) + corners (0x60)
    memcpy(m_pViewProj, src->m_pViewProj, 0x40);

    if (copyDebug && src->m_pDebugVerts)
    {
        if (!m_pDebugVerts)
        {
            m_pDebugVerts = (SDebugVertex*)::operator new(0x240);   // 36 * 16
            for (int i = 0; i < 36; ++i)
                m_pDebugVerts[i].color = 0xFFFFFFFF;
        }
        memcpy(m_pDebugVerts, src->m_pDebugVerts, 0x240);
    }
    // quirk: if src has no debug mesh this keeps the existing one; a smaller one is not resized.
}

// slot 9: 0xBBEEB0 — forward to CopyFrom (slot 10).
void CFrustum::Update(const CFrustum* src, BOOL copyDebug)
{
    CopyFrom(src, copyDebug);
}
