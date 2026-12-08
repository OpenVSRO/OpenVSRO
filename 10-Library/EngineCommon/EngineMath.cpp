#include "EngineCommon/EngineMath.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "BSLib/BSDebug.h"

namespace
{

}  // namespace

// One edge test of NavTriangle::IntersectSegment: the side of pPoint against the edge pFrom - pTo
// (the cross product of the normal and the edge, dotted with pPoint - pFrom; the floats are
// stored as the binary does).
float NavTriangle::EdgeSide(const Vector3* pFrom, const Vector3* pTo, const Vector3* pPoint) const
{
    const Vector3* pNormal = &this->normal;
    float fEX = pTo->x - pFrom->x;
    float fEY = pTo->y - pFrom->y;
    float fEZ = pTo->z - pFrom->z;
    float fCX = pNormal->y * fEZ - pNormal->z * fEY;
    float fCY = pNormal->z * fEX - fEZ * pNormal->x;
    float fCZ = fEY * pNormal->x - fEX * pNormal->y;
    float fDX = pPoint->x - pFrom->x;
    float fDY = pPoint->y - pFrom->y;
    float fDZ = pPoint->z - pFrom->z;
    float fSide = fDY * fCY + fDX * fCX + fDZ * fCZ;
    return fSide;
}

Vector3* Vector3::TransformCoord(Vector3* pOut, const Vector3* pVec, const Matrix44* pMatrix)
{
    pOut->x = pMatrix->_21 * pVec->y + pVec->x * pMatrix->_11 + pMatrix->_31 * pVec->z
            + pMatrix->_41;
    pOut->y = pMatrix->_12 * pVec->x + pMatrix->_22 * pVec->y + pMatrix->_32 * pVec->z
            + pMatrix->_42;
    pOut->z = pMatrix->_13 * pVec->x + pMatrix->_23 * pVec->y + pMatrix->_33 * pVec->z
            + pMatrix->_43;
    return pOut;
}

// sro_client 0x45E030
Vector3* Vector3::TransformNormal(Vector3* pOut, const Vector3* pVec, const Matrix44* pMatrix)
{
    pOut->x = pMatrix->_21 * pVec->y + pVec->x * pMatrix->_11 + pMatrix->_31 * pVec->z;
    pOut->y = pMatrix->_12 * pVec->x + pMatrix->_22 * pVec->y + pMatrix->_32 * pVec->z;
    pOut->z = pMatrix->_13 * pVec->x + pMatrix->_23 * pVec->y + pMatrix->_33 * pVec->z;
    return pOut;
}

// sro_client 0x4FA840
Vector3* Vector3::Normalized(Vector3* pOut) const
{
    float fSquare = this->y * this->y + this->x * this->x + this->z * this->z;
    float fLength = (float)sqrt((double)fSquare);
    pOut->x = this->x / fLength;
    pOut->y = this->y / fLength;
    pOut->z = this->z / fLength;
    return pOut;
}

Matrix44* Matrix44_InverseAffine(Matrix44* pOut, const Matrix44* m)
{
    memset(pOut, 0, 0x40);
    pOut->_44 = 1.0f;
    pOut->_33 = 1.0f;
    pOut->_22 = 1.0f;
    pOut->_11 = 1.0f;
    // A NaN passes each test.
    float fDiff = (float)(m->_44 - 1.0);
    fDiff = (float)fabs(fDiff);
    if (fDiff > 0.001f)
        return pOut;
    fDiff = (float)fabs(m->_14);
    if (fDiff > 0.001f)
        return pOut;
    fDiff = (float)fabs(m->_24);
    if (fDiff > 0.001f)
        return pOut;
    fDiff = (float)fabs(m->_34);
    if (fDiff > 0.001f)
        return pOut;

    double dC0 = (double)m->_33 * m->_22 - (double)m->_32 * m->_23;
    double dC1 = (double)m->_33 * m->_21 - (double)m->_31 * m->_23;
    double dC2 = (double)m->_32 * m->_21 - (double)m->_31 * m->_22;
    float fInvDet = (float)(1.0 / (m->_11 * dC0 - m->_12 * dC1 + m->_13 * dC2));
    float f00 = (float)(dC0 * fInvDet);
    pOut->_11 = f00;
    float fNegInvDet = -fInvDet;
    float f01 = (float)(((double)m->_33 * m->_12 - (double)m->_32 * m->_13) * fNegInvDet);
    pOut->_12 = f01;
    float f02 = (float)(((double)m->_23 * m->_12 - (double)m->_22 * m->_13) * fInvDet);
    pOut->_13 = f02;
    pOut->_14 = 0.0f;
    float f10 = (float)(dC1 * fNegInvDet);
    pOut->_21 = f10;
    float f11 = (float)(((double)m->_33 * m->_11 - (double)m->_31 * m->_13) * fInvDet);
    pOut->_22 = f11;
    float f12 = (float)(((double)m->_23 * m->_11 - (double)m->_21 * m->_13) * fNegInvDet);
    pOut->_23 = f12;
    pOut->_24 = 0.0f;
    float f20 = (float)(dC2 * fInvDet);
    pOut->_31 = f20;
    float f21 = (float)(fNegInvDet * ((double)m->_32 * m->_11 - (double)m->_31 * m->_12));
    pOut->_32 = f21;
    float f22 = (float)(fInvDet * ((double)m->_22 * m->_11 - (double)m->_21 * m->_12));
    pOut->_33 = f22;
    pOut->_34 = 0.0f;
    pOut->_41 = (float)-((double)f10 * m->_42 + (double)m->_41 * f00 + (double)m->_43 * f20);
    pOut->_42 = (float)-((double)f11 * m->_42 + (double)m->_41 * f01 + (double)m->_43 * f21);
    pOut->_43 = (float)-((double)f12 * m->_42 + (double)m->_41 * f02 + (double)m->_43 * f22);
    pOut->_44 = 1.0f;
    return pOut;
}

