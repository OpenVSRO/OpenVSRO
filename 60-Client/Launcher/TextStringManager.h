#pragma once

#include "BSLib/PoolStl.h"

class IFileManager;

// Text table of the launcher (vftable 0x49574c, 0x54 bytes): the strings of
// server_dep\<client>\TextData\textuisystem.txt in the column of the client's language, by key.
// The one object is g_TextStringManager.
class CTextStringManager
{
public:
    typedef LHashMap<LString, LString>::Type TextMap;

    // 0x448e70
    CTextStringManager();
    // 0x448980 (deleting 0x448da0)
    virtual ~CTextStringManager();

    // 0x449590: reads the UTF-16 table pszPath (from pMedia, or from the disk when pMedia is
    // NULL). Lines whose first column is 1 add key (second column) -> text of the language
    // column nLanguage (g_nLanguage); the first text of a key is kept.
    void Load(const char* pszPath, int nLanguage, IFileManager* pMedia);

    // 0x448f40: the text of pszKey; an empty string when pszKey is NULL or unknown.
    const LString& GetText(const char* pszKey);
    // 0x448ee0: the text of strKey; an empty string when strKey is empty or unknown.
    const LString& GetText(const LString& strKey);

    // 0x447f00: pszText, without its first and last character when it contains a line feed and
    // starts with '"' (the quotes of a multi-line text). Does not use the object.
    LString ConvertText(const char* pszText);

protected:
    TextMap                             m_mapText;      // +4
    // Constructed and destroyed only; its types are not known (8-byte elements).
    LHashMap<DWORD, DWORD>::Type        m_map2C;        // +2C
};

// 0x4b8fb0 (static initialiser 0x490c70, destructor 0x4912b0 registered with atexit)
extern CTextStringManager g_TextStringManager;
