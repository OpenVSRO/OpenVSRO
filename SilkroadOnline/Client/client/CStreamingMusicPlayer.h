#pragma once

#include <windows.h>
#include <stddef.h>                      // offsetof
#include <mmsystem.h>       // WAVEFORMATEX, LPWAVEFORMATEX (dsound.h; WIN32_LEAN_AND_MEAN drops it)
#include <dsound.h>                      // IDirectSound8, IDirectSoundBuffer, IDirectSoundNotify
#include "BSLib/PoolStl.h"               // LString
#include <string>
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (the open music file)
#include "SOggStream.h"

class IFileManager;
class COggStreamDecoder;

// CStreamingMusicPlayer: the background music player (the only instance g_pStreamingMusicPlayer,
// 0x011114A8, built by CreateGlobalAudioStream at start-up: operator new(0x141C)). No RTTI; name ours
// (index owner '?', "the sub_BB6xxx DirectSound streaming class"). A worker thread streams an Ogg
// Vorbis file of Music.pk2 through a one-second looping DirectSound buffer: the buffer is split in four
// quarters with position notifications, and each time the play cursor enters a quarter the quarter
// before it is refilled with decoded PCM. The game thread only queues requests: a file name (with a
// generation number) and a state, under two critical sections; the thread acts on them.
//
// States (m_nState): 0 idle, 1 open the pending file and play it, 2 playing, 3 fade out (then 1),
// 4 stop, 5 quit the thread, 6 the thread has quit.
class CStreamingMusicPlayer
{
public:
    enum EState
    {
        STATE_IDLE     = 0,
        STATE_OPEN     = 1,
        STATE_PLAYING  = 2,
        STATE_FADE_OUT = 3,
        STATE_STOP     = 4,
        STATE_QUIT     = 5,
        STATE_EXITED   = 6
    };
    enum { NOTIFY_COUNT = 4 };   // quarters of the streaming buffer
    // The finish callback (PostMusicFinishedMessage 0xA63680): the generation of the finished request.
    typedef void (__cdecl* PFN_FINISHED)(LONG lGeneration);

    // 0xBB70B0: the critical sections, an empty pending name, a closed archive on pFileManager, fade 1.0,
    // then InitializeDevice and StartWorker.
    CStreamingMusicPlayer(HWND hWnd, IDirectSound8* pDirectSound, IFileManager* pFileManager,
                          DWORD dwBufferFrames, PFN_FINISHED pfnFinished);
    // 0xBB6AC0: stop the thread, release the playback and the decoder.
    ~CStreamingMusicPlayer();

    // 0xBB66E0: a new decoder for pDirectSound / hWnd, the buffer size and the finish callback. 0, or -2
    // when the decoder has no DirectSound object.
    int InitializeDevice(PFN_FINISHED pfnFinished, DWORD dwBufferFrames, HWND hWnd, IDirectSound8* pDirectSound);
    // 0xBB66B0: delete the decoder.
    void DestroyDecoder();

    // 0xBB7040: (re)start the worker thread (time-critical priority) and its notification event. TRUE
    // when the thread was created.
    BOOL StartWorker();
    // 0xBB68D0: ask the thread to quit (state 5), spin until it reports 6 (500 polls, then
    // TerminateThread), close the thread and the event.
    void StopWorker();
    // 0xBB6EB0: the worker thread (CreateThread, the player is the parameter).
    static DWORD WINAPI PlaybackThread(LPVOID pParameter);

    // 0xBB6480 (index GetValueLocked): the state, read under the state lock.
    DWORD GetState();
    // 0xBB67B0: set the state under the state lock and wake the thread.
    BOOL SetState(DWORD dwState);
    // 0xBB6970: SetState unless the thread is quitting or has quit.
    void RequestStateUnlessStopping(DWORD dwState);
    // 0xBB66A0: a state other than idle.
    BOOL IsPlaying();
    // 0xBB64E0: wake the thread.
    BOOL SignalWorker();

    // 0xBB67E0: the requested volume (DirectSound attenuation), then wake the thread.
    BOOL SetVolume(LONG lVolume);
    // 0xBB64C0: the requested volume (atomic read).
    LONG GetVolume();
    // 0xBB64A0: the generation of the last request (atomic read).
    LONG GetRequestGeneration();
    // 0xBB6C40: queue pszName (NULL: an empty name) as the next file; a new generation, returned.
    LONG SetPendingName(const char* pszName);
    // 0xBB6BA0: a copy of the queued name, and its generation into *plGeneration.
    std::string TakePendingName(LONG* plGeneration);

