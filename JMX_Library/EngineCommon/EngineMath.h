#pragma once

#include <windows.h>

// EngineMath.h: the value types of the engine math (vector, matrix, plane, navigation triangle,
// object angle) and the small vector helpers. Shared code: no server headers. The binary has no
// names for these types; the names are ours (the client may alias them to the D3DX types later,
// in this one place).

// ---------------------------------------------------------------------------------------------
// Value types
struct Matrix44;
struct Vector3i;

// A 2D vector (0x08): texture coordinates of the client's interface resources (u = x, v = y;
// the client's D3DXVECTOR2 has the same layout). Added for sro_client; the servers do not use it.
struct Vector2
{
    float   x;              // +0
    float   y;              // +4
};

C_ASSERT(sizeof(Vector2) == 0x08);

// A 3D vector (0x0C): positions, directions and offsets everywhere (the client's D3DXVECTOR3 has
// the same layout).
struct Vector3
{
    float   x;              // +0
    float   y;              // +4
    float   z;              // +8

    // As D3DXVECTOR3: the vector as an array of three floats.
    operator float*()               { return &x; }
    operator const float*() const   { return &x; }

    // Former free functions (R4b2, Vector3 placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own. The static ones
    // take no Vector3.
    // sub_405270: the length of a 3D vector (y * y + x * x + z * z, then the square root).
    float Length() const;                                   // 0x405270
    // sub_997580 (vector in eax): the squared length (y * y + x * x + z * z). The copy in the
    // binary is linked in the NavMesh_new code (RTNavMeshDungeon.cpp range).
    float LengthSq() const;                                 // 0x997580
    // sub_4328C0 (vector in esi): scales the vector to length 1; a length not above 0 makes it
    // 0 / 0 / 0.
    void Normalize();                                       // 0x4328C0
    // sub_48C930 (out in edi, position in esi; sub_58E5F0): the position as whole units (truncated).
    void ToInt(Vector3i* pOut) const;                       // 0x48C930
    // sub_545450 (pA in eax, pB in ecx): the angle between two 3D vectors (radians, acos of the
    // normalised dot product clamped to -1 .. 1). The copy in the binary sits in the AI
    // code of SR_GameServer (AITactics_ExtRoutine.cpp range), but NavMesh_new calls it too
    // (NavTriangle::HasMinAngles): a shared math function, defined in EngineMath.cpp.
    static float Angle(const Vector3* pA, const Vector3* pB); // 0x545450
    // sub_54A680 (out in eax, pA in edx, pB in ecx): the cross product pA x pB.
    static Vector3* Cross(Vector3* pOut, const Vector3* pA, const Vector3* pB); // 0x54A680
    // sub_997330 (out in eax, vector in edx, matrix in ecx): the point transformed by the 4x4 row
    // matrix (rotation rows 0 .. 2, translation row 3; no division by w); returns pOut.
    // 0x997330
    static Vector3* TransformCoord(Vector3* pOut, const Vector3* pVec, const Matrix44* pMatrix);
    // sro_client 0x45E030 (thiscall on the matrix, retn 8): the direction transformed by the upper
    // 3x3 of the row matrix (no translation, D3DXVec3TransformNormal); returns pOut.
    static Vector3* TransformNormal(Vector3* pOut, const Vector3* pVec, const Matrix44* pMatrix);
    // sro_client 0x4FA840 (thiscall, retn 4): the vector divided by its length into pOut (no zero
    // check: a zero vector gives NaNs); returns pOut.
    Vector3* Normalized(Vector3* pOut) const;
    // sub_9BF8B0 (__fastcall; the copy in the binary lies in the RTNavCellTri.cpp range): the
    // three components are equal.
    static BOOL IsEqual(const Vector3* pA, const Vector3* pB);              // 0x9BF8B0
};

C_ASSERT(sizeof(Vector3) == 0x0C);

// A 3D vector of ints (0x0C): Vector3::ToInt writes it (the mover grid code).
struct Vector3i
{
    int     x;              // +0
    int     y;              // +4
    int     z;              // +8
};

