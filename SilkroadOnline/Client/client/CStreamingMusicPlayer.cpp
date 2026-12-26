#include "CStreamingMusicPlayer.h"
#include "COggStreamDecoder.h"
#include "GFXFileManager/FileManager.h"  // IFileManager::OpenArchive
#include <string.h>                      // memset, strlen

CStreamingMusicPlayer* g_pStreamingMusicPlayer = NULL;   // 0x011114A8

// 0xBB70B0
CStreamingMusicPlayer::CStreamingMusicPlayer(HWND hWnd, IDirectSound8* pDirectSound, IFileManager* pFileManager,
                                             DWORD dwBufferFrames, PFN_FINISHED pfnFinished)
{
    InitializeCriticalSection(&m_csState);
    InitializeCriticalSection(&m_csName);
    m_fFadeLevel = 1.0f;
    m_nNextQuarter = -1;
    m_hThread = NULL;
    m_dwQuarterBytes = 0;
    m_dwReserved13EC = 0;
    m_hNotifyEvent = NULL;
    m_pNotify = NULL;
    m_pBuffer = NULL;
    m_lVolume = 0;
    m_pDecoder = NULL;
    m_pFileManager = pFileManager;
    SetState(STATE_IDLE);
    InitializeDevice(pfnFinished, dwBufferFrames, hWnd, pDirectSound);
    StartWorker();
    m_lRequestGeneration = 0;
}

// 0xBB6AC0 (the archive and the pending name are destroyed as members afterwards)
CStreamingMusicPlayer::~CStreamingMusicPlayer()
{
    StopWorker();
    ResetPlayback();
    DestroyDecoder();
    m_dwBufferFrames = 0;
    DeleteCriticalSection(&m_csName);
    DeleteCriticalSection(&m_csState);
}

// 0xBB66E0
int CStreamingMusicPlayer::InitializeDevice(PFN_FINISHED pfnFinished, DWORD dwBufferFrames, HWND hWnd,
                                            IDirectSound8* pDirectSound)
{
    m_pfnFinished = pfnFinished;
    DestroyDecoder();
    m_pDecoder = new COggStreamDecoder(hWnd, pDirectSound);
    if ( !m_pDecoder->m_pDirectSound )
        return -2;
    m_dwBufferFrames = dwBufferFrames;
    m_dwTotalBytes = 0;
    m_nNextQuarter = 1;
    memset(&m_stream, 0, sizeof(m_stream));
    return 0;
}

// 0xBB66B0
void CStreamingMusicPlayer::DestroyDecoder()
{
    if ( m_pDecoder )
    {
        delete m_pDecoder;
        m_pDecoder = NULL;
    }
}

// 0xBB7040
BOOL CStreamingMusicPlayer::StartWorker()
{
    StopWorker();
    m_hNotifyEvent = CreateEventA(NULL, FALSE, FALSE, NULL);
    DWORD dwThreadId = 0;
    m_hThread = CreateThread(NULL, 0, PlaybackThread, this, CREATE_SUSPENDED, &dwThreadId);
    if ( !m_hThread )
        return FALSE;
    SetThreadPriority(m_hThread, THREAD_PRIORITY_TIME_CRITICAL);
    ResumeThread(m_hThread);
    return TRUE;
}

// 0xBB68D0. The original polls the state 500 times without a pause (a few microseconds, less than the
// thread needs to wake up and release its DirectSound buffer) and then calls TerminateThread, which
// kills the thread inside DirectSound or the C runtime with their locks held: a lock of msvcrt.dll
// left so made the next thread to exit (a network thread stopped by ReleaseSubsystems) wait forever
// in its DLL_THREAD_DETACH, and the client hung on exit with a white window. The thread is waited for
// instead; it is terminated only if it has not finished after STOP_TIMEOUT_MS.
void CStreamingMusicPlayer::StopWorker()
{
    if ( m_hThread )
    {
        SetState(STATE_QUIT);
        if ( WaitForSingleObject(m_hThread, STOP_TIMEOUT_MS) == WAIT_TIMEOUT )
        {
            DWORD dwExitCode = 0;
            GetExitCodeThread(m_hThread, &dwExitCode);
            TerminateThread(m_hThread, dwExitCode);
        }
        CloseHandle(m_hThread);
        m_hThread = NULL;
    }
    if ( m_hNotifyEvent )
    {
        CloseHandle(m_hNotifyEvent);
        m_hNotifyEvent = NULL;
    }
}