Matrix44* Matrix44_RotationY(Matrix44* pOut, float fAngle)
{
    float fSin = (float)sin((double)fAngle);
    float fCos = (float)cos((double)fAngle);
    memset(pOut, 0, 0x40);
    pOut->_44 = 1.0f;
    pOut->_22 = 1.0f;
    pOut->_11 = fCos;
    pOut->_13 = fSin;
    pOut->_31 = -fSin;
    pOut->_33 = fCos;
    return pOut;
}

int Plane_IntersectSegment(const Plane* pPlane, const Vector3* pEnd, const Vector3* pStart,
                           Vector3* pOut)
{
    float fStart = pStart->x * pPlane->a + pStart->y * pPlane->b + pStart->z * pPlane->c
                 + pPlane->d;
    float fEnd = pEnd->x * pPlane->a + pEnd->y * pPlane->b + pEnd->z * pPlane->c + pPlane->d;
    // Only a product below 0 goes on (0 and NaN return).
    if (!((double)fEnd * fStart < 0.0))
        return 0;
    float fAbsStart = (float)fabs(fStart);
    float fAbsEnd = (float)fabs(fEnd);
    float fSum = fAbsEnd + fAbsStart;
    float fT = fAbsStart / fSum;
    float fDX = pEnd->x - pStart->x;
    float fDY = pEnd->y - pStart->y;
    float fDZ = pEnd->z - pStart->z;
    float fStepX = fDX * fT;
    float fStepY = fDY * fT;
    float fStepZ = fT * fDZ;
    float fX = pStart->x + fStepX;
    float fY = fStepY + pStart->y;
    float fZ = pStart->z + fStepZ;
    pOut->x = fX;
    pOut->y = fY;
    pOut->z = fZ;
    return 1;
}

// The x87 code keeps the products in extended precision; the quotients and differences are
// stored as floats like the binary's stack temporaries.
int Line2D_Intersect(const Line2D* pA, Point2D* pOut, const Line2D* pB)
{
    float fBZ0 = pB->p0.z - pA->p0.z;
    float fAX = pA->p1.x - pA->p0.x;
    float fBX0 = pB->p0.x - pA->p0.x;
    float fAZ = pA->p1.z - pA->p0.z;
    float fBX = pB->p1.x - pB->p0.x;
    float fBZ = pB->p1.z - pB->p0.z;
    float fNum = fAX * fBZ0 - fAZ * fBX0;
    float fDen = fAZ * fBX - fAX * fBZ;
    if (fDen == 0.0)
        return (0.0 == fNum) ? 0 : 5;
    float fT = fNum / fDen;
    float fS = (fBZ0 * fBX - fBX0 * fBZ) / fDen;
    if (pOut)
    {
        pOut->x = fBX * fT + pB->p0.x;
        pOut->z = fBZ * fT + pB->p0.z;
    }
    // The tests in the binary's order (a NaN parameter counts as inside for t, outside for s).
    if (!(fT < 0.0 || fT > 1.0))
    {
        if (fS >= 0.0)
        {
            if (fS <= 1.0)
                return 2;
            if (fS >= 0.0 && fS <= 1.0)
                return 3;
        }
    }
    else if (fS >= 0.0 && fS <= 1.0)
    {
        return 3;
    }
    if (fT < 0.0 || 1.0 < fT)
        return 1;
    return 4;
}

