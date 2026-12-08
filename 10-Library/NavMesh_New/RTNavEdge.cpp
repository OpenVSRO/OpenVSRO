#include "NavMesh_New/RTNavEdge.h"

#include <math.h>
#include <vector>

#include "NavMesh_New/RTNavEdgeGlobal.h"
#include "NavMesh_New/RTNavMeshTerrain.h"
#include "NavMesh_New/RegionManagerBody.h"      // g_pRegionManager
#include "BSLib/BSDebug.h"
#include "GFXFileManager/JArchiveFm.h"

// The base slots of CRTNavCell (LINKGAP pass): bodies folded with unrelated classes, named by
// the header.

// Slot 0 (Obj::GetField_0x2, 0x404050): the DWORD +08.
DWORD CRTNavCell::GetMember08()
{
    return m_dw08;
}

// Slot 1 (sub_9A7330): fld1.
float CRTNavCell::GetSlope()
{
    return 1.0f;
}

// Slot 2 (ReturnConst_1, 0x455EB0): mov al, 1.
bool CRTNavCell::Slot02()
{
    return true;
}

// Slot 3 (ReturnConst_0_4, 0x537ED0, retn 4): 0.
DWORD CRTNavCell::GetTileValue(const Vector3* /*pPos*/)
{
    return 0;
}

// Slot 4 (ReturnConst_0_4, 0x537ED0, retn 4): NULL.
Vector3* CRTNavCell::GetWorldNormal(const NavPlace* /*pPlace*/)
{
    return NULL;
}

// Slot 7 (ReturnConst_0_2, 0x4C5D50): xor al, al (only al is set).
BYTE CRTNavCell::Slot07()
{
    return 0;
}

// CRTNavCell::vf05 (0x9C1450): slots 5 and 6 share the body.
DWORD CRTNavCell::GetPlaceCell(const NavPlace* /*pPlace*/)
{
    return (DWORD)-1;
}

// Client: slot 8 (0x40ED10, the same body; RTNavEdge.h).
DWORD CRTNavCell::GetDungeonCellIndex(const NavPlace* /*pPlace*/)
{
    return (DWORD)-1;
}

// CRTNavEdgeInternal::vf07 (0x9C0A40). A cell index out of the vector throws (the checked index,
// STL_vector_Xran_312: at()); the NULL tests of the cell pointers are the binary's.
void CRTNavEdgeInternal::LinkCells()
{
    m_pCellA = &m_pMesh->m_vecCell.at(m_wCellA);
    if (m_pCellA)
    {
        m_pCellA->m_avecEdge[m_bySideA].push_back(this);
        ++m_pCellA->m_dwEdgeCount;
    }
    if ((m_byFlag30 & 3) == 0)
    {
        m_pCellB = &m_pMesh->m_vecCell.at(m_wCellB);
        if (m_pCellB)
        {
            m_pCellB->m_avecEdge[m_bySideB].push_back(this);
            ++m_pCellB->m_dwEdgeCount;
        }
    }
}

// CRTNavEdgeGlobal::vf07 (0x9C0B10). The own region's mesh must be the first associated region
// (assert dialog, line 70); the first cell comes from the own mesh (a checked index, no NULL
// test), the second (a non-border edge) from the other region's mesh when the region manager
// has it loaded (GetRegionMesh, slot 31; the mesh is taken as a terrain mesh unchecked). Only
// the first cell gets the edge in its side list.
void CRTNavEdgeGlobal::LinkCells()
{
    CRTNavMeshTerrain* pRgnA = m_pMesh;
    if (pRgnA->m_w08 != m_awAssocRgn[0]
        && !BSAssertDialog(70,
#ifdef SRO_CLIENT
                           "D:\\vss-od\\JMX_Library\\navmesh\\RTNavEdge.cpp",   // client 0x45D1E0
#else
                           "D:\\WORK2005\\Source\\JMX_Library\\NavMesh_new\\RTNavEdge.cpp",
#endif
                           "pRgnA->GetRegionID() == m_sData.AssocRgn[0]"))
        DebugBreak();
    m_pCellA = &pRgnA->m_vecCell.at(m_wCellA);
    m_pCellA->m_avecEdge[m_bySideA].push_back(this);
    ++m_pCellA->m_dwEdgeCount;
    m_pCellB = NULL;
    if ((m_byFlag30 & 3) == 0)
    {
        CRTNavMesh* pRgnB = static_cast<CRegionManagerBody*>(g_pRegionManager)->GetRegionMesh(m_awAssocRgn[1]);
        if (pRgnB)
            m_pCellB = static_cast<CRTNavMeshTerrain*>(pRgnB)->GetCell(m_wCellB);
    }
}

// j_STL_vector_Xran_312_2
CRTNavCellQuad* CRTNavMeshTerrain::GetCell(WORD wIndex)
{
    return &m_vecCell.at(wIndex);
}

// sub_9C0BD0: a jump to slot 3 of the edge part +0x10 (the argument passes through).
int CRTNavEdge::ReadNavEdge(CJArchiveFm* pArchive)
{
    NavEdge* pEdge = &m_NavEdge;
    return pEdge->Read(pArchive);
}

