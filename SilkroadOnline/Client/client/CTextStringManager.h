#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"    // LString / LWString / LHashMap

class IFileManager;

// STextStringEntry (0x10; no RTTI, name ours): where a text of the UI text table lies in its file.
// The text itself is read on first use (CTextStringManager::ReadTextEntry).
struct STextStringEntry
{
    HANDLE      hFile;          // +00 the open text table (never closed)
    DWORD       dwOffset;       // +04 byte offset of the text column in the file
    DWORD       dwSize;         // +08 its size in bytes
    LWString*   pText;          // +0C NULL until read; from the text pool (0xEEDE38)
};

// CTextStringManager (RTTI .?AVCTextStringManager@@, vftable 0xDDF368, TextStringManager.cpp): the UI
// text table. LoadTextStrings indexes the text tables of the media pack (key -> file position); a
// text is read from its file the first time GetTextEntry asks for it. LoadDefineStrings keeps the
// numbered strings of resinfo\stringtext.txt in memory. The one instance is the static object at
// 0x00EEDE90 (constructed by 0xD75C80, destroyed at exit by 0xD7CC70). sizeof 0x60.
class CTextStringManager
{
public:
    // 0x8CA6A0
    CTextStringManager();
    // 0x8CA720 (body; scalar deleting destructor 0x8CB3A0): frees the read buffer and the texts read.
    virtual ~CTextStringManager();

    // 0x8C9B20 (index name GetTextEntry): the text of strKey (read on first use); the shared empty
    // text when the key is empty or missing.
    const LWString* GetTextEntry(const LString& strKey);
    // 0x8C9C30: GetTextEntry of the wide key pszKey (converted to the narrow key).
    const LWString* GetText(const wchar_t* pszKey);
    // 0x8C9BB0 (index name GetTextByAnsiKey): GetTextEntry of the wide key strKey (converted to the
    // narrow key); the name keys of the data records.
    const LWString* GetText(const LWString& strKey);
    // 0x8CAC30: index the text table pszPath of the pack pFM. dwLanguage selects the text column;
    // nPreferredLanguage (when not -1) is tried first. With bFileList the file is a list of table
    // names (relative to its own folder) loaded one by one. The original returns no value.
    char LoadTextStrings(const char* pszPath, DWORD dwLanguage, IFileManager* pFM, int nPreferredLanguage,
                         int bFileList);
    // 0x8CA8F0: load the numbered strings of the table pszPath ("id<TAB or ,>text" lines).
    char LoadDefineStrings(const char* pszPath, IFileManager* pFM);

private:
    typedef LHashMap<DWORD, char*>::Type                DefineStringMap;
    typedef LHashMap<LString, STextStringEntry>::Type   TextEntryMap;

    // 0x8C7020: read the text of pEntry from its file (once). Always TRUE.
    BOOL ReadTextEntry(STextStringEntry* pEntry);

    CTextStringManager(const CTextStringManager&);              // not defined
    CTextStringManager& operator=(const CTextStringManager&);   // not defined

    DefineStringMap     m_DefineStrings;        // +04 id -> string (in g_TextDefineStringBuf)
    TextEntryMap        m_mapTextEntry;         // +2C key -> file position / text
    IFileManager*       m_pSeekIFileMgr;        // +54 the pack every text table came from
    wchar_t*            m_pReadBuffer;          // +58 ReadTextEntry's file buffer
    DWORD               m_nReadBufferChars;     // +5C its capacity in characters
};

// 0x00EEDE90: the UI text table.
extern CTextStringManager g_TextStringManager;

// Shorthands for the lookups the windows make all the time.
inline const wchar_t* Text(const wchar_t* pszKey)
{
    return g_TextStringManager.GetText(pszKey)->c_str();
}

inline const wchar_t* Text(const LWString& strKey)
{
    return g_TextStringManager.GetText(strKey)->c_str();
}

inline const LWString* TextPtr(const wchar_t* pszKey)
{
    return g_TextStringManager.GetText(pszKey);
}

inline const LWString& TextRef(const wchar_t* pszKey)
{
    return *g_TextStringManager.GetText(pszKey);
}
