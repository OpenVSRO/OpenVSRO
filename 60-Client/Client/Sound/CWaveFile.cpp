#include "CWaveFile.h"
#include "Client/Object/CGlobalObj.h"                  // g_GlobalObj (0x01112FB0): the file managers
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (the .wav image reader)
#include "GFXFileManager/FileManager.h"  // IFileManager (OpenArchive 10 / Close 17 / GetFileSize 35)
#include <stdlib.h>                      // free
#include <string.h>                      // memset, memcpy

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xC65E50
CWaveFile::CWaveFile()
{
    m_pwfx = NULL;
    m_hmmio = NULL;
    m_dwSize = 0;
    m_pResourceBuffer = NULL;
    m_pbData = NULL;
    m_pbDataCur = NULL;
    m_bIsReadingFromMemory = FALSE;
}

// 0xC66580
CWaveFile::~CWaveFile()
{
    Close();
    if (!m_bIsReadingFromMemory && m_pwfx)
    {
        free(m_pwfx);   // operator new (= malloc in this CRT) allocated it
        m_pwfx = NULL;
    }
}

// ------------------------------------------------------------------------------------------------
// Open
// ------------------------------------------------------------------------------------------------

// 0xC66770
HRESULT CWaveFile::OpenFromArchive(const LString& strFileName, WAVEFORMATEX* /*pwfx*/, DWORD dwFlags)
{
    HRESULT hr = E_FAIL;
    CJArchiveFm ar;
    m_dwFlags = dwFlags;
    m_bIsReadingFromMemory = FALSE;

    if (dwFlags == WAVEFILE_READ)
    {
        IFileManager* pFileManager = g_GlobalObj.GetFileManager(2);   // 0xBC1530
        if (pFileManager->OpenArchive(&ar, strFileName.c_str(), GENERIC_READ, 0))
        {
            // The whole file into m_pResourceBuffer.
            m_dwSize = ar.m_pFileManager->GetFileSize(ar.m_hFile, NULL);
            m_pResourceBuffer = static_cast<BYTE*>(::operator new(m_dwSize));
            memset(m_pResourceBuffer, 0, m_dwSize);
            ar.Read(reinterpret_cast<char*>(m_pResourceBuffer), m_dwSize);   // 0x410F90

            // "RIFF" <size> "WAVE", then the chunks up to the RIFF end.
            const DWORD* pRiff = reinterpret_cast<const DWORD*>(m_pResourceBuffer);
            if (pRiff[0] == mmioFOURCC('R', 'I', 'F', 'F') && pRiff[2] == mmioFOURCC('W', 'A', 'V', 'E'))
            {
                const BYTE* pChunk = reinterpret_cast<const BYTE*>(pRiff + 3);
                const BYTE* pEnd = reinterpret_cast<const BYTE*>(pRiff + 3) + pRiff[1] - 4;
                hr = S_OK;
                while (pChunk < pEnd)
                {
                    const DWORD dwChunkId = reinterpret_cast<const DWORD*>(pChunk)[0];
                    const DWORD dwChunkSize = reinterpret_cast<const DWORD*>(pChunk)[1];
                    const BYTE* pChunkData = pChunk + 8;
                    if (dwChunkId == mmioFOURCC('f', 'm', 't', ' '))
                    {
                        if (dwChunkSize < 14)
                        {
                            hr = E_FAIL;
                            break;
                        }
                        if (m_pwfx)
                        {
                            free(m_pwfx);   // operator new (= malloc in this CRT) allocated it
                            m_pwfx = NULL;
                        }
                        m_pwfx = static_cast<WAVEFORMATEX*>(::operator new(sizeof(WAVEFORMATEX)));
                        memcpy(m_pwfx, pChunkData, sizeof(WAVEFORMATEX));   // 18 bytes, cbSize included
                    }
                    else if (dwChunkId == mmioFOURCC('d', 'a', 't', 'a'))
                    {
                        m_pbData = const_cast<BYTE*>(pChunkData);
                        m_ulDataSize = dwChunkSize;
                    }
                    pChunk = pChunkData + ((dwChunkSize + 1) & ~1u);   // chunks are word aligned
                }
            }
        }
        if (ar.m_hFile != INVALID_HANDLE_VALUE)
        {
            ar.Flush();
            ar.m_pFileManager->Close(ar.m_hFile);
        }
    }
    ar.m_hFile = INVALID_HANDLE_VALUE;
    return hr;
}

// ------------------------------------------------------------------------------------------------
// Read
// ------------------------------------------------------------------------------------------------

// 0xC66050
HRESULT CWaveFile::ResetFile()
{
    if (m_bIsReadingFromMemory)
    {
        m_pbDataCur = m_pbData;
        return S_OK;
    }
    if (!m_hmmio)
        return CO_E_NOTINITIALIZED;

    if (m_dwFlags == WAVEFILE_READ)
    {
        // Seek to the data and search the input file for the "data" chunk.
        if (mmioSeek(m_hmmio, m_ckRiff.dwDataOffset + sizeof(FOURCC), SEEK_SET) == -1)
            return E_FAIL;
        m_ck.ckid = mmioFOURCC('d', 'a', 't', 'a');
        if (mmioDescend(m_hmmio, &m_ck, &m_ckRiff, MMIO_FINDCHUNK))
            return E_FAIL;
        return S_OK;
    }

    // A write file: create the "data" chunk that holds the samples.
    m_ck.ckid = mmioFOURCC('d', 'a', 't', 'a');
    m_ck.cksize = 0;
    if (mmioCreateChunk(m_hmmio, &m_ck, 0))
        return E_FAIL;
    if (mmioGetInfo(m_hmmio, &m_mmioinfoOut, 0))
        return E_FAIL;
    return S_OK;
}

