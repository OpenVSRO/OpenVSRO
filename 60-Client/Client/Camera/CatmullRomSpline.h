#pragma once

// The spline helpers of the key tracks (SCameraVecTrack / SCameraScalarTrack) and of SSplinePath: free
// cdecl leaf float math (CatmullRomSpline.cpp), stored in each track's / path's function pointer.

// 0x4E0920: vec3 Catmull-Rom sampler (D3DXVec3CatmullRom): out = spline(p0, p1, p2, p3) at t in [0, 1]
// (x, y, z only); the first argument (the track) is unused. Returns pOut.
float* CatmullRomVec3(void* pTrack, float t, float* pOut,
                      float* p0, float* p1, float* p2, float* p3);
// 0x4DF7D0: the scalar Catmull-Rom sampler, same shape into a single float.
float* CatmullRomScalar(void* pTrack, float t, float* pOut,
                        float* p0, float* p1, float* p2, float* p3);
// 0x4DEEE0: angle pre-processor: unwraps the 4 control-point angles in place (p1 against p0, p2 against
// p1, p3 against p2) so interpolation takes the short arc.
void   UnwrapAngleSequence4(float* p0, float* p1, float* p2, float* p3);

typedef float* (*PFN_CamKeyInterp)(void* pTrack, float t, float* pOut,
                                   float* p0, float* p1, float* p2, float* p3);
typedef void   (*PFN_CamKeyPrepare)(float* p0, float* p1, float* p2, float* p3);
