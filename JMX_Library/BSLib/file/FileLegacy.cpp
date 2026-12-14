#include "FileLegacy.h"

CFileLegacy::CFileLegacy()
{
    m_hFile = INVALID_HANDLE_VALUE;
    m_nKind = 1;
}

CFileLegacy::~CFileLegacy()
{
    Close();
}

void CFileLegacy::Close()
{
    CSingleLockBS lock(&m_cs, TRUE);

    Flush();
    if (m_hFile != INVALID_HANDLE_VALUE)
    {
        CloseHandle(m_hFile);
        m_hFile = INVALID_HANDLE_VALUE;
    }
    Reset();
}

BOOL CFileLegacy::Flush()
{
    CSingleLockBS lock(&m_cs, TRUE);

    if (IsOpen() == TRUE)
    {
        BS_ASSERT(m_nMode != -1);
        if (m_nMode == 1)
            return FlushFileBuffers(m_hFile);
    }
    return TRUE;
}

HANDLE CFileLegacy::GetHandle()
{
    return m_hFile;
}

BOOL CFileLegacy::IsOpen()
{
    return m_hFile != INVALID_HANDLE_VALUE;
}

int CFileLegacy::Open(const std::string& strPath, DWORD dwSize, DWORD dwContext)
{
    return OpenAt(strPath, dwSize, dwContext, 0);
}

int CFileLegacy::OpenAt(const std::string& strPath, DWORD dwSize, DWORD dwContext, DWORD dwOffset)
{
    CSingleLockBS lock(&m_cs, TRUE);

    int nResult = IFile::Open(strPath, dwSize, dwContext);
    if (nResult != 0)
        return nResult;

    if (!IsOpen())
    {
        DWORD dwAccess;
        DWORD dwDisposition;
        DWORD dwFlags;
        BS_ASSERT(m_nMode != -1);
        if (m_nMode == 1)
        {
            dwAccess = GENERIC_WRITE;
            dwDisposition = dwOffset ? OPEN_EXISTING : CREATE_ALWAYS;
            dwFlags = FILE_ATTRIBUTE_NORMAL;
        }
        else
        {
            dwAccess = GENERIC_READ;
            dwDisposition = OPEN_EXISTING;
            dwFlags = FILE_FLAG_SEQUENTIAL_SCAN;
        }

        m_hFile = CreateFileA(strPath.c_str(), dwAccess, FILE_SHARE_READ, NULL, dwDisposition,
                              dwFlags, NULL);
        if (m_hFile == INVALID_HANDLE_VALUE)
            return FILE_ERR_CREATE_FILE;

        BS_ASSERT(m_nMode != -1);
        if (m_nMode == 1)
        {
            LARGE_INTEGER size;
            LARGE_INTEGER pos;
            pos.QuadPart = dwSize;
            if ((dwOffset && (!GetFileSizeEx(m_hFile, &size) || size.QuadPart < dwOffset)) ||
                !SetFilePointerEx(m_hFile, pos, NULL, FILE_BEGIN) || !SetEndOfFile(m_hFile))
            {
                Close();
                return FILE_ERR_CREATE_FILE;
            }
            pos.QuadPart = dwOffset;
            if (!SetFilePointerEx(m_hFile, pos, NULL, FILE_BEGIN))
            {
                Close();
                return FILE_ERR_CREATE_FILE;
            }
            m_dwSize = dwSize;
        }
        else
        {
            // Transfer sizes are DWORDs. Do not publish a failed or truncated size.
            LARGE_INTEGER size;
            if (!GetFileSizeEx(m_hFile, &size) || size.HighPart != 0)
            {
                Close();
                return FILE_ERR_CREATE_FILE;
            }
            if (!size.LowPart)
            {
                Close();
                return FILE_ERR_EMPTY_FILE;
            }
            m_dwSize = size.LowPart;
        }
    }

    return AddUser(dwContext);
}

BOOL CFileLegacy::SeekTo(DWORD* pdwPos)
{
    // FILE_BEGIN with a signed LONG rejects the upper half of a DWORD file offset.
    LARGE_INTEGER pos;
    pos.QuadPart = *pdwPos;
    return SetFilePointerEx(m_hFile, pos, NULL, FILE_BEGIN);
}

BOOL CFileLegacy::Rewind()
{
    return SetFilePointer(m_hFile, 0, NULL, FILE_BEGIN) != INVALID_SET_FILE_POINTER;
}

DWORD CFileLegacy::ReadAt(DWORD* pdwPos, void* pBuffer, DWORD dwSize)
{
    if (dwSize == 0 || !SeekTo(pdwPos))
        return 0;

    DWORD dwRead = 0;
    ReadFile(m_hFile, pBuffer, dwSize, &dwRead, NULL);
    Rewind();
    return dwRead;
}

DWORD CFileLegacy::WriteAt(DWORD* /*pdwPos*/, const void* pBuffer, DWORD dwSize)
{
    if (dwSize == 0)
        return 0;

    DWORD dwWritten;
    if (!WriteFile(m_hFile, pBuffer, dwSize, &dwWritten, NULL))
        return 0;
    return dwWritten;
}

void* CFileLegacy::GetMemory()
{
    return NULL;
}

int CFileLegacy::GetType()
{
    return FILE_TYPE_LEGACY;
}