// 0xBB6EB0. Each wake-up (a quarter notification or a request) runs the state machine; while a track
// plays, the quarter before the one the play cursor entered is refilled, until the whole track is
// decoded; when the cursor then reaches the quarter that holds the end, the track is finished.
DWORD WINAPI CStreamingMusicPlayer::PlaybackThread(LPVOID pParameter)
{
    CStreamingMusicPlayer* pPlayer = static_cast<CStreamingMusicPlayer*>(pParameter);
    DWORD dwDecodedNow = 0;
    LONG  lGeneration = 0;
    DWORD dwPlayCursor = 0;
    int   nEndQuarter = -1;
    LONG  lAppliedVolume = 0;
    BOOL  bQuit = FALSE;
    DWORD dwWait = WaitForSingleObject(pPlayer->m_hNotifyEvent, INFINITE);
    BOOL  bPlaying;
    for ( bPlaying = pPlayer->ProcessPlaybackState(&bQuit, &nEndQuarter, &lAppliedVolume, &lGeneration);
          !bQuit;
          bPlaying = pPlayer->ProcessPlaybackState(&bQuit, &nEndQuarter, &lAppliedVolume, &lGeneration) )
    {
        if ( bPlaying )
        {
            IDirectSoundBuffer* pBuffer = pPlayer->m_pBuffer;
            if ( dwWait == WAIT_OBJECT_0 )
            {
                LONG lVolume = pPlayer->GetVolume();
                if ( lVolume != lAppliedVolume )
                {
                    pPlayer->ApplyVolume(lVolume);
                    lAppliedVolume = lVolume;
                }
                if ( pBuffer )
                    pBuffer->GetCurrentPosition(&dwPlayCursor, NULL);
                DWORD dwQuarterBytes = pPlayer->m_dwQuarterBytes;
                int nQuarter = dwPlayCursor / dwQuarterBytes;
                if ( nEndQuarter < 0 )
                {
                    if ( nQuarter == pPlayer->m_nNextQuarter )
                    {
                        if ( ++pPlayer->m_nNextQuarter == NOTIFY_COUNT )
                            pPlayer->m_nNextQuarter = 0;
                        int nFillQuarter = nQuarter - 1;
                        if ( nFillQuarter < 0 )
                            nFillQuarter = NOTIFY_COUNT - 1;
                        if ( pBuffer )
                        {
                            DWORD dwLeft = pPlayer->m_dwTotalBytes - pPlayer->m_dwDecodedBytes;
                            if ( dwLeft >= dwQuarterBytes )
                                dwLeft = dwQuarterBytes;
                            pPlayer->m_pDecoder->DecodeIntoLockedBuffer(pBuffer, &pPlayer->m_stream,
                                                                        nFillQuarter * dwQuarterBytes, dwLeft,
                                                                        dwQuarterBytes, 0, &dwDecodedNow);
                        }
                        pPlayer->m_dwDecodedBytes += dwDecodedNow;
                        if ( pPlayer->m_dwDecodedBytes >= pPlayer->m_dwTotalBytes )
                            nEndQuarter = nFillQuarter;
                    }
                }
                else if ( nQuarter == nEndQuarter )
                {
                    pPlayer->FinishPlayback(lGeneration);
                }
            }
        }
        dwWait = WaitForSingleObject(pPlayer->m_hNotifyEvent, INFINITE);
    }
    return bPlaying;
}

// 0xBB6480
DWORD CStreamingMusicPlayer::GetState()
{
    EnterCriticalSection(&m_csState);
    DWORD dwState = m_nState;
    LeaveCriticalSection(&m_csState);
    return dwState;
}

