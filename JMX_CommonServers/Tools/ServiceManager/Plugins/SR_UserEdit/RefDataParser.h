#pragma once

#include <windows.h>

// Lectura de los archivos de texto de SR_GameRefData (exportaciones del cliente: UTF-16 con BOM,
// columnas separadas por tabuladores, filas terminadas en CRLF).

// 0x10051770 (archivo en eax): lee el archivo entero, salta la BOM y lo convierte a la página
// de códigos ANSI. Devuelve un texto nuevo (new[], terminado en 0) o NULL si el archivo no se
// abre o la conversión da 0 caracteres. Lo libera quien lo pide (delete[]).
char* RefData_LoadTextFile(const char* pszFile);

// 0x10051980 (origen en ecx, destino en esi): copia en pszToken la columna que empieza en pszSrc
// hasta el tabulador o el CRLF siguiente y devuelve dónde empieza la siguiente (después del
// tabulador o del CRLF), o NULL si el texto se acaba ahí o pszSrc ya estaba al final.
char* RefData_ReadToken(char* pszSrc, char* pszToken);

// CRefDataParser (vtable 0x100BBF44, 16 bytes): lector de columnas sueltas. No distingue filas:
// cada Get* toma la columna siguiente del archivo, sea de la misma fila o de la siguiente. Lo
// usan las lecturas de los registros (Ref*::Read) y las listas de archivos (ItemData.txt...).
class CRefDataParser
{
public:
    // 0x10039350. m_pCursor queda sin iniciar hasta Open.
    CRefDataParser();
    // 0x10039390; ranura 0 de la vtable, 0x10039370 (destructor con borrado).
    virtual ~CRefDataParser();

    // 0x100393C0 (this en esi, archivo en eax): carga el archivo; false si no se pudo.
    bool Open(const char* pszFile);
    // 0x100393E0 (this en eax): libera el texto del archivo (sin poner el puntero a NULL).
    void Close();
    // 0x100393F0 (this en edi): copia la columna siguiente en m_pToken; false si no hay archivo
    // o ya no quedan columnas.
    bool Next();
    // 0x10039410: la columna siguiente como texto; "" y *pbOk = false si no queda ninguna.
    const char* GetString(bool* pbOk);
    // 0x10039430: la columna siguiente con atol; 0 y *pbOk = false si no queda ninguna.
    int GetInt(bool* pbOk);
    // 0x10039460: la columna siguiente con _atoi64; 0 y *pbOk = false si no queda ninguna. El
    // original no la llama.
    __int64 GetInt64(bool* pbOk);
    // 0x10039490: la columna siguiente con atof, recortada a float; 0 y *pbOk = false si no queda
    // ninguna.
    float GetFloat(bool* pbOk);

    char* m_pBuffer;            // +4   texto del archivo (RefData_LoadTextFile)
    char* m_pCursor;            // +8   inicio de la columna siguiente; NULL al acabar
    char* m_pToken;             // +12  última columna leída (1 MB)
};

// Tamaño de los búferes de línea y de columna de los lectores (operator new(0x100000)).
enum { REFDATA_PARSER_BUFFER_SIZE = 0x100000 };