    // 0xBB6DC0 (worker): act on the state under the state lock. *pbQuit 1 when the thread must end;
    // TRUE while a track plays (the caller then refills the buffer).
    BOOL ProcessPlaybackState(BOOL* pbQuit, int* pnEndQuarter, LONG* plAppliedVolume, LONG* plGeneration);
    // 0xBB6CB0 (worker): open the queued file in the archive, prime the buffer, apply the volume and
    // start looping. TRUE when the file was opened.
    BOOL OpenPendingPlayback(LONG* plGeneration, LONG* plAppliedVolume);
    // 0xBB69A0 (worker): open the decoder on pArchive, create the streaming buffer, decode its first
    // second and install the quarter notifications. 4 on success, 0 for a non-Ogg file, else the
    // decoder's error.
    int OpenDecoderAndPrimeBuffer(CJArchiveFm* pArchive);
    // 0xBB6800: query IDirectSoundNotify and set the four quarter-end notifications on the event.
    HRESULT InstallQuarterBufferNotifications();
    // 0xBB64F0: rewind and play the buffer looping. 0, or -2 without DirectSound.
    int StartLoopingPlayback();
    // 0xBB65D0: pan 0 and volume lVolume on the buffer. 0, or -2 (no DirectSound), -22 (lVolume not 0
    // and not in -3000..-1), -19 (no buffer / SetVolume failed).
    int ApplyVolume(LONG lVolume);
    // 0xBB6640 (worker, state 3): lower the fade level by 0.1 and apply it to the requested volume.
    // FALSE (level back at 1.0) when the fade is over.
    BOOL FadeVolumeStep();
    // 0xBB6A90 (worker): the track ended: reset, back to idle, report lGeneration to the finish callback.
    void FinishPlayback(LONG lGeneration);
    // 0xBB6580: stop the buffer, close the stream, release the notify interface and the buffer.
    int ResetPlayback();
    // 0xBB6460: clear the stream position counters.
    int ResetStreamingCounters();
    // 0xBB6530: release the notify interface.
    void ReleaseNotifyInterface();
    // 0xBB6560: release the streaming buffer.
    void ReleaseSoundBuffer();

public:
    IDirectSoundBuffer*     m_pBuffer;              // +0x0000 the streaming buffer
    DWORD                   m_dwBufferFrames;       // +0x0004 buffer size in sample frames (44100)
    DWORD                   m_dwTotalFrames;        // +0x0008 track length in sample frames
    DWORD                   m_dwCounter0C;          // +0x000C stream position counters: cleared by
    DWORD                   m_dwCounter10;          // +0x0010 ResetStreamingCounters and
    DWORD                   m_dwCounter14;          // +0x0014 OpenDecoderAndPrimeBuffer, never read
    DWORD                   m_dwCounter18;          // +0x0018
    DWORD                   m_dwTotalFrames1C;      // +0x001C a second copy of m_dwTotalFrames (no reader)
    DWORD                   m_dwReserved20;         // +0x0020 untouched
    DWORD                   m_dwCounter24;          // +0x0024
    float                   m_fFadeLevel;           // +0x0028 1.0, lowered by FadeVolumeStep
    volatile LONG           m_lVolume;              // +0x002C requested volume (interlocked)
    HANDLE                  m_hThread;              // +0x0030 the worker thread
    CRITICAL_SECTION        m_csState;              // +0x0034
    DWORD                   m_nState;               // +0x004C EState
    CRITICAL_SECTION        m_csName;               // +0x0050
    std::string             m_strPendingName;       // +0x0068 the file to open next (std::string: the locked
                                                    //         pool; the playback thread copies it, 0xBB6BA0)
    volatile LONG           m_lRequestGeneration;   // +0x0084 incremented by every SetPendingName
    int                     m_nNextQuarter;         // +0x0088 the quarter whose start triggers the next refill
    SOggStream              m_stream;               // +0x008C
    DWORD                   m_dwTotalBytes;         // +0x03A8 PCM bytes of the track
    DWORD                   m_dwDecodedBytes;       // +0x03AC PCM bytes decoded so far
    COggStreamDecoder*      m_pDecoder;             // +0x03B0
    CJArchiveFm             m_archive;              // +0x03B4 the open music file (the vorbisfile datasource)
    IFileManager*           m_pFileManager;         // +0x13DC Music.pk2
    HANDLE                  m_hNotifyEvent;         // +0x13E0 set by the notifications and by every request
    PFN_FINISHED            m_pfnFinished;          // +0x13E4
    DWORD                   m_dwQuarterBytes;       // +0x13E8 a quarter of the buffer in bytes
    DWORD                   m_dwReserved13EC;       // +0x13EC 0 (constructor), no other access
    DSBPOSITIONNOTIFY       m_notify[NOTIFY_COUNT]; // +0x13F0 the ends of the four quarters
    DWORD                   m_adwReserved1410[2];   // +0x1410 untouched
    IDirectSoundNotify*     m_pNotify;              // +0x1418

private:
    CStreamingMusicPlayer(const CStreamingMusicPlayer&);              // not defined
    CStreamingMusicPlayer& operator=(const CStreamingMusicPlayer&);   // not defined
};
C_ASSERT(offsetof(CStreamingMusicPlayer, m_fFadeLevel) == (sizeof(void*) == 8 ? 44 : 0x0028));
C_ASSERT(offsetof(CStreamingMusicPlayer, m_csState) == (sizeof(void*) == 8 ? 64 : 0x0034));
C_ASSERT(offsetof(CStreamingMusicPlayer, m_nState) == (sizeof(void*) == 8 ? 104 : 0x004C));
C_ASSERT(offsetof(CStreamingMusicPlayer, m_csName) == (sizeof(void*) == 8 ? 112 : 0x0050));
C_ASSERT(offsetof(CStreamingMusicPlayer, m_strPendingName)     == (sizeof(void*) == 8 ? 152 : 0x0068));
C_ASSERT(offsetof(CStreamingMusicPlayer, m_lRequestGeneration) == (sizeof(void*) == 8 ? 184 : 0x0084));
C_ASSERT(offsetof(CStreamingMusicPlayer, m_stream) == (sizeof(void*) == 8 ? 192 : 0x008C));
C_ASSERT(offsetof(CStreamingMusicPlayer, m_dwTotalBytes) == (sizeof(void*) == 8 ? 1116 : 0x03A8));
C_ASSERT(offsetof(CStreamingMusicPlayer, m_pDecoder) == (sizeof(void*) == 8 ? 1128 : 0x03B0));
C_ASSERT(offsetof(CStreamingMusicPlayer, m_archive) == (sizeof(void*) == 8 ? 1136 : 0x03B4));
C_ASSERT(offsetof(CStreamingMusicPlayer, m_pFileManager) == (sizeof(void*) == 8 ? 5296 : 0x13DC));
C_ASSERT(offsetof(CStreamingMusicPlayer, m_pfnFinished) == (sizeof(void*) == 8 ? 5312 : 0x13E4));
C_ASSERT(offsetof(CStreamingMusicPlayer, m_notify) == (sizeof(void*) == 8 ? 5328 : 0x13F0));
C_ASSERT(offsetof(CStreamingMusicPlayer, m_pNotify) == (sizeof(void*) == 8 ? 5400 : 0x1418));
C_ASSERT(sizeof(CStreamingMusicPlayer) == (sizeof(void*) == 8 ? 5408 : 0x141C));

