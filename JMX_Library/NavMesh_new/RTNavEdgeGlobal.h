#pragma once

#include <winsock2.h>
#include <windows.h>

#include <new>

#include "EngineCommon/EngineMath.h"            // Point2D, Line2D

class CJArchiveFm;          // GFXFileManager/JArchiveFm.h
class CRTNavCellQuad;
class CRTNavMeshTerrain;

// RTNavEdge.h: the navigation mesh edges of the server's navmesh (CRTNavEdgeGlobal vftable
// 0xB43724 and CRTNavEdgeInternal vftable 0xB436F8, 10 slots each; the base CRTNavEdge 0xB436D0
// has 9 pure slots). Slots 0 .. 6 and 8 are one body for both classes (identical-code folding)
// and are defined here on the common base; slot 7 and the scalar deleting destructor (slot 9)
// are the classes' own.

// ---------------------------------------------------------------------------------------------
// The 2D line of an edge with its cached normal (NavEdge +4, 0x1C bytes; CRTNavEdge slot 1
// returns its address). The helpers take the line in a register.

struct NavEdgeLine
{
    // sub_9A77A0 (vector in esi): the vector scaled to length 1 (the length and its reciprocal
    // rounded to float; a zero vector stays zero).
    static void Normalize(Point2D* pv);
    static void StepTowardCenter(Point2D* pPoint, float fCenterX, float fCenterZ);
    // sub_9A7750 (line in edi): the normal of the line (the direction p1 - p0 normalised, then
    // turned: (x, z) becomes (z, -x)); bNormal is set.
    void ComputeNormal();
    // sub_9A76D0 (line in eax, point in esi, retn 4): the side of the point (the distance along
    // the normal from p0, rounded to float; the normal is computed first when it is not):
    // 2 when the distance is above fEpsilon, 1 when it is below -fEpsilon, else 0.
    int Classify(const Point2D* pPoint, float fEpsilon);
#ifdef SRO_CLIENT
    // Client only (no caller in the client; no server copy): sro_client 0x40F330 (line in eax,
    // point in esi, result in st0): the distance of the point along the normal from p0 (the
    // normal computed first when it is not), rounded to float: Classify without the epsilon.
    float GetDistance(const Point2D* pPoint);
    // sro_client 0x40F3C0 (line in eax, pOut in ecx): the direction p1 - p0 scaled to length 1
    // (Normalize). eax: whatever Normalize leaves; void here.
    void GetDirection(Point2D* pOut) const;
#endif

    Line2D      line;       // +00
    Point2D     normal;     // +10
    bool        bNormal;    // +18
};

C_ASSERT(FIELD_OFFSET(NavEdgeLine, normal) == 0x10);
C_ASSERT(sizeof(NavEdgeLine) == 0x1C);

// NavEdge (vftable 0xB436A8, 4 slots, 0x20 bytes): the edge part of a CRTNavEdge (+0x10). The
// edges of CRTNavEdgeGlobal hold a NavEdgeGlobal there (vftable 0xB436BC, the same layout; the
// CRTNavEdgeGlobal constructors construct it in place). Slot names are ours. In the binary the
// edge part goes on to +0x3C (NavEdgeGlobal's copy constructor 0x9A56A0 copies the flag, the
// sides and the indexes too); the rewrite keeps those members in the CRTNavEdge classes.
struct NavEdge
{
public:
    // Inline in the element constructor of std::vector<CRTNavEdgeInternal>::resize (0x9A1E80):
    // only the normal flag is set; the line is not initialised.
    NavEdge()
    {
        m_Line.bNormal = false;
    }

    // ReturnConst_0_6 (0x559C70): 0 (NavEdgeGlobal: 1).
    virtual int IsGlobal()                                                  // 0
    {
        return 0;
    }
    // ReturnConst_1_3 (0x5ECFD0): 1 (NavEdgeGlobal: 0).
    virtual int IsInternal()                                                // 1
    {
        return 1;
    }
    // NavEdge::vf02 (0x9A7430) / vf03 (0x9A75E0), both retn 4: the edge part written to /
    // read from the archive: the line (16 bytes), the flag and the two sides (bytes +0x20 ..
    // +0x22) and the two cell indexes (WORDs +0x24 / +0x26; members of the owning CRTNavEdge in
    // the rewrite). NavEdgeGlobal adds its two regions. eax: the address the last WORD went to /
    // came from.
    virtual int Write(CJArchiveFm* pArchive);                               // 2
    virtual int Read(CJArchiveFm* pArchive);                                // 3

public:
    NavEdgeLine m_Line;     // +04
};