C_ASSERT(sizeof(Vector3i) == 0x0C);

// A 4D vector (0x10; RTTI .?AVVector4@@ as a template argument of the client's effect parameters,
// SEEConvertParameter<Vector4,Matrix>). Added for sro_client; the servers do not use it.
class Vector4
{
public:
    float   x;              // +0
    float   y;              // +4
    float   z;              // +8
    float   w;              // +C

    // sro_client 0xCA9D60 (thiscall): scales the vector to length 1 (all four components); a length
    // not above 0 makes it 0 / 0 / 0 / 0.
    void Normalize();
};
C_ASSERT(sizeof(Vector4) == 0x10);

// A 4x4 matrix (0x40), D3D convention: row-major, rows 0 .. 2 the rotation, row 3 the
// translation; a point is a row vector multiplied from the left (the client's D3DXMATRIX).
struct Matrix44
{
    union
    {
        struct
        {
            float   _11, _12, _13, _14;
            float   _21, _22, _23, _24;
            float   _31, _32, _33, _34;
            float   _41, _42, _43, _44;
        };
        float   m[4][4];
    };
};

C_ASSERT(sizeof(Matrix44) == 0x40);

// A plane (0x10): a * x + b * y + c * z + d = 0 (a, b, c the normal).
struct Plane
{
    float   a;              // +0
    float   b;              // +4
    float   c;              // +8
    float   d;              // +C

    // sub_537E10 (plane in ebx; p1 in edi, p2 in ecx, p3 in eax): the normalized normal of
    // (p3 - p1) x (p2 - p1) and the distance of p1. The copy in the binary is linked in the
    // SR_GameServer code (MsgBlockTerrain); CRTNavCellTri::GetPlane calls it too.
    static void FromPoints(Plane* pPlane, const Vector3* p1, const Vector3* p2,
                           const Vector3* p3);                                // 0x537E10
};

C_ASSERT(sizeof(Plane) == 0x10);

// A point / a segment of the X-Z plane of the navigation mesh (the 2D edge an edge of the mesh
// caches, sub_9C00C0: x / z of its two corners).
struct Point2D
{
    // sub_9B2B10 (__fastcall; the out-of-line copy lies in the MapLoader.obj range, chunk 61):
    // both coordinates equal.
    BOOL operator==(const Point2D& other) const
    {
        return x == other.x && z == other.z;
    }

    float   x;              // +0
    float   z;              // +4
};

C_ASSERT(sizeof(Point2D) == 0x08);

struct Line2D
{
    Point2D p0;             // +0
    Point2D p1;             // +8
};

C_ASSERT(sizeof(Line2D) == 0x10);

// A triangle of a navigation mesh (0x40; sub_9BF8F0 reads floats 0 .. 8 the corners, 9 .. 11 the
// normal, 12 .. 15 the plane).
struct NavTriangle
{
    Vector3 v[3];           // +00 the corners
    Vector3 normal;         // +24
    Plane   plane;          // +30

    // Former free functions (R4b2, NavTriangle placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own. The static ones
    // take no NavTriangle.
    // sub_9B6770 (pA in eax, pB in edx, pC in ecx): every angle of the triangle in the X / Z plane is
    // at least 30 degrees (Vector3::Angle of the edge vectors; three unused calls come first).
    static BOOL HasMinAngles(const Vector3* pA, const Vector3* pB, const Vector3* pC); // 0x9B6770
    // sub_9BF8F0 (out in eax, pEnd in edx, pStart in ecx, triangle in edi): the segment crosses the
    // triangle; pOut gets the crossing with the plane. Only al is the result (ah holds FPU status
    // bits).
    // 0x9BF8F0
    bool IntersectSegment(Vector3* pOut, const Vector3* pEnd, const Vector3* pStart) const;
    // rewrite helper
    float EdgeSide(const Vector3* pFrom, const Vector3* pTo, const Vector3* pPoint) const;
    // sub_9BF7D0 (triangle in edi; RTNavCellTri.cpp range): the normal (v[2] - v[0]) x (v[1] -
    // v[0]), normalized (Vector3::Normalize), and the plane through v[0].
    void ComputePlane();                                    // 0x9BF7D0
    // sub_9BF780 (pC in eax, pA in edx, pB in ecx, triangle pushed): the corners pA, pB, pC,
    // then ComputePlane.
    void SetCorners(const Vector3* pA, const Vector3* pB, const Vector3* pC); // 0x9BF780
    // sub_9C0620 (__fastcall triangle, position; RTNavCellTri.cpp range): the y of the position
    // on the plane (0 for b == 0), then the position lies inside the triangle: on the inner
    // side of each edge (normal x edge, a NaN passes).
    bool ProjectContains(Vector3* pPos) const;                              // 0x9C0620
};

