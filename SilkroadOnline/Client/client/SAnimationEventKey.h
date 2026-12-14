#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm: WriteValue / ReadValue

// SAnimationEventKey (0x30, no RTTI; name ours): the record an animation event of kind 2 hands to the
// state handlers as its nExtra argument (CICharactor::OnAnimationEvent -> SStateHandler::pfnAnimEvent).
// The footstep handler of the moving state (0xA5A3F0) reads nFoot only; the leave handler of that
// state (0xA5A6B0) builds one on the stack for each foot. The other fields are not read by any ported
// function.
struct SAnimationEventKey
{
    // 0xBBE700: the five words zeroed, the string empty.
    SAnimationEventKey()
        : dw00(0), dw04(0), dw08(0), nFoot(0), dw10(0)
    {
    }

    DWORD   dw00;      // +0x00
    DWORD   dw04;      // +0x04
    DWORD   dw08;      // +0x08
    int     nFoot;     // +0x0C 0 the left foot, otherwise the right one
    DWORD   dw10;      // +0x10
    LString strName;   // +0x14
};
C_ASSERT(offsetof(SAnimationEventKey, nFoot)   == 0x0C);
C_ASSERT(offsetof(SAnimationEventKey, strName) == (sizeof(void*) == 8 ? 24 : 0x14));
C_ASSERT(sizeof(SAnimationEventKey) == (sizeof(void*) == 8 ? 56 : 0x30));

// 0xBBE100: the event as stored in a resource object's animation groups (the four leading words).
inline CJArchiveFm& WriteAnimationEventKey(CJArchiveFm& ar, const SAnimationEventKey& key)
{
    ar.WriteValue(key.dw00);
    ar.WriteValue(key.dw04);
    ar.WriteValue(key.dw08);
    ar.WriteValue(key.nFoot);
    return ar;
}

// 0xBBE190: the four leading words back.
inline CJArchiveFm& ReadAnimationEventKey(CJArchiveFm& ar, SAnimationEventKey& key)
{
    return ar.ReadValue(key.dw00).ReadValue(key.dw04).ReadValue(key.dw08).ReadValue(key.nFoot);
}