// 0xBB67B0
BOOL CStreamingMusicPlayer::SetState(DWORD dwState)
{
    EnterCriticalSection(&m_csState);
    m_nState = dwState;
    LeaveCriticalSection(&m_csState);
    return SignalWorker();
}

// 0xBB6970
void CStreamingMusicPlayer::RequestStateUnlessStopping(DWORD dwState)
{
    DWORD dwCurrent = GetState();
    if ( dwCurrent < STATE_QUIT || dwCurrent > STATE_EXITED )
        SetState(dwState);
}

// 0xBB66A0
BOOL CStreamingMusicPlayer::IsPlaying()
{
    return GetState() != STATE_IDLE;
}

// 0xBB64E0
BOOL CStreamingMusicPlayer::SignalWorker()
{
    return SetEvent(m_hNotifyEvent);
}

// 0xBB67E0
BOOL CStreamingMusicPlayer::SetVolume(LONG lVolume)
{
    if ( InterlockedExchange(&m_lVolume, lVolume) == lVolume )
        return TRUE;
    return SignalWorker();
}

// 0xBB64C0
LONG CStreamingMusicPlayer::GetVolume()
{
    LONG lValue = 0;
    InterlockedExchange(&lValue, m_lVolume);
    return lValue;
}

// 0xBB64A0
LONG CStreamingMusicPlayer::GetRequestGeneration()
{
    LONG lValue = 0;
    InterlockedExchange(&lValue, m_lRequestGeneration);
    return lValue;
}

// 0xBB6C40
LONG CStreamingMusicPlayer::SetPendingName(const char* pszName)
{
    EnterCriticalSection(&m_csName);
    if ( pszName )
        m_strPendingName.assign(pszName, strlen(pszName));
    else
        m_strPendingName.clear();
    InterlockedIncrement(&m_lRequestGeneration);
    LONG lGeneration = GetRequestGeneration();
    LeaveCriticalSection(&m_csName);
    return lGeneration;
}

// 0xBB6BA0
std::string CStreamingMusicPlayer::TakePendingName(LONG* plGeneration)
{
    std::string strName;
    EnterCriticalSection(&m_csName);
    strName = m_strPendingName;
    *plGeneration = GetRequestGeneration();
    LeaveCriticalSection(&m_csName);
    return strName;
}

// 0xBB6DC0
BOOL CStreamingMusicPlayer::ProcessPlaybackState(BOOL* pbQuit, int* pnEndQuarter, LONG* plAppliedVolume,
                                                 LONG* plGeneration)
{
    EnterCriticalSection(&m_csState);
    BOOL bPlaying = FALSE;
    *pbQuit = FALSE;
    switch ( m_nState )
    {
    case STATE_OPEN:
        *pnEndQuarter = -1;
        m_nState = OpenPendingPlayback(plGeneration, plAppliedVolume) ? STATE_PLAYING : STATE_IDLE;
        break;
    case STATE_PLAYING:
        bPlaying = TRUE;
        break;
    case STATE_FADE_OUT:
        if ( FadeVolumeStep() )
            bPlaying = TRUE;
        else
            m_nState = STATE_OPEN;
        break;
    case STATE_STOP:
        ResetPlayback();
        m_nState = STATE_IDLE;
        break;
    case STATE_QUIT:
        ResetPlayback();
        m_nState = STATE_EXITED;
        *pbQuit = TRUE;
        break;
    default:
        break;
    }
    LeaveCriticalSection(&m_csState);
    return bPlaying;
}

// 0xBB6CB0
BOOL CStreamingMusicPlayer::OpenPendingPlayback(LONG* plGeneration, LONG* plAppliedVolume)
{
    ResetPlayback();
    std::string strName = TakePendingName(plGeneration);
    if ( !m_pFileManager->OpenArchive(&m_archive, strName.c_str(), GENERIC_READ, 0) )
        return FALSE;
    ResetStreamingCounters();
    OpenDecoderAndPrimeBuffer(&m_archive);
    LONG lVolume = GetVolume();
    *plAppliedVolume = lVolume;
    ApplyVolume(lVolume);
    StartLoopingPlayback();
    return TRUE;
}