// sub_9C0A30
CRTNavCellQuad* CRTNavEdge::GetOtherCell(CRTNavCellQuad* pCell)
{
    if (m_pCellA == pCell)
        return m_pCellB;
    return m_pCellA;
}

// ---------------------------------------------------------------------------------------------
// CRTNavCellQuad

// CRTNavCellQuad::vf03
DWORD CRTNavCellQuad::GetTileValue(const Vector3* pPos)
{
    return ((CRTNavMeshTerrain*)m_dw04)->GetTileValue(pPos);
}

// CRTNavCellQuad::vf04
Vector3* CRTNavCellQuad::GetWorldNormal(const NavPlace* pPlace)
{
    return ((CRTNavMeshTerrain*)m_dw04)->GetTerrainNormal(pPlace);
}

// CRTNavCellQuad::vf09: the edge's Classify takes the far end first (epsilon 0.0); an edge
// with both ends on one side counts when the segment lies in the rectangle.
int CRTNavCellQuad::CrossEdge(const Line2D* pLine, CRTNavCellQuad** ppNextCell,
                              CRTNavEdge** ppEdge, Point2D* pCross)
{
    int nInside = 0;
    for (int nSide = 0; nSide < SIDE_COUNT; ++nSide)
    {
        std::vector<CRTNavEdge*>& vecEdge = m_avecEdge[nSide];
        for (unsigned int i = 0; i < vecEdge.size(); ++i)
        {
            CRTNavEdge* pEdge = vecEdge[i];
            int nSign1 = 2 * (pEdge->Classify(&pLine->p1, 0.0f) == 2) - 1;
            int nSign0 = 2 * (pEdge->Classify(&pLine->p0, 0.0f) == 2) - 1;
            if (nSign0 * nSign1 >= 0)
            {
                if (ContainsLine(pLine) == 1)
                    ++nInside;
            }
            else
            {
                int nCross = Line2D_Intersect(&pEdge->GetMember14()->line, pCross, pLine);
                if (nCross == 2 || nCross == 3)
                {
                    *ppNextCell = pEdge->GetOtherCell(this);
                    *ppEdge = pEdge;
                    return 2;
                }
            }
        }
    }
    return nInside == (int)m_dwEdgeCount;
}

// CRTNavCellQuad::vf10: the object indexes are checked against both vectors (at()).
void CRTNavCellQuad::Load(CJArchiveFm* pArchive)
{
    CRTNavMeshTerrain* pTerrain = (CRTNavMeshTerrain*)m_dw04;
    pArchive->ReadValue(m_ptMin);
    pArchive->ReadValue(m_ptMax);
    m_fCenterX = (m_ptMin.x + m_ptMax.x) * 0.5f;
    m_fCenterZ = 0.5f * (m_ptMax.z + m_ptMin.z);
    BYTE byCount;
    pArchive->ReadValue(byCount);
    int nCount = byCount;
    m_vecObject.resize(nCount);
    for (int i = 0; i < nCount; ++i)
    {
        WORD wIndex;
        pArchive->ReadValue(wIndex);
        m_vecObject.at(i) = pTerrain->m_vecObject.at(wIndex);
    }
}

// sub_9C1350: the binary checks the iterators (_Xinvarg / _Xran) and erases with memmove.
int CRTNavCellQuad::RemoveNonInternalEdges()
{
    int nSide = 0;
    do
    {
        std::vector<CRTNavEdge*>& vecEdge = m_avecEdge[nSide];
        std::vector<CRTNavEdge*>::iterator it = vecEdge.begin();
        while (it != vecEdge.end())
        {
            if ((*it)->IsInternal())
                ++it;
            else
                it = vecEdge.erase(it);
        }
        ++nSide;
    }
    while (nSide < SIDE_COUNT);
    return nSide;
}

// sub_9C1460
BOOL CRTNavCellQuad::ContainsLine(const Line2D* pLine) const
{
    if (m_ptMin.x <= pLine->p0.x && pLine->p0.x < m_ptMax.x && m_ptMin.z <= pLine->p0.z
        && pLine->p0.z < m_ptMax.z && ContainsPoint(&pLine->p1) == 1)
    {
        return TRUE;
    }
    return FALSE;
}

// sub_9C1050. The length is compared as a double with the float 0.2 (dbl_B45DE8).
BOOL CRTNavCellQuad::StepTowardCenter(Point2D* pPoint) const
{
    static const double s_dStep = 0.199999988079071;
    Point2D v;
    v.x = m_fCenterX - pPoint->x;
    v.z = m_fCenterZ - pPoint->z;
    float fLenSq = v.z * v.z + v.x * v.x;
    float fLen = (float)sqrt(fLenSq);
    if ((double)fLen > s_dStep)
    {
        NavEdgeLine::Normalize(&v);
        v.x = (float)(v.x * s_dStep);
        v.z = (float)(s_dStep * v.z);
    }
    pPoint->x = pPoint->x + v.x;
    pPoint->z = pPoint->z + v.z;
    return TRUE;
}

// sub_9C14B0
BOOL CRTNavCellQuad::ContainsPoint(const Point2D* pPoint) const
{
    if (m_ptMin.x <= pPoint->x && pPoint->x < m_ptMax.x && m_ptMin.z <= pPoint->z
        && pPoint->z < m_ptMax.z)
    {
        return TRUE;
    }
    return FALSE;
}