C_ASSERT(sizeof(NavTriangle) == 0x40);

// SR_GameServer stores single-precision angles widened to double for arithmetic.
namespace EngineAngle
{
    const double Pi = 3.141592654f;                     // 0xB45C20
    const double TwoPi = 2.0 * Pi;                      // 0xB45C18
    const double HalfPi = Pi / 2.0;
    const double QuarterPi = Pi / 4.0;                  // 0xB460E0
    const float PiOver6 = static_cast<float>(Pi / 6.0);
    const float PiOver12 = static_cast<float>(Pi / 12.0);

    const double RadiansPerDegree = static_cast<float>(Pi / 180.0);  // 0xB45E00
    // 180 / Pi rounds one float step below the factor in the executable.
    const double DegreesPerRadian = 57.29578f;          // 0xB45C38
}

// The direction of an object (0x02): 0 .. 0xFFFF for 0 .. 2 pi.
typedef WORD ObjAngle;

C_ASSERT(sizeof(ObjAngle) == 0x02);

// ---------------------------------------------------------------------------------------------
// Vector helpers
//
// Vector3::Length / Normalize / Cross / ToInt are defined in EngineMath.cpp (in the binary they
// are linked in SR_GameServer: AgentMsg.cpp, GObjRelationMgr.cpp, AIFactoryObj.cpp,
// GObjIDAllocator_2.cpp), the region ID helpers in NavMesh_new\RegionID.cpp.

// sub_99EAD0 (out in edi, matrix in esi): the inverse of an affine 4x4 row matrix (column 3 must
// be 0 / 0 / 0 / 1 within 0.001, else pOut stays the identity; the determinant is not checked);
// returns pOut.
Matrix44* Matrix44_InverseAffine(Matrix44* pOut, const Matrix44* pMatrix);
// sub_99ED10 (out in esi, retn 4): the rotation about Y by fAngle radians; returns pOut (the
// result of the memset).
Matrix44* Matrix44_RotationY(Matrix44* pOut, float fAngle);
// sub_9BFB30 (plane in eax, pEnd in edx, pStart in ecx, out in esi): the point where the segment
// crosses the plane; 0 when both ends are on the same side (or one is on it).
int Plane_IntersectSegment(const Plane* pPlane, const Vector3* pEnd, const Vector3* pStart,
                           Vector3* pOut);
// sub_9BFCC0 (pA in eax, pOut in edx, pB in ecx): the crossing of the two lines; pOut (when
// given) gets the point on pB. 0 for collinear lines, 5 for parallel ones, else by the
// parameters (t on pB, s on pA, both in 0 .. 1): 2 both inside, 3 only s, 4 only t, 1 none.
int Line2D_Intersect(const Line2D* pA, Point2D* pOut, const Line2D* pB);

// ---------------------------------------------------------------------------------------------
// Region coordinates. A region ID keeps the X index in the low byte and the Z index in the high
// byte; bit 15 marks a dungeon region, whose positions are not split into 1920-unit cells.

// 1e38 (0xB45C44): the offset between a field and a dungeon region.
const float REGION_FAR_DISTANCE = 9.9999997e37f;
// 1920.0 (0xB45AD0): the edge of a field region.
const double REGION_SIZE = 1920.0;