// sub_9BF7D0. The floats are stored as the binary does.
void NavTriangle::ComputePlane()
{
    float fE1X = v[2].x - v[0].x;
    float fE1Y = v[2].y - v[0].y;
    float fE1Z = v[2].z - v[0].z;
    float fE2X = v[1].x - v[0].x;
    float fE2Y = v[1].y - v[0].y;
    float fE2Z = v[1].z - v[0].z;
    normal.x = fE1Z * fE2Y - fE2Z * fE1Y;
    normal.y = fE2Z * fE1X - fE1Z * fE2X;
    normal.z = fE1Y * fE2X - fE1X * fE2Y;
    normal.Normalize();
    plane.a = normal.x;
    plane.b = normal.y;
    plane.c = normal.z;
    plane.d = -(normal.x * v[0].x + v[0].y * normal.y + v[0].z * normal.z);
}

// sub_9BF780
void NavTriangle::SetCorners(const Vector3* pA, const Vector3* pB, const Vector3* pC)
{
    v[0] = *pA;
    v[1] = *pB;
    v[2] = *pC;
    ComputePlane();
}

// sub_537E10
void Plane::FromPoints(Plane* pPlane, const Vector3* p1, const Vector3* p2, const Vector3* p3)
{
    float e1x = p3->x - p1->x;
    float e1y = p3->y - p1->y;
    float e1z = p3->z - p1->z;
    float e2x = p2->x - p1->x;
    float e2y = p2->y - p1->y;
    float e2z = p2->z - p1->z;
    Vector3 n;
    n.x = e1z * e2y - e2z * e1y;
    n.y = e2z * e1x - e1z * e2x;
    n.z = e1y * e2x - e1x * e2y;
    n.Normalize();
    pPlane->a = n.x;
    pPlane->b = n.y;
    pPlane->c = n.z;
    pPlane->d = -(n.z * p1->z + n.y * p1->y + n.x * p1->x);
}

bool NavTriangle::IntersectSegment(Vector3* pOut, const Vector3* pEnd, const Vector3* pStart) const
{
    if (!Plane_IntersectSegment(&this->plane, pEnd, pStart, pOut))
        return false;
    // A NaN side passes each test.
    if (EdgeSide(&this->v[0], &this->v[1], pOut) < 0.0)
        return false;
    if (EdgeSide(&this->v[1], &this->v[2], pOut) < 0.0)
        return false;
    return !(EdgeSide(&this->v[2], &this->v[0], pOut) < 0.0);
}

BOOL NavTriangle::HasMinAngles(const Vector3* pA, const Vector3* pB, const Vector3* pC)
{
    Vector3 vCB;
    Vector3 vAC;
    Vector3 vBA;
    vCB.x = pC->x - pB->x;
    vCB.z = pC->z - pB->z;
    vAC.x = pA->x - pC->x;
    vAC.z = pA->z - pC->z;
    vBA.x = pB->x - pA->x;
    vBA.z = pB->z - pA->z;
    vBA.y = 0.0f;
    vAC.y = 0.0f;
    vCB.y = 0.0f;
    Vector3::Angle(&vAC, &vCB);
    Vector3::Angle(&vBA, &vAC);
    Vector3::Angle(&vCB, &vBA);
    // 30 degrees (0.5235988f); a NaN angle passes.
    if (Vector3::Angle(&vAC, &vCB) < 0.52359879f)
        return FALSE;
    if (Vector3::Angle(&vBA, &vAC) < 0.52359879f)
        return FALSE;
    if (Vector3::Angle(&vCB, &vBA) < 0.52359879f)
        return FALSE;
    return TRUE;
}

// The copy at 0x545450 is in the AI code of SR_GameServer (it was linked there first); NavMesh_new
// (NavTriangle::HasMinAngles) calls the same copy.
float Vector3::Angle(const Vector3* pA, const Vector3* pB)
{
    float fDot = pA->x * pB->x + pA->y * pB->y + pA->z * pB->z;
    float fSquareB = pB->y * pB->y + pB->x * pB->x + pB->z * pB->z;
    float fLengthB = (float)sqrt((double)fSquareB);
    float fSquareA = pA->y * pA->y + pA->x * pA->x + pA->z * pA->z;
    float fLengthA = (float)sqrt((double)fSquareA);
    float fLengths = fLengthA * fLengthB;
    float fCos = fDot / fLengths;
    if (fCos < -1.0f)
        return (float)acos(-1.0);
    // Not below 1 (a zero vector's NaN included): 0.
    if (!(fCos < 1.0f))
        return (float)acos(1.0);
    return (float)acos((double)fCos);
}

