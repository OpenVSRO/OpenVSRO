#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <mmsystem.h>        // HMMIO, MMCKINFO, MMIOINFO, WAVEFORMATEX
#include "BSLib/PoolStl.h"   // LString

// CWaveFile: the DirectX SDK sample wave reader (DXUT dsutil "CWaveFile", no vftable), linked into the
// client with Dx3DSoundBuffer.obj. CPrimSound keeps one on the stack while it creates / refills its sound
// buffers. The client loads the whole .wav through its pack file manager into m_pResourceBuffer and reads
// the samples from there (OpenFromArchive); the mmio paths are the SDK's own. sizeof 0x94.
class CWaveFile
{
public:
    enum { WAVEFILE_READ = 1, WAVEFILE_WRITE = 2 };

    // 0xC65E50
    CWaveFile();
    // 0xC66580: Close, then free the format (not for a memory image).
    ~CWaveFile();

    // 0xC66770 (the client's open): read strFileName from file manager 2 into m_pResourceBuffer and walk
    // its RIFF/WAVE chunks: "fmt " supplies the format and "data" supplies the samples. The
    // second argument is not read. S_OK, or E_FAIL for a missing / malformed file.
    HRESULT OpenFromArchive(const LString& strFileName, WAVEFORMATEX* pwfx, DWORD dwFlags);

    // 0xC66040
    DWORD GetSize() const   { return m_ulDataSize; }
    // 0xC66050: rewind to the start of the samples (a write file starts a new "data" chunk).
    HRESULT ResetFile();
    // 0xC66100: up to dwSizeToRead bytes of samples into pBuffer; *pdwSizeRead the count read.
    HRESULT Read(BYTE* pBuffer, DWORD dwSizeToRead, DWORD* pdwSizeRead);
    // 0xC66260: copy up to dwSizeToRead bytes from the sample chunk.
    HRESULT ReadFromData(BYTE* pBuffer, DWORD dwSizeToRead, DWORD* pdwSizeRead);
    // 0xC66290
    HRESULT Close();

    WAVEFORMATEX* GetFormat() const   { return m_pwfx; }

public:
    WAVEFORMATEX* m_pwfx;                 // +0x00  owned format
    HMMIO         m_hmmio;                // +0x04
    MMCKINFO      m_ck;                   // +0x08  the "data" chunk (cksize: the samples left)
    MMCKINFO      m_ckRiff;               // +0x1C
    DWORD         m_dwSize;               // +0x30  OpenFromArchive: the file size
    MMIOINFO      m_mmioinfoOut;          // +0x34
    DWORD         m_dwFlags;              // +0x7C  WAVEFILE_READ / WAVEFILE_WRITE
    BOOL          m_bIsReadingFromMemory; // +0x80
    BYTE*         m_pbData;               // +0x84  the samples
    BYTE*         m_pbDataCur;            // +0x88
    ULONG         m_ulDataSize;           // +0x8C
    BYTE*         m_pResourceBuffer;      // +0x90  owned file image
};

C_ASSERT(offsetof(CWaveFile, m_ck) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CWaveFile, m_ckRiff) == (sizeof(void*) == 8 ? 36 : 0x1C));
C_ASSERT(offsetof(CWaveFile, m_dwSize) == (sizeof(void*) == 8 ? 56 : 0x30));
C_ASSERT(offsetof(CWaveFile, m_mmioinfoOut) == (sizeof(void*) == 8 ? 60 : 0x34));
C_ASSERT(offsetof(CWaveFile, m_dwFlags) == (sizeof(void*) == 8 ? 160 : 0x7C));
C_ASSERT(offsetof(CWaveFile, m_pbData) == (sizeof(void*) == 8 ? 168 : 0x84));
C_ASSERT(offsetof(CWaveFile, m_pResourceBuffer) == (sizeof(void*) == 8 ? 192 : 0x90));
C_ASSERT(sizeof(CWaveFile) == (sizeof(void*) == 8 ? 200 : 0x94));