// 0xBB69A0
int CStreamingMusicPlayer::OpenDecoderAndPrimeBuffer(CJArchiveFm* pArchive)
{
    ResetPlayback();
    ReleaseSoundBuffer();
    if ( !m_pDecoder->m_pDirectSound )
        return -2;
    int nResult = m_pDecoder->Open(pArchive, &m_stream);
    if ( nResult )
        return nResult;
    WORD wBlockAlign = m_stream.wfx.nBlockAlign;
    if ( !wBlockAlign )
        return 0;

    // The stream's buffer description holds the track length; the streaming buffer gets one second.
    DWORD dwTotalBytes = m_stream.desc.dwBufferBytes;
    m_dwTotalBytes = dwTotalBytes;
    DWORD dwTotalFrames = dwTotalBytes / wBlockAlign;
    m_stream.desc.dwFlags |= DSBCAPS_CTRLPOSITIONNOTIFY;
    m_dwDecodedBytes = 0;
    m_dwCounter0C = 0;
    m_dwCounter14 = 0;
    m_dwCounter18 = 0;
    m_dwCounter10 = 0;
    m_dwCounter24 = 0;
    m_stream.desc.dwBufferBytes = wBlockAlign * m_dwBufferFrames;
    m_dwTotalFrames = dwTotalFrames;
    m_dwTotalFrames1C = dwTotalFrames;
    nResult = m_pDecoder->CreateSoundBuffer(&m_pBuffer, &m_stream.desc);
    if ( nResult )
        return nResult;
    DWORD dwLockFrames = m_dwBufferFrames < m_dwTotalFrames ? m_dwBufferFrames : m_dwTotalFrames;
    nResult = m_pDecoder->FillSoundBufferFrames(m_pBuffer, &m_stream, 0, dwLockFrames, m_dwBufferFrames, 0,
                                                &m_dwDecodedBytes);
    if ( nResult )
        return nResult;
    InstallQuarterBufferNotifications();
    return 4;
}

// 0xBB6800
HRESULT CStreamingMusicPlayer::InstallQuarterBufferNotifications()
{
    ReleaseNotifyInterface();
    HRESULT hr = m_pBuffer->QueryInterface(IID_IDirectSoundNotify, reinterpret_cast<void**>(&m_pNotify));
    if ( hr < 0 )
        return hr;
    DWORD dwQuarterBytes = m_stream.desc.dwBufferBytes >> 2;
    m_dwQuarterBytes = dwQuarterBytes;
    m_nNextQuarter = 1;
    for ( int i = 0; i < NOTIFY_COUNT; ++i )
    {
        m_notify[i].dwOffset = (i + 1) * dwQuarterBytes - 1;
        m_notify[i].hEventNotify = m_hNotifyEvent;
    }
    return m_pNotify->SetNotificationPositions(NOTIFY_COUNT, m_notify);
}

// 0xBB64F0
int CStreamingMusicPlayer::StartLoopingPlayback()
{
    if ( !m_pDecoder->m_pDirectSound )
        return -2;
    m_pBuffer->SetCurrentPosition(0);
    m_pBuffer->Play(0, 0, DSBPLAY_LOOPING);
    return 0;
}

// 0xBB65D0
int CStreamingMusicPlayer::ApplyVolume(LONG lVolume)
{
    if ( !m_pDecoder->m_pDirectSound )
        return -2;
    if ( (DWORD)lVolume < (DWORD)-3000 && lVolume != 0 )
        return -22;
    if ( !m_pBuffer )
        return -19;
    m_pBuffer->SetPan(0);
    return m_pBuffer->SetVolume(lVolume) >= 0 ? 0 : -19;
}

// 0xBB6640
BOOL CStreamingMusicPlayer::FadeVolumeStep()
{
    m_fFadeLevel = m_fFadeLevel - 0.1f;
    LONG lVolume = (LONG)((double)(GetVolume() + 3000) * m_fFadeLevel) - 3000;
    if ( m_fFadeLevel > 0.0f )
    {
        ApplyVolume(lVolume);
        return TRUE;
    }
    m_fFadeLevel = 1.0f;
    return FALSE;
}

