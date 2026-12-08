#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SAnimSampleCursor: the 16-byte sampling cursor of a CPrimAnimation (a stack object of every sampler:
// the EasyFx animation samplers 0xCB1790 / 0xCB7330, CAniMixer 0xC54200 / 0xC555D0). The caller sets
// the time; CPrimAnimation::FindKeyframeSpan fills the two bracketing keyframe indices and the blend
// factor; CPrimAnimation::SampleTrackKeyframe reads them. No RTTI (plain aggregate; name ours).
struct SAnimSampleCursor
{
    DWORD dwTime;     // +0x00 the sample time (ms), set by the caller
    DWORD nKey0;      // +0x04 index of the keyframe at or before dwTime
    DWORD nKey1;      // +0x08 index of the keyframe after dwTime (== nKey0 when nothing to blend)
    float fBlend;     // +0x0C 0..1 position of dwTime between the two keyframes
};
C_ASSERT(offsetof(SAnimSampleCursor, nKey0)  == 0x04);
C_ASSERT(offsetof(SAnimSampleCursor, fBlend) == 0x0C);
C_ASSERT(sizeof(SAnimSampleCursor) == 0x10);
