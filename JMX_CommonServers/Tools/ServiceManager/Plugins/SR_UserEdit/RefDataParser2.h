#pragma once

#include "LineParser.h"

// CRefDataParser2 (vtable 0x100BBF3C, 44 bytes): lector por filas de los archivos de textos de
// SR_GameRefData (TextDataName.txt, TextUISystem.txt, TextQuest.txt). Cada ReadLine parte la
// fila siguiente en columnas con su CLineParser.
class CRefDataParser2
{
public:
    // 0x10038ED0
    CRefDataParser2();
    // 0x10038F40; ranura 0 de la vtable, 0x10038FC0 (destructor con borrado).
    virtual ~CRefDataParser2();

    // 0x100392E0 (this en esi, archivo en eax): carga el archivo; false si no se pudo.
    bool Open(const char* pszFile);
    // 0x10039300 (this en eax): libera el texto del archivo (sin poner el puntero a NULL).
    void Close();
    // 0x10039310 (this en esi): parte la fila siguiente; sus columnas, o NULL al final del texto.
    CLineParser::ColumnMap* ReadLine();
    // 0x10039340 (this en eax): vacía las columnas de la última fila.
    void ClearLine();

    CLineParser m_line;         // +4
    char* m_pBuffer;            // +32  texto del archivo (RefData_LoadTextFile)
    char* m_pCursor;            // +36  inicio de la fila siguiente
    char* m_pReserved;          // +40  búfer de 1 MB que solo se reserva y se libera
};
