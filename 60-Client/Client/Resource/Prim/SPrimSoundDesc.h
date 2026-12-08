#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include <string.h>   // memset

class CJArchiveFm;

// SPrimSoundDesc: the 0x30-byte description a sound primitive is created from (IPrimSound slot 1
// OnCreateFromArchive copies it into CPrimSound +0x44). No RTTI; name ours. Built on the stack by the
// sound body (LoadCachedSound / CreateLoadedSound / SelectEnvironmentSoundSet), which then overrides
// the flags and the buffer count. CPrimSound keeps its copy at +0x44 (m_desc). Field names ours.
struct SPrimSoundDesc
{
    // 0xBBDD10 (index Constructor; its empty base constructor 0xBC49B0 only returns this): 3D sound
    // flags 0xC0, 3 buffers, distances 10 / 100, the default 3D algorithm (GUID_NULL, the .rdata
    // block 0xE12930).
    SPrimSoundDesc()
    {
        fMinDistance = 10.0f;
        lVolume = 0;
        fReserved14 = 0.0f;
        fMaxDistance = 100.0f;
        dwFlags = 0xC0;
        dwBufferCount = 3;
        memset(&guid3DAlgorithm, 0, sizeof(guid3DAlgorithm));   // GUID_NULL
        dwMode = 0;
        dwReserved2C = 0;
    }

    // 0xBBE470 (cdecl; the archive then the description): write the fields +0x00 .. +0x28 (the flags, the
    // buffer count, the volume, both distances, +0x14, the 16 GUID bytes and the mode); +0x2C is not saved.
    void Write(CJArchiveFm* pArchive) const;
    // 0xBBE240 (cdecl): read the same fields back in the same order.
    void Read(CJArchiveFm* pArchive);

    DWORD   dwFlags;            // +0x00 0x10: 3D, 0x40 / 0x80: per-buffer volume / frequency control
    DWORD   dwBufferCount;      // +0x04 copies of the buffer (one per channel that can play at once)
    LONG    lVolume;            // +0x08 the attenuation last applied (CPrimSound::SetAttenuation; 0.0f in the
                                //       original constructor, the same bits)
    float   fMinDistance;       // +0x0C 10.0 (DS3DBUFFER::flMinDistance)
    float   fMaxDistance;       // +0x10 100.0 (DS3DBUFFER::flMaxDistance)
    float   fReserved14;        // +0x14
    GUID    guid3DAlgorithm;    // +0x18 GUID_NULL (DS3DALG_DEFAULT; DSBUFFERDESC::guid3DAlgorithm)
    DWORD   dwMode;             // +0x28 DS3DBUFFER::dwMode (DS3DMODE_NORMAL)
    DWORD   dwReserved2C;       // +0x2C
};
C_ASSERT(offsetof(SPrimSoundDesc, guid3DAlgorithm) == 0x18);
C_ASSERT(sizeof(SPrimSoundDesc)                    == 0x30);
