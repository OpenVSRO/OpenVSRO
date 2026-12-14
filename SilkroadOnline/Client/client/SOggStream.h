#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include <mmsystem.h>             // WAVEFORMATEX
#include <dsound.h>               // DSBUFFERDESC
#include <vorbis/vorbisfile.h>    // OggVorbis_File (libvorbisfile, statically linked: sro_client 0xCC5080..)

// SOggStream: the decoder state of one Ogg Vorbis music file (CStreamingMusicPlayer +0x8C, 0x31A
// bytes, cleared with memset(0x31A) by every reset). No RTTI; name ours. COggStreamDecoder::Open
// (0xBB75C0) fills it: the vorbisfile handle, the PCM format the file decodes to (16-bit samples) and
// the DirectSound buffer description built from it. The client's layout puts the WAVEFORMATEX at
// +0x2E4 and the DSBUFFERDESC right behind it at the odd +0x2F6, so the struct is packed to 2.
#pragma pack(push, 2)
struct SOggStream
{
    DWORD           bIsOgg;             // +0x000 1: the file starts with "OggS" and was opened
    DWORD           dwTotalBytes;       // +0x004 PCM bytes of the whole track (nBlockAlign * ov_pcm_total)
    DWORD           dwReserved8;        // +0x008 set 0 by Open, no reader
    OggVorbis_File  vf;                 // +0x00C (0x2D0)
    vorbis_info*    pInfo;              // +0x2DC ov_info(-1)
    int             nCurrentSection;    // +0x2E0 the bitstream argument of ov_read
    WAVEFORMATEX    wfx;                // +0x2E4 PCM, 16 bits, the file's channels and rate
    DSBUFFERDESC    desc;               // +0x2F6 the streaming buffer (Open puts the track length in
                                        //        dwBufferBytes; the player replaces it with its own size)
};
#pragma pack(pop)
C_ASSERT(offsetof(SOggStream, vf)              == 0x00C);
C_ASSERT(offsetof(SOggStream, pInfo) == (sizeof(void*) == 8 ? 852 : 0x2DC));
C_ASSERT(offsetof(SOggStream, nCurrentSection) == (sizeof(void*) == 8 ? 860 : 0x2E0));
C_ASSERT(offsetof(SOggStream, wfx) == (sizeof(void*) == 8 ? 864 : 0x2E4));
C_ASSERT(offsetof(SOggStream, desc) == (sizeof(void*) == 8 ? 882 : 0x2F6));
C_ASSERT(sizeof(SOggStream) == (sizeof(void*) == 8 ? 922 : 0x31A));
