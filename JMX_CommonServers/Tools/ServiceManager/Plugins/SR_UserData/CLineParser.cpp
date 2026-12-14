#include "CLineParser.h"
#include "CRefDataParser.h"

#include <string.h>

// 0x10025A20
CLineParser::CLineParser()
{
    m_pCursor = NULL;
    m_pLine = new char[0x100000];
    m_pField = new char[0x100000];
}

// 0x10025AA0 (deleting destructor 0x10025B50)
CLineParser::~CLineParser()
{
    Clear();
    if (m_pLine)
    {
        delete[] m_pLine;
        m_pLine = NULL;
    }
    if (m_pField)
    {
        delete[] m_pField;
        m_pField = NULL;
    }
}

// 0x10025D90
int CLineParser::ReadLine(const char* pszSrc)
{
    if (!pszSrc || !*pszSrc)
        return 0;
    int nLen = 0;
    while (nLen < 0x100000 - 2 && pszSrc[nLen] &&
           !(pszSrc[nLen] == '\r' && pszSrc[nLen + 1] == '\n'))
        ++nLen;
    if (nLen == 0x100000 - 2)
        return 0;
    if (pszSrc[nLen])
        nLen += 2;
    memcpy(m_pLine, pszSrc, nLen);
    m_pLine[nLen] = '\0';
    m_pCursor = m_pLine;
    return nLen;
}

// 0x10025DE0
void CLineParser::ParseFields()
{
    int nIndex = 0;
    while (NextField())
    {
        std::string strField(m_pField);
        m_mapField.insert(FieldMap::value_type(nIndex++, strField));
    }
}

// 0x10025F90
void CLineParser::Clear()
{
    m_mapField.clear();
    m_pCursor = NULL;
}

// 0x10025FC0
bool CLineParser::NextField()
{
    if (!m_pCursor)
        return false;
    m_pCursor = RefText_NextField(m_pCursor, m_pField);
    return true;
}
