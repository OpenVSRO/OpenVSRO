#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString / LVector
#include "CRTSocket.h"       // STransform7 (a rotation quaternion + translation keyframe)

class CJArchiveFm;

// AnimationTrack: one bone track of an Animation (Animation::m_tracks, stride 44): the bone's name and
// its keyframes. No RTTI (a plain struct; name ours). Its copy / destroy are the library's (0xBFEBB0
// destroys a range: the keyframe vector, then the name).
struct AnimationTrack
{
    // 0xC00630 (original __cdecl(archive, track), returns the archive): the bone name, then a DWORD count
    // and that many 28-byte keyframes read raw.
    void ReadFromArchive(CJArchiveFm& ar);

    LString                      strBoneName;   // +0x00
    LVector<STransform7>::Type   vecKeys;       // +0x1C the keyframes (resize fill: identity rotation)
};
C_ASSERT(offsetof(AnimationTrack, vecKeys) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(sizeof(AnimationTrack) == (sizeof(void*) == 8 ? 56 : 44));
