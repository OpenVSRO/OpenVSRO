#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString / LVector
#include "AnimationTrack.h"

class CJArchiveFm;

// Animation (RTTI .?AVAnimation@@, vftable 0x00E0C1B8, 2 slots). Root class, size 0x4C. Source:
// objengine (the .ban animation body). Embedded in CPrimAnimation at +0x38: the animation's name, three
// header values, one keyframe track per bone and the keyframe times. Constructor 0xC00D90,
// destructor 0xC01550 (not virtual: CPrimAnimation destroys it in place).
class Animation
{
public:
    // 0xC00D90: empty name / tracks / key times, +0x20 and +0x24 zero, +0x28 one.
    Animation();
    // 0xC01550: erase the tracks, free the key times, then the members' own teardown.
    ~Animation();

    // vtable slot 0 (0xC014E0): erase every track (capacity kept).
    virtual void ClearTracks();
    // vtable slot 1 (0xC00E20): the track count.
    virtual int GetTrackCount() const;

    // 0xC01CA0 (original __cdecl(archive, animation), returns the archive): the name, the three header
    // values, the keyframe count and times, then the track count and each track.
    void ReadFromArchive(CJArchiveFm& ar);

public:
    // vptr occupies +0x00.
    LString                         m_strName;          // +0x04 the animation name (its palette data set key)
    DWORD                           m_dwDuration;       // +0x20 ctor 0; the animation length in ms (.ban header value 1)
    DWORD                           m_dwHeader24;       // +0x24 ctor 0; .ban header value 2
    DWORD                           m_dwHeader28;       // +0x28 ctor 1; .ban header value 3
    LVector<AnimationTrack>::Type   m_tracks;           // +0x2C one track per bone
    LVector<DWORD>::Type            m_vecKeyTimes;      // +0x3C the time (ms) of each keyframe; CPrimAnimation::Load
                                                        //       maps each time to its keyframe index
};
C_ASSERT(offsetof(Animation, m_strName) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(Animation, m_dwDuration) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(Animation, m_dwHeader28) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(Animation, m_tracks) == (sizeof(void*) == 8 ? 56 : 0x2C));
C_ASSERT(offsetof(Animation, m_vecKeyTimes) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(sizeof(Animation) == (sizeof(void*) == 8 ? 104 : 0x4C));
