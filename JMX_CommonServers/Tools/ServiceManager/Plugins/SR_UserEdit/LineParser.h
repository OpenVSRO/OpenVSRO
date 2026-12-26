#pragma once

#include <windows.h>

#include <map>
#include <string>

// CLineParser (vtable 0x100BBF34, 28 bytes): parte una fila (hasta el CRLF) en columnas
// numeradas desde 0. Es el miembro de CRefDataParser2 que lee los archivos de textos
// (TextDataName.txt...).
class CLineParser
{
public:
    // Columnas de la fila: índice (desde 0) -> texto.
    typedef std::map<int, std::string> ColumnMap;

    // 0x10038D30
    CLineParser();
    // 0x10038DB0; ranura 0 de la vtable, 0x10038E60 (destructor con borrado).
    virtual ~CLineParser();

    // 0x10039090 (fila en ecx, this en edi): copia la fila con su CRLF en m_pLine y deja el
    // cursor al principio. Devuelve los bytes copiados (CRLF incluido) o 0 si pszLine está al
    // final del texto.
    size_t SetLine(const char* pszLine);
    // 0x100390E0: añade cada columna de la fila a m_mapColumn.
    void Parse();
    // 0x100392C0 (this en edi): copia la columna siguiente en m_pToken; false si la fila se acabó.
    bool NextToken();
    // 0x10039290 (this en edi): vacía las columnas y anula el cursor.
    void Clear();

    char* m_pCursor;            // +4   columna siguiente dentro de m_pLine; NULL al acabar
    char* m_pLine;              // +8   copia de la fila (1 MB)
    char* m_pToken;             // +12  última columna leída (1 MB)
    ColumnMap m_mapColumn;      // +16
};