// 0x011114A8
extern CStreamingMusicPlayer* g_pStreamingMusicPlayer;

// The global entry points (free functions of the original, cdecl).
// 0xBB6340: (re)create the player for hWnd on the audio device's DirectSound object and Music.pk2
// (1 second buffer, 44100 frames). FALSE (no player) when pDirectSound or pFileManager is NULL.
BOOL CreateGlobalAudioStream(HWND hWnd, IDirectSound8* pDirectSound, IFileManager* pFileManager,
                             CStreamingMusicPlayer::PFN_FINISHED pfnFinished);
// 0xBB6260: delete the player. FALSE when there is none.
BOOL DestroyGlobalAudioStream();
// 0xBB6290 (index LoadAndStartMusic): queue pszName and open it (fade the current track out first when
// one plays); the request's generation into *plGeneration. FALSE without a player.
BOOL PlayStreamingMusic(const char* pszName, LONG* plGeneration);
// 0xBB62E0 (tail of CGEffSoundBody::StopMusic): request the stop state. FALSE without a player.
BOOL StopStreamingMusic();
// 0xBB6300: the music volume (DirectSound attenuation). FALSE without a player.
BOOL SetStreamingMusicVolume(LONG lVolume);
// 0xBB6320: a track is playing (or being opened / faded).
BOOL IsStreamingMusicPlaying();