// 0xC66100
HRESULT CWaveFile::Read(BYTE* pBuffer, DWORD dwSizeToRead, DWORD* pdwSizeRead)
{
    if (m_bIsReadingFromMemory)
    {
        if (!m_pbDataCur)
            return E_FAIL;
        if (pdwSizeRead)
            *pdwSizeRead = 0;
        if (m_pbDataCur + dwSizeToRead > m_pbData + m_ulDataSize)
            dwSizeToRead = m_ulDataSize - static_cast<DWORD>(m_pbDataCur - m_pbData);
        memcpy(pBuffer, m_pbDataCur, dwSizeToRead);   // the SDK sample does not advance the cursor
        if (pdwSizeRead)
            *pdwSizeRead = dwSizeToRead;
        return S_OK;
    }

    if (!m_hmmio)
        return E_FAIL;
    if (!pBuffer)
        return E_INVALIDARG;
    if (!pdwSizeRead)
        return E_FAIL;

    *pdwSizeRead = 0;
    MMIOINFO mmioinfoIn;
    if (mmioGetInfo(m_hmmio, &mmioinfoIn, 0))
        return E_FAIL;

    DWORD cbDataIn = dwSizeToRead;
    if (cbDataIn > m_ck.cksize)
        cbDataIn = m_ck.cksize;
    m_ck.cksize -= cbDataIn;

    for (DWORD cT = 0; cT < cbDataIn; ++cT)
    {
        // Copy the bytes from the io to the buffer.
        if (mmioinfoIn.pchNext == mmioinfoIn.pchEndRead)
        {
            if (mmioAdvance(m_hmmio, &mmioinfoIn, MMIO_READ))
                return E_FAIL;
            if (mmioinfoIn.pchNext == mmioinfoIn.pchEndRead)
                return E_FAIL;
        }
        pBuffer[cT] = *reinterpret_cast<BYTE*>(mmioinfoIn.pchNext);
        ++mmioinfoIn.pchNext;
    }

    if (mmioSetInfo(m_hmmio, &mmioinfoIn, 0))
        return E_FAIL;
    *pdwSizeRead = cbDataIn;
    return S_OK;
}

// 0xC66260
HRESULT CWaveFile::ReadFromData(BYTE* pBuffer, DWORD dwSizeToRead, DWORD* pdwSizeRead)
{
    if (dwSizeToRead > m_dwSize)
        dwSizeToRead = m_dwSize;
    memcpy(pBuffer, m_pbData, dwSizeToRead);
    *pdwSizeRead = dwSizeToRead;
    return S_OK;
}

// ------------------------------------------------------------------------------------------------
// Close
// ------------------------------------------------------------------------------------------------

// 0xC66290
HRESULT CWaveFile::Close()
{
    if (m_dwFlags == WAVEFILE_READ)
    {
        mmioClose(m_hmmio, 0);
        m_hmmio = NULL;
        if (m_pResourceBuffer)
        {
            free(m_pResourceBuffer);   // operator new (= malloc in this CRT) allocated it
            m_pResourceBuffer = NULL;
        }
        return S_OK;
    }

    m_mmioinfoOut.dwFlags |= MMIO_DIRTY;
    if (!m_hmmio)
        return E_FAIL;
    if (mmioSetInfo(m_hmmio, &m_mmioinfoOut, 0))
        return E_FAIL;

    // Ascend the output file out of the "data" chunk: this writes its size. Then out of the RIFF chunk.
    if (mmioAscend(m_hmmio, &m_ck, 0))
        return E_FAIL;
    if (mmioAscend(m_hmmio, &m_ckRiff, 0))
        return E_FAIL;

    // Back into the file: an existing "data" chunk gets a zero DWORD (the SDK writes the "fact" sample
    // count here; this build looks for "data").
    mmioSeek(m_hmmio, 0, SEEK_SET);
    if (mmioDescend(m_hmmio, &m_ckRiff, NULL, 0))
        return E_FAIL;
    m_ck.ckid = mmioFOURCC('d', 'a', 't', 'a');
    if (!mmioDescend(m_hmmio, &m_ck, &m_ckRiff, MMIO_FINDCHUNK))
    {
        DWORD dwSamples = 0;
        mmioWrite(m_hmmio, reinterpret_cast<HPSTR>(&dwSamples), sizeof(DWORD));
        mmioAscend(m_hmmio, &m_ck, 0);
    }
    if (mmioAscend(m_hmmio, &m_ckRiff, 0))
        return E_FAIL;
    mmioClose(m_hmmio, 0);
    m_hmmio = NULL;
    return S_OK;
}
