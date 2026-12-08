#pragma once

#include <windows.h>

struct Vector3;    // EngineCommon/EngineMath.h
struct NavPlace;   // NavMesh_new/RegionID.h

// The free navigation helpers of the client (0x9EC850 .. 0x9ED850, __cdecl; names ours). The region
// distances bring the second place into the region of the first one (the world's region offset,
// SWorld::GetRegionOffset) before they subtract.

// 0x9C4060 (index AngleMinusHalfPiNormalized): fRadians - PI/2, wrapped into [0, 2*PI) from below (the
// heading of the packets counts from the other axis).
float AngleMinusHalfPiNormalized(float fRadians);
// 0x9EC850: the X-Z direction of a heading: (sin, 0, -cos).
void  AngleToDirectionXZ(float fAngle, Vector3* pOutDir);
// 0x9EC9A0: a random value in [nMin, nMax) (nMin when the range is empty).
int   RandomInRange(int nMin, int nMax);
// 0x9ECC70: the X-Z distance from pFrom to pTo; pOutDelta (optional) gets the X-Z delta (y = 0).
float ComputeRegionDistanceXZ(const NavPlace* pFrom, const NavPlace* pTo, Vector3* pOutDelta);
// 0x9ECDB0: the 3D distance from pFrom to pTo; pOutDelta optional.
float ComputeRegionDistance3D(const NavPlace* pFrom, const NavPlace* pTo, Vector3* pOutDelta);
// 0x9ECF10: the 3D delta from pFrom to pTo into *pOutDelta (nothing when NULL).
void  ComputeWorldPositionDelta(const NavPlace* pFrom, const NavPlace* pTo, Vector3* pOutDelta);
// 0x9ED130: the heading of a direction (acos(-z / length), mirrored for x < 0); *pfHeading is left
// alone for a (near) zero vector.
void  HeadingFromVector(const Vector3* pDir, float* pfHeading);
// 0x9ED1E0: the squared 3D distance from (region A, position A) to (region B, position B);
// pOutDelta (optional) gets the delta.
float ComputeRegionDistanceSquared(const WORD* pRegionA, const float* pPosA,
                                   const WORD* pRegionB, const float* pPosB, Vector3* pOutDelta);
// 0x9ED390: walk *pPlace towards pTarget in X-Z steps of fStep through the region manager's move
// check, until the target is passed, a step leaves the mesh or a step is blocked.
void  MoveTowardPositionStepwise(NavPlace* pPlace, const NavPlace* pTarget, float fStep);
// 0x9ED6E0: one 3D step of fStep from *pPlace towards pTarget (normalised by the region manager);
// pTarget itself (FALSE) when it is not farther away than fStep.
BOOL  MoveTowardPosition(NavPlace* pPlace, const NavPlace* pTarget, float fStep);
// 0x9ED850: the same in the X-Z plane.
BOOL  MoveTowardPositionHorizontal(NavPlace* pPlace, const NavPlace* pTarget, float fStep);
