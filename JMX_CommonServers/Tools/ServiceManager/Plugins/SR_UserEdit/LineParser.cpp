#include "LineParser.h"

#include <string.h>

#include "RefDataParser.h"

// 0x10038D30
CLineParser::CLineParser()
{
    m_pCursor = NULL;
    m_pLine = new char[REFDATA_PARSER_BUFFER_SIZE];
    m_pToken = new char[REFDATA_PARSER_BUFFER_SIZE];
}

// 0x10038DB0
CLineParser::~CLineParser()
{
    Clear();
    if (m_pLine)
    {
        delete[] m_pLine;
        m_pLine = NULL;
    }
    if (m_pToken)
    {
        delete[] m_pToken;
        m_pToken = NULL;
    }
}

// 0x10039090
size_t CLineParser::SetLine(const char* pszLine)
{
    if (*pszLine == 0)
        return 0;
    // La búsqueda del CRLF se detiene en el 0 final y en el tamaño de m_pLine (el binario lee y
    // copia más allá del texto con una última fila sin CRLF).
    int nLen = 0;
    const char* pch = pszLine;
    while (pch[0] && (pch[0] != '\r' || pch[1] != '\n') && nLen < REFDATA_PARSER_BUFFER_SIZE - 3)
    {
        ++pch;
        ++nLen;
    }
    size_t nSize = pch[0] == '\r' && pch[1] == '\n' ? nLen + 2 : nLen;
    memcpy(m_pLine, pszLine, nSize);
    m_pLine[nSize] = 0;
    m_pCursor = m_pLine;
    return nSize;
}

// 0x100390E0
void CLineParser::Parse()
{
    int nColumn = 0;
    while (NextToken())
    {
        std::string strToken = m_pToken;
        m_mapColumn.insert(ColumnMap::value_type(nColumn++, strToken));
    }
}

// 0x100392C0
bool CLineParser::NextToken()
{
    if (!m_pCursor)
        return false;
    m_pCursor = RefData_ReadToken(m_pCursor, m_pToken);
    return true;
}

// 0x10039290
void CLineParser::Clear()
{
    m_mapColumn.clear();
    m_pCursor = NULL;
}
