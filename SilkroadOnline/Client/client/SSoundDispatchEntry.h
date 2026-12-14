#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LWString

class CIGIDObject;
// Left incomplete here on purpose (see CSoundCache.h): the original's member-function pointer in this
// table has the general 16-byte representation.
class CGEffSoundBody;

// SSoundDispatchEntry: one entry of the event-sound dispatch table (CGEffSoundBody::s_dispatchTable,
// 0x00EC6660, 52 entries of 0x20 bytes; the handlers are filled in by the dynamic initializer 0xD779E0).
// No RTTI; name ours. CGEffSoundBody's constructor maps every name to its entry
// (m_dispatchEntries); PlayDispatchedSound / PlayNamedDispatchedSound look the event name up and call
// the handler, which builds the cue key and plays it.
struct SSoundDispatchEntry
{
    // A handler: the event name, the object the sound belongs to, a parameter (an effect id, an item
    // type id, an equipment category, ... depending on the event). The play result.
    typedef int (CGEffSoundBody::*PFN_PLAY)(const LWString& strName, CIGIDObject* pObject, int nParam);

    const wchar_t*  pszName;        // +0x00 L"snd_walk1", ...
    int             nId;            // +0x04 the index in the table (41 / 42 / 43 out of order)
    PFN_PLAY        pfnPlay;        // +0x08
    int             nKind;          // +0x18 1, 2, 4 or 5 (no reader found)
    DWORD           dwReserved1C;   // +0x1C
};
C_ASSERT(sizeof(SSoundDispatchEntry::PFN_PLAY) == (sizeof(void*) == 8 ? 24 : 16));
C_ASSERT(offsetof(SSoundDispatchEntry, pfnPlay) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(SSoundDispatchEntry, nKind) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(sizeof(SSoundDispatchEntry) == (sizeof(void*) == 8 ? 48 : 0x20));