C_ASSERT(sizeof(NavEdge) == (sizeof(void*) == 8 ? 40 : 0x20));

// NavEdgeGlobal (vftable 0xB436BC): the edge part of CRTNavEdgeGlobal. Slots 0 and 1 swap the
// answers of NavEdge.
struct NavEdgeGlobal : public NavEdge
{
public:
    // ReturnConst_1_3 (0x5ECFD0): 1.
    virtual int IsGlobal()                                                  // 0
    {
        return 1;
    }
    // ReturnConst_0_6 (0x559C70): 0.
    virtual int IsInternal()                                                // 1
    {
        return 0;
    }
    // NavEdgeGlobal::vf02 (0x9A73E0): NavEdge::Write, then the two region WORDs of the edge
    // (CRTNavEdgeGlobal::m_awAssocRgn; a full buffer is flushed first). eax: the address the
    // second WORD went to.
    virtual int Write(CJArchiveFm* pArchive);                               // 2
    // NavEdgeGlobal::vf03 (0x9A7580): NavEdge::Read, then the two region WORDs (the buffer is
    // refilled when fewer than 2 bytes are left). eax: the address the second WORD came from.
    virtual int Read(CJArchiveFm* pArchive);                                // 3
};

C_ASSERT(sizeof(NavEdgeGlobal) == (sizeof(void*) == 8 ? 40 : 0x20));

// ---------------------------------------------------------------------------------------------

class CRTNavEdge
{
public:
    // Obj::GetField_0x30 (0x9A76C0): BYTE +0x30 (mov al; the upper bits of eax are not set).
    virtual BYTE GetFlag30();                                               // 0
    // Obj::FieldPtr_0x14 (0x9A7850): the address of the member +0x14 (the line of the edge
    // part).
    virtual NavEdgeLine* GetMember14();                                     // 1
    // Obj::SetField_0x30 (0x9A7860): BYTE +0x30; returns the value (mov al; upper bits not set).
    virtual BYTE SetFlag30(BYTE byValue);                                   // 2
    // sub_9A7870 (retn 8): NavEdgeLine::Classify of the line +0x14.
    virtual int Classify(const Point2D* pPoint, float fEpsilon);            // 3
    // sub_9A7810: bits 0 / 1 of the flag +0x30 (set: the edge has one cell only; LinkCells does
    // not link the second cell then).
    virtual BOOL IsBorder();                                                // 4
    // sub_9A7820 / sub_9A7890 / sub_9C0BD0: jumps to slots 0 / 1 / 3 of the edge part +0x10
    // (the stack arguments pass through).
    virtual int IsGlobal();                                                 // 5
    virtual int IsInternal();                                               // 6
    // Slot 7 (CRTNavEdgeInternal 0x9C0A40, CRTNavEdgeGlobal 0x9C0B10 chunk 69): the cells of the
    // edge from their indexes in the owner mesh's cell vector; CRTNavMeshTerrain::LinkEdges
    // calls it for every edge.
    virtual void LinkCells() = 0;                                           // 7
    virtual int ReadNavEdge(CJArchiveFm* pArchive);                         // 8

    // sub_9C0A30 (__thiscall edge, cell pushed; CRTNavCellQuad::CrossEdge): the cell on the
    // other side: m_pCellB when pCell is m_pCellA, else m_pCellA.
    CRTNavCellQuad* GetOtherCell(CRTNavCellQuad* pCell);                    // 0x9C0A30

public:
    CRTNavMeshTerrain*  m_pMesh;        // +04 the owner mesh (its cells +0x48)
    CRTNavCellQuad*     m_pCellA;       // +08 the first cell (LinkCells)
    CRTNavCellQuad*     m_pCellB;       // +0C the second cell
    NavEdge             m_NavEdge;      // +10 (a NavEdgeGlobal in CRTNavEdgeGlobal)
    BYTE                m_byFlag30;     // +30
    BYTE                m_bySideA;      // +31 the side of the edge in the first cell
    BYTE                m_bySideB;      // +32 the side of the edge in the second cell
    // The cell indexes of both classes (NavEdge::Write / Read move +0x30 .. +0x37 with the
    // edge part, so they are kept in the base).
    WORD                m_wCellA;       // +34 the index of the first cell (LinkCells)
    WORD                m_wCellB;       // +36 the index of the second cell
};

