#include "CWaveFile.h"
#include "CGlobalObj.h"                  // g_GlobalObj (0x01112FB0): the file managers
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (the .wav image reader)
#include "GFXFileManager/FileManager.h"  // IFileManager (OpenArchive 10 / Close 17 / GetFileSize 35)
#include <memory>
#include <string.h>                      // memset, memcpy

namespace
{
DWORD ReadWaveDword(const BYTE* bytes)
{
    DWORD value;
    memcpy(&value, bytes, sizeof(value));
    return value;
}
}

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
    m_ulDataSize = 0;
    m_dwFlags = WAVEFILE_READ;
    m_bIsReadingFromMemory = FALSE;
}

// 0xC66580
CWaveFile::~CWaveFile()
{
    Close();
    if (!m_bIsReadingFromMemory && m_pwfx)
    {
        delete[] reinterpret_cast<BYTE*>(m_pwfx);
    }
}

// ------------------------------------------------------------------------------------------------
// Open
// ------------------------------------------------------------------------------------------------

// 0xC66770
HRESULT CWaveFile::OpenFromArchive(const LString& strFileName, WAVEFORMATEX* /*pwfx*/, DWORD dwFlags)
{
    Close();
    if (!m_bIsReadingFromMemory)
        delete[] reinterpret_cast<BYTE*>(m_pwfx);
    m_pwfx = NULL;
    m_dwFlags = dwFlags;
    m_bIsReadingFromMemory = FALSE;
    if (dwFlags != WAVEFILE_READ)
        return E_FAIL;

    CJArchiveFm ar;
    IFileManager* pFileManager = g_GlobalObj.GetFileManager(2);
    if (!pFileManager || !pFileManager->OpenArchive(&ar, strFileName.c_str(), GENERIC_READ, 0))
        return E_FAIL;

    const DWORD fileSize = ar.m_pFileManager->GetFileSize(ar.m_hFile, NULL);
    if (fileSize < 12 || fileSize == INVALID_FILE_SIZE)
        return E_FAIL;
    std::unique_ptr<BYTE[]> image(new BYTE[fileSize]);
    if (ar.Read(reinterpret_cast<char*>(image.get()), fileSize) != fileSize
        || ReadWaveDword(image.get()) != mmioFOURCC('R', 'I', 'F', 'F')
        || ReadWaveDword(image.get() + 8) != mmioFOURCC('W', 'A', 'V', 'E'))
        return E_FAIL;

    const DWORD riffSize = ReadWaveDword(image.get() + 4);
    if (riffSize < 4 || riffSize > fileSize - 8)
        return E_FAIL;
    const DWORD riffEnd = riffSize + 8;
    const BYTE* formatBytes = NULL;
    DWORD formatSize = 0;
    BYTE* samples = NULL;
    DWORD sampleSize = 0;
    for (DWORD offset = 12; offset < riffEnd;)
    {
        if (riffEnd - offset < 8)
            return E_FAIL;
        const DWORD chunkId = ReadWaveDword(image.get() + offset);
        const DWORD chunkSize = ReadWaveDword(image.get() + offset + 4);
        offset += 8;
        if (chunkSize > riffEnd - offset)
            return E_FAIL;
        if (chunkId == mmioFOURCC('f', 'm', 't', ' ') && !formatBytes)
        {
            formatBytes = image.get() + offset;
            formatSize = chunkSize;
        }
        else if (chunkId == mmioFOURCC('d', 'a', 't', 'a') && !samples)
        {
            samples = image.get() + offset;
            sampleSize = chunkSize;
        }
        offset += chunkSize;
        // Some assets exclude the final chunk's padding from the RIFF length.
        if ((chunkSize & 1) && offset < riffEnd)
            ++offset;
    }

    if (!formatBytes || formatSize < sizeof(PCMWAVEFORMAT) || !samples || !sampleSize)
        return E_FAIL;
    WAVEFORMATEX format = {};
    memcpy(&format, formatBytes, sizeof(PCMWAVEFORMAT));
    if (format.wFormatTag != WAVE_FORMAT_PCM)
    {
        if (formatSize < sizeof(format))
            return E_FAIL;
        memcpy(&format, formatBytes, sizeof(format));
        if (format.cbSize > formatSize - sizeof(format))
            return E_FAIL;
    }
    if (!format.nChannels || !format.nSamplesPerSec || !format.nAvgBytesPerSec || !format.nBlockAlign)
        return E_FAIL;

    BYTE* fullFormat = new BYTE[sizeof(format) + format.cbSize];
    memcpy(fullFormat, &format, sizeof(format));
    if (format.cbSize)
        memcpy(fullFormat + sizeof(format), formatBytes + sizeof(format), format.cbSize);
    m_pwfx = reinterpret_cast<WAVEFORMATEX*>(fullFormat);
    m_pResourceBuffer = image.release();
    m_dwSize = fileSize;
    m_pbData = samples;
    m_ulDataSize = sampleSize;
    return S_OK;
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
    if (pdwSizeRead)
        *pdwSizeRead = 0;
    if (!m_pbData || !pBuffer)
        return E_INVALIDARG;
    // Not in the original (fix): the original capped the copy by the whole file size, not the sample chunk's, so
    // past the samples it read the header's length beyond the buffer; the samples cap it too.
    if (dwSizeToRead > m_dwSize)
        dwSizeToRead = m_dwSize;
    if (dwSizeToRead > m_ulDataSize)
        dwSizeToRead = m_ulDataSize;
    if (dwSizeToRead)
        memcpy(pBuffer, m_pbData, dwSizeToRead);
    if (pdwSizeRead)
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
        if (m_hmmio)
            mmioClose(m_hmmio, 0);
        m_hmmio = NULL;
        delete[] m_pResourceBuffer;
        m_pResourceBuffer = NULL;
        m_pbData = NULL;
        m_pbDataCur = NULL;
        m_dwSize = 0;
        m_ulDataSize = 0;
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
