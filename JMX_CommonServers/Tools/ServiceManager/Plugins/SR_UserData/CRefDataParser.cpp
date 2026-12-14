#include "CRefDataParser.h"

#include <stdlib.h>

// 0x10040290
char* RefText_LoadFile(const char* pszFile)
{
    HANDLE hFile = CreateFileA(pszFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return NULL;
    DWORD highSize = 0;
    const DWORD dwSize = GetFileSize(hFile, &highSize);
    if (highSize || dwSize == INVALID_FILE_SIZE || dwSize <= sizeof(WCHAR) ||
        dwSize % sizeof(WCHAR))
    {
        CloseHandle(hFile);
        return NULL;
    }
    char* pWide = new char[dwSize];
    DWORD readSize = 0;
    const BOOL read = ReadFile(hFile, pWide, dwSize, &readSize, NULL);
    CloseHandle(hFile);
    if (!read || readSize != dwSize)
    {
        delete[] pWide;
        return NULL;
    }
    const WCHAR* pwszText = (const WCHAR*)pWide + 1;
    int nLen = WideCharToMultiByte(CP_ACP, 0, pwszText, (dwSize >> 1) - 1, NULL, 0, NULL, NULL);
    if (!nLen)
    {
        delete[] pWide;
        return NULL;
    }
    char* pText = new char[static_cast<size_t>(nLen) + 1];
    pText[nLen] = '\0';
    WideCharToMultiByte(CP_ACP, 0, pwszText, (dwSize >> 1) - 1, pText, nLen, NULL, NULL);
    delete[] pWide;
    return pText;
}

// 0x100404A0
char* RefText_NextField(char* pszSrc, char* pszDst)
{
    char c = *pszSrc;
    if (!c)
        return NULL;
    int n = 0;
    if (c != '\t')
    {
        while (c && n < 0x100000 - 1 && (c != '\r' || pszSrc[1] != '\n'))
        {
            ++pszSrc;
            pszDst[n] = c;
            c = *pszSrc;
            ++n;
            if (c == '\t')
            {
                pszDst[n] = '\0';
                return pszSrc[1] ? pszSrc + 1 : NULL;
            }
        }
        pszDst[n] = '\0';
        if (!c || n == 0x100000 - 1)
            return NULL;
        return pszSrc[2] ? pszSrc + 2 : NULL;
    }
    pszDst[n] = '\0';
    return pszSrc[1] ? pszSrc + 1 : NULL;
}

// 0x10026050
CRefDataParser::CRefDataParser()
{
    m_pBuffer = NULL;
    m_pCursor = NULL;
    m_pField = new char[0x100000];
}

// 0x10026090 (deleting destructor 0x10026070)
CRefDataParser::~CRefDataParser()
{
    Close();
    if (m_pField)
    {
        delete[] m_pField;
        m_pField = NULL;
    }
}

// 0x100260C0
bool CRefDataParser::Open(const char* pszFile)
{
    Close();
    m_pBuffer = RefText_LoadFile(pszFile);
    if (!m_pBuffer)
        return false;
    m_pCursor = m_pBuffer;
    return true;
}

// 0x100260E0
void CRefDataParser::Close()
{
    delete[] m_pBuffer;
    m_pBuffer = NULL;
    m_pCursor = NULL;
}

// 0x100260F0
bool CRefDataParser::NextField()
{
    if (!m_pBuffer || !m_pCursor)
        return false;
    m_pCursor = RefText_NextField(m_pCursor, m_pField);
    return true;
}

// 0x10026110
const char* CRefDataParser::ReadString(bool& bFound)
{
    if (NextField())
    {
        bFound = true;
        return m_pField;
    }
    bFound = false;
    return "";
}

// 0x10026130
long CRefDataParser::ReadLong(bool& bFound)
{
    if (NextField())
    {
        bFound = true;
        return atol(m_pField);
    }
    bFound = false;
    return 0;
}

// 0x10026160
float CRefDataParser::ReadFloat(bool& bFound)
{
    if (NextField())
    {
        bFound = true;
        return (float)atof(m_pField);
    }
    bFound = false;
    return 0.0f;
}