C_ASSERT(FIELD_OFFSET(CRTNavEdge, m_pMesh) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(CRTNavEdge, m_NavEdge) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(FIELD_OFFSET(CRTNavEdge, m_byFlag30) == (sizeof(void*) == 8 ? 72 : 0x30));
C_ASSERT(FIELD_OFFSET(CRTNavEdge, m_bySideB) == (sizeof(void*) == 8 ? 74 : 0x32));
C_ASSERT(FIELD_OFFSET(CRTNavEdge, m_wCellA) == (sizeof(void*) == 8 ? 76 : 0x34));

// The two edge classes add the scalar deleting destructor as slot 9 (the vectors of
// CRTNavMeshTerrain destroy their elements through it, sub_9A2D30 / sub_9A2F30).
class CRTNavEdgeInternal : public CRTNavEdge
{
public:
    // Inline in std::vector<CRTNavEdgeInternal>::resize (0x9A1E80, CRTNavMeshTerrain's loader):
    // no mesh and no cells, the flag 0, the sides 0xFF and the cell indexes 0xFFFF; the line of
    // the edge part is not initialised.
    CRTNavEdgeInternal()
    {
        m_pMesh = NULL;
        m_pCellA = NULL;
        m_pCellB = NULL;
        m_byFlag30 = 0;
        m_bySideA = 0xFF;
        m_bySideB = 0xFF;
        m_wCellA = 0xFFFF;
        m_wCellB = 0xFFFF;
    }

    virtual void LinkCells();                                               // 7 (0x9C0A40)
    virtual ~CRTNavEdgeInternal() {}                                        // 9 (0x9A78A0)
};

C_ASSERT(sizeof(CRTNavEdgeInternal) == (sizeof(void*) == 8 ? 80 : 0x38));

class CRTNavEdgeGlobal : public CRTNavEdge
{
public:
    // The element of std::vector<CRTNavEdgeGlobal>::resize (0x9A1F20, IDA's
    // CRTNavEdgeGlobal::ctor; CRTNavMeshTerrain's loader): no mesh and no cells, a NavEdgeGlobal
    // edge part (its line not initialised, the normal flag 0), the flag 0, the sides 0xFF, the
    // cell indexes and the regions 0xFFFF.
    CRTNavEdgeGlobal()
    {
        m_pMesh = NULL;
        m_pCellA = NULL;
        m_pCellB = NULL;
        ::new (static_cast<void*>(&m_NavEdge)) NavEdgeGlobal;
        m_byFlag30 = 0;
        m_bySideA = 0xFF;
        m_bySideB = 0xFF;
        m_wCellA = 0xFFFF;
        m_wCellB = 0xFFFF;
        m_awAssocRgn[0] = 0xFFFF;
        m_awAssocRgn[1] = 0xFFFF;
    }
    // CRTNavEdgeGlobal::ctor_2 (0x9A6EE0, the compiler's copy constructor): +04 .. +0C, then
    // the edge part through NavEdgeGlobal's copy constructor (0x9A56A0: the line, the flag,
    // the sides, the indexes and the regions).
    CRTNavEdgeGlobal(const CRTNavEdgeGlobal& other)
        : CRTNavEdge(other)
    {
        ::new (static_cast<void*>(&m_NavEdge))
            NavEdgeGlobal(static_cast<const NavEdgeGlobal&>(other.m_NavEdge));
        m_wCellA = other.m_wCellA;
        m_wCellB = other.m_wCellB;
        m_awAssocRgn[0] = other.m_awAssocRgn[0];
        m_awAssocRgn[1] = other.m_awAssocRgn[1];
    }

    virtual void LinkCells();                                               // 7 (0x9C0B10)
    virtual ~CRTNavEdgeGlobal() {}                                          // 9 (0x9A7830)

public:
    // m_wCellA / m_wCellB (+34 / +36): the index of the cell in the own region's mesh and in
    // the other region's mesh.
    WORD    m_awAssocRgn[2]; // +38 the own region and the other one (m_sData.AssocRgn)
};

C_ASSERT(sizeof(CRTNavEdgeGlobal) == (sizeof(void*) == 8 ? 88 : 0x3C));