// 0x405270: in the binary linked in SR_GameServer (AgentMsg.cpp range).
float Vector3::Length() const
{
    float fSquare = this->y * this->y + this->x * this->x + this->z * this->z;
    return (float)sqrt(fSquare);
}

// 0x997580: in the binary linked in NavMesh_new (RTNavMeshDungeon.cpp range).
float Vector3::LengthSq() const
{
    return this->y * this->y + this->x * this->x + this->z * this->z;
}

// 0x4328C0: in the binary linked in SR_GameServer (GObjRelationMgr.cpp range).
// sub_4328C0: a zero (or negative) length gives the scale 0, so the vector becomes 0 / 0 / 0.
void Vector3::Normalize()
{
    float fSquare = this->y * this->y + this->x * this->x + this->z * this->z;
    float fLength = (float)sqrt(fSquare);
    float fScale = 0.0f;
    if (fLength > 0.0f)
        fScale = 1.0f / fLength;
    this->x = this->x * fScale;
    this->y = fScale * this->y;
    this->z = fScale * this->z;
}

// sro_client 0xCA9D60 (the EasyFx code range).
void Vector4::Normalize()
{
    float fSquare = this->y * this->y + this->x * this->x + this->z * this->z + this->w * this->w;
    float fLength = (float)sqrt(fSquare);
    float fScale = 0.0f;
    if (fLength > 0.0f)
        fScale = 1.0f / fLength;
    this->x = this->x * fScale;
    this->y = fScale * this->y;
    this->z = this->z * fScale;
    this->w = fScale * this->w;
}

// 0x48C930: in the binary linked in SR_GameServer (GObjIDAllocator_2.cpp range).
void Vector3::ToInt(Vector3i* pOut) const
{
    pOut->x = (int)this->x;
    pOut->y = (int)this->y;
    pOut->z = (int)this->z;
}

// 0x54A680: in the binary linked in SR_GameServer (AIFactoryObj.cpp range).
Vector3* Vector3::Cross(Vector3* pOut, const Vector3* pA, const Vector3* pB)
{
    pOut->x = pB->z * pA->y - pB->y * pA->z;
    pOut->y = pA->z * pB->x - pA->x * pB->z;
    pOut->z = pB->y * pA->x - pB->x * pA->y;
    return pOut;
}

// 0x9BF8B0: in the binary linked in NavMesh_new (RTNavCellTri.cpp range).
BOOL Vector3::IsEqual(const Vector3* pA, const Vector3* pB)
{
    return pA->x == pB->x && pA->y == pB->y && pA->z == pB->z;
}

namespace
{

// One edge test of NavTriangle::ProjectContains: (normal x (pTo - pFrom)) . (pPos - pFrom), the
// products in the order of the binary, every value stored as float.
float ProjectEdgeSide(const NavTriangle* pTri, const Vector3* pFrom, const Vector3* pTo,
                      const Vector3* pPos)
{
    float fEdgeX = pTo->x - pFrom->x;
    float fEdgeY = pTo->y - pFrom->y;
    float fEdgeZ = pTo->z - pFrom->z;
    float fSideX = fEdgeZ * pTri->normal.y - pTri->normal.z * fEdgeY;
    float fSideY = pTri->normal.z * fEdgeX - fEdgeZ * pTri->normal.x;
    float fSideZ = fEdgeY * pTri->normal.x - fEdgeX * pTri->normal.y;
    float fDX = pPos->x - pFrom->x;
    float fDY = pPos->y - pFrom->y;
    float fDZ = pPos->z - pFrom->z;
    float fDot = fDY * fSideY + fDX * fSideX + fDZ * fSideZ;
    return fDot;
}

}  // namespace

// 0x9C0620: in the binary linked in NavMesh_new (RTNavCellTri.cpp range).
bool NavTriangle::ProjectContains(Vector3* pPos) const
{
    if (0.0 == this->plane.b)
        pPos->y = 0.0f;
    else
        pPos->y = -((this->plane.c * pPos->z + this->plane.a * pPos->x + this->plane.d)
                    / this->plane.b);
    if (ProjectEdgeSide(this, &this->v[0], &this->v[1], pPos) < 0.0)
        return false;
    if (ProjectEdgeSide(this, &this->v[1], &this->v[2], pPos) < 0.0)
        return false;
    return !(ProjectEdgeSide(this, &this->v[2], &this->v[0], pPos) < 0.0);
}