// 0xBB6A90
void CStreamingMusicPlayer::FinishPlayback(LONG lGeneration)
{
    ResetPlayback();
    ResetStreamingCounters();
    RequestStateUnlessStopping(STATE_IDLE);
    if ( m_pfnFinished )
        m_pfnFinished(lGeneration);
}

// 0xBB6580
int CStreamingMusicPlayer::ResetPlayback()
{
    if ( m_pBuffer )
        m_pBuffer->Stop();
    m_pDecoder->CloseStream(&m_stream);
    memset(&m_stream, 0, sizeof(m_stream));
    ReleaseNotifyInterface();
    ReleaseSoundBuffer();
    return 1;
}

// 0xBB6460
int CStreamingMusicPlayer::ResetStreamingCounters()
{
    m_dwCounter0C = 0;
    m_dwCounter14 = 0;
    m_dwCounter18 = 0;
    m_dwCounter10 = 0;
    m_dwTotalFrames1C = 0;
    m_dwCounter24 = 0;
    return 0;
}

// 0xBB6530
void CStreamingMusicPlayer::ReleaseNotifyInterface()
{
    if ( m_pNotify )
    {
        m_pNotify->Release();
        m_pNotify = NULL;
    }
}

// 0xBB6560
void CStreamingMusicPlayer::ReleaseSoundBuffer()
{
    if ( m_pBuffer )
    {
        m_pBuffer->Release();
        m_pBuffer = NULL;
    }
}

// 0xBB6340
BOOL CreateGlobalAudioStream(HWND hWnd, IDirectSound8* pDirectSound, IFileManager* pFileManager,
                             CStreamingMusicPlayer::PFN_FINISHED pfnFinished)
{
    if ( g_pStreamingMusicPlayer )
    {
        delete g_pStreamingMusicPlayer;
        g_pStreamingMusicPlayer = NULL;
    }
    if ( !pDirectSound || !pFileManager )
        return FALSE;
    g_pStreamingMusicPlayer = new CStreamingMusicPlayer(hWnd, pDirectSound, pFileManager, 44100, pfnFinished);
    return TRUE;
}

// 0xBB6260
BOOL DestroyGlobalAudioStream()
{
    if ( !g_pStreamingMusicPlayer )
        return FALSE;
    delete g_pStreamingMusicPlayer;
    g_pStreamingMusicPlayer = NULL;
    return TRUE;
}

// 0xBB6290
BOOL PlayStreamingMusic(const char* pszName, LONG* plGeneration)
{
    if ( !g_pStreamingMusicPlayer )
        return FALSE;
    *plGeneration = g_pStreamingMusicPlayer->SetPendingName(pszName);
    if ( g_pStreamingMusicPlayer->IsPlaying() )
        g_pStreamingMusicPlayer->RequestStateUnlessStopping(CStreamingMusicPlayer::STATE_FADE_OUT);
    else
        g_pStreamingMusicPlayer->RequestStateUnlessStopping(CStreamingMusicPlayer::STATE_OPEN);
    return TRUE;
}

// 0xBB62E0
BOOL StopStreamingMusic()
{
    if ( !g_pStreamingMusicPlayer )
        return FALSE;
    g_pStreamingMusicPlayer->RequestStateUnlessStopping(CStreamingMusicPlayer::STATE_STOP);
    return TRUE;
}

// 0xBB6300
BOOL SetStreamingMusicVolume(LONG lVolume)
{
    if ( !g_pStreamingMusicPlayer )
        return FALSE;
    g_pStreamingMusicPlayer->SetVolume(lVolume);
    return TRUE;
}

// 0xBB6320
BOOL IsStreamingMusicPlaying()
{
    if ( !g_pStreamingMusicPlayer )
        return FALSE;
    return g_pStreamingMusicPlayer->IsPlaying();
}
