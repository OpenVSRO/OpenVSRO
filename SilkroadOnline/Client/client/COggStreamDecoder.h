#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include <mmsystem.h>       // WAVEFORMATEX, LPWAVEFORMATEX (dsound.h; WIN32_LEAN_AND_MEAN drops it)
#include <dsound.h>               // IDirectSound8, IDirectSoundBuffer, DSBUFFERDESC
#include <vorbis/vorbisfile.h>    // ov_callbacks

class CJArchiveFm;
struct SOggStream;

// COggStreamDecoder: the DirectSound + Ogg Vorbis half of the streaming music player
// (CStreamingMusicPlayer::m_pDecoder, operator new(0x14) by InitializeDevice 0xBB66E0). No RTTI; name
// ours. It owns the DirectSound object's cooperative level (and the COM apartment), opens a music
// file of the pack through vorbisfile with callbacks that read the player's CJArchiveFm, creates the
// streaming buffer and decodes PCM into locked buffer regions.
class COggStreamDecoder
{
public:
    // 0xBB77F0: Initialize, then the four vorbisfile callbacks.
    COggStreamDecoder(HWND hWnd, IDirectSound8* pDirectSound);
    // 0xBB7470 (a jump to Uninitialize 0xBB7200).
    ~COggStreamDecoder();

    // 0xBB71C0: CoInitialize, keep pDirectSound and give hWnd the priority cooperative level. 0, or
    // -3 when SetCooperativeLevel fails.
    int Initialize(HWND hWnd, IDirectSound8* pDirectSound);
    // 0xBB7200: drop the DirectSound object and CoUninitialize. -2 when there is none.
    int Uninitialize();

    // 0xBB75C0: clear *pStream and open the file of pArchive in it. A file that does not start with
    // "OggS" is left closed (0 returned, bIsOgg 0); an Ogg file gets its vorbisfile handle, the PCM
    // format (16 bits) and the buffer description (track length in dwBufferBytes). 0, or -26 (fewer
    // than 4 bytes), -27 (ov_open_callbacks failed), -28 (no vorbis_info).
    int Open(CJArchiveFm* pArchive, SOggStream* pStream);
    // 0xBB7440: ov_clear of the stream. -2 without a DirectSound object.
    int CloseStream(SOggStream* pStream);
    // 0xBB7220: IDirectSound8::CreateSoundBuffer. 0, or -10.
    int CreateSoundBuffer(IDirectSoundBuffer** ppBuffer, const DSBUFFERDESC* pDesc);
    // 0xBB7280: lock dwLockBytes at dwOffset (restoring a lost buffer once), decode PCM into the
    // locked regions 512 bytes at a time, write the decoded byte count to *pdwDecoded, fill up to
    // dwFillBytes with silence and unlock. 0, or -2 (no DirectSound), -33 (no buffer), -12 (still
    // lost), -13 (Unlock failed).
    int DecodeIntoLockedBuffer(IDirectSoundBuffer* pBuffer, SOggStream* pStream, DWORD dwOffset,
                               DWORD dwLockBytes, DWORD dwFillBytes, DWORD dwLockFlags,
                               DWORD* pdwDecoded);
    // 0xBB74F0: DecodeIntoLockedBuffer with the positions and sizes given in sample frames.
    int FillSoundBufferFrames(IDirectSoundBuffer* pBuffer, SOggStream* pStream, DWORD dwStartFrame,
                              DWORD dwLockFrames, DWORD dwFillFrames, DWORD dwLockFlags,
                              DWORD* pdwDecoded);

    // 0xBB7480 (stdcall): the first 4 bytes of the file of pArchive into *pdwSignature (0 first).
    // -25 when the file is shorter.
    static int __stdcall ReadSignature(CJArchiveFm* pArchive, DWORD* pdwSignature);

    // The vorbisfile callbacks (cdecl, datasource = the player's CJArchiveFm).
    // 0xBB74D0: CJArchiveFm::Read of size * nmemb bytes; returns the bytes read.
    static size_t ReadCallback(void* pBuffer, size_t nSize, size_t nCount, void* pDataSource);
    // 0xBB7530: flush, then the file manager's Seek (low 32 bits of the offset). Always 0.
    static int SeekCallback(void* pDataSource, ogg_int64_t nOffset, int nWhence);
    // 0xBB7560: flush and close the file (when open); the handle becomes invalid. Always 0.
    static int CloseCallback(void* pDataSource);
    // 0xBB7590: flush, then the file position (Seek 0 from the current position).
    static long TellCallback(void* pDataSource);

public:
    IDirectSound8*  m_pDirectSound;     // +0x00 the audio device's DirectSound object
    ov_callbacks    m_callbacks;        // +0x04 read / seek / close / tell

private:
    COggStreamDecoder(const COggStreamDecoder&);              // not defined
    COggStreamDecoder& operator=(const COggStreamDecoder&);   // not defined
};
C_ASSERT(offsetof(COggStreamDecoder, m_callbacks) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(COggStreamDecoder) == (sizeof(void*) == 8 ? 40 : 0x14));
