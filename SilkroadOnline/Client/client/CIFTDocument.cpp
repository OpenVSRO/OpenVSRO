#include "client/CIFTDocument.h"
#include "GFXFileManager/FileManager.h"   // IFileManager (ported): Open(11)/Close(17)/Write(19)
#include "client/IFTText.h"               // ReadLine (0xB37C40)

#include <windows.h>
#include <stdio.h>    // sprintf_s
#include <string.h>   // strncmp, strchr, strlen


// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xB39D30
CIFTDocument::CIFTDocument()
{
    // The vftable and the empty m_mapSections (sentinel head, size 0) are compiler-constructed here,
    // matching the original's inlined std::map default construction.
}

// 0xB39CA0 (reached from the slot-0 deleting thunk 0xB39D70, which the compiler generates).
CIFTDocument::~CIFTDocument()
{
    ClearSections();
    // m_mapSections tears itself down here (erase every node, free the sentinel head) -- the original's
    // inlined std::map destructor.
}

// ------------------------------------------------------------------------------------------------
// Section table
// ------------------------------------------------------------------------------------------------

// slot 1 (0xB399B0)
CIFTSection* CIFTDocument::CreateSection(const char* pszName)
{
    // Replace an existing section of the same name (through the virtual RemoveSection).
    if (FindSectionByName(pszName))
        RemoveSection(pszName);

    // quirk: the original does not null-check this allocation and then writes the section name through
    // (section + 4), so an out-of-memory new corrupts NULL+4.
    CIFTSection* pSection = new CIFTSection();
    pSection->m_strName = pszName;            // LString::assign(const char*)
    m_mapSections[pszName] = pSection;        // std::map::operator[]
    return pSection;
}

// slot 2 (0xB39500)
CIFTSection* CIFTDocument::FindSection(const LString& strName)
{
    LMap<LString, CIFTSection*>::Type::iterator it = m_mapSections.find(strName);
    if (it == m_mapSections.end())
        return NULL;
    return it->second;
}

// slot 3 (0xB39AC0): re-key a section. quirk: renaming onto an existing name overwrites that section's
// map entry without deleting it (leak); the original also returns uninitialised eax (declared void).
void CIFTDocument::RenameSection(const char* pszOldName, const char* pszNewName)
{
    LString strOldName(pszOldName);
    LMap<LString, CIFTSection*>::Type::iterator it = m_mapSections.find(strOldName);
    if (it == m_mapSections.end())
        return;

    CIFTSection* pSection = it->second;
    m_mapSections.erase(it);
    pSection->m_strName = pszNewName;
    m_mapSections[pSection->m_strName] = pSection;
}

// slot 4 (0xB393E0)
void CIFTDocument::RemoveSection(const char* pszName)
{
    LString strName(pszName);
    LMap<LString, CIFTSection*>::Type::iterator it = m_mapSections.find(strName);
    if (it == m_mapSections.end())
        return;

    delete it->second;          // CIFTSection virtual deleting dtor
    m_mapSections.erase(it);
}

// slot 5 (0xB390F0)
void CIFTDocument::ClearSections()
{
    for (LMap<LString, CIFTSection*>::Type::iterator it = m_mapSections.begin();
         it != m_mapSections.end(); ++it)
    {
        if (it->second)
            delete it->second;
    }
    m_mapSections.clear();
}

// slot 6 (0xB39790)
void CIFTDocument::GetSectionNames(LList<LString>::Type* pOut)
{
    pOut->clear();
    for (LMap<LString, CIFTSection*>::Type::iterator it = m_mapSections.begin();
         it != m_mapSections.end(); ++it)
    {
        pOut->push_back(it->first);     // key order
    }
}

// 0xB392D0 (non-virtual)
CIFTSection* CIFTDocument::FindSectionByName(const char* pszName)
{
    if (!pszName)
        return NULL;
    LString strName(pszName);
    LMap<LString, CIFTSection*>::Type::iterator it = m_mapSections.find(strName);
    if (it == m_mapSections.end())
        return NULL;
    return it->second;
}

// ------------------------------------------------------------------------------------------------
// Serialisation
// ------------------------------------------------------------------------------------------------

// 0xB39180: write the whole document. The file manager path and the raw Win32 path are the two arms of
// the original. Every Write / WriteToFile result is ignored (quirk).
char CIFTDocument::SaveToFile(IFileManager* pFileManager, const char* pszFileName)
{
    HANDLE hFile;
    if (pFileManager)
        hFile = pFileManager->Open(pszFileName, GENERIC_WRITE, 0);       // slot 11
    else
        hFile = CreateFileA(pszFileName, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return 0;

    char szHeader[0x400];
    sprintf_s(szHeader, sizeof(szHeader), "Interface Text\r\n\r\n");
    const DWORD cchHeader = static_cast<DWORD>(strlen(szHeader));
    DWORD dwWritten;
    if (pFileManager)
        pFileManager->Write(hFile, szHeader, cchHeader, &dwWritten);     // slot 19
    else
        WriteFile(hFile, szHeader, cchHeader, &dwWritten, NULL);

    for (LMap<LString, CIFTSection*>::Type::iterator it = m_mapSections.begin();
         it != m_mapSections.end(); ++it)
    {
        it->second->WriteToFile(pFileManager, hFile);
    }

    if (pFileManager)
        pFileManager->Close(hFile);                                      // slot 17
    else
        CloseHandle(hFile);
    return 1;
}

// 0xB37E80: parse the .ift text file into sections.
char CIFTDocument::LoadFromFile(IFileManager* pFileManager, const char* pszFileName)
{
    ClearSections();        // virtual slot 5

    HANDLE hFile;
    if (pFileManager)
        hFile = pFileManager->Open(pszFileName, GENERIC_READ, 0);        // slot 11
    else
        hFile = CreateFileA(pszFileName, GENERIC_READ, 0, NULL, OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return 0;

    char szLine[0x400];

    // Phase 1: skip anything before the "Interface Text" header line.
    ReadLine(pFileManager, hFile, szLine);
    while (strncmp(szLine, "Interface Text", 14) != 0)
    {
        if (!ReadLine(pFileManager, hFile, szLine))
            break;          // end of file before the header
    }

    // Phase 2: each "Section = <name>,<...>" line opens a section whose body follows.
    while (ReadLine(pFileManager, hFile, szLine))
    {
        if (strncmp(szLine, "Section = ", 10) != 0)
            continue;

        char* pszSectionName = szLine + 10;
        // A "Section = " line without a comma is skipped (the original writes through NULL).
        char* pszComma = strchr(pszSectionName, ',');
        if (!pszComma)
            continue;
        *pszComma = 0;

        CIFTSection* pSection = CreateSection(pszSectionName);           // virtual slot 1

        // The quoted RECT and FLOAT values after the section name.
        char* pszRest = pSection->m_varRect.ReadQuotedValue(pszComma + 1);
        pSection->m_varFloat.ReadQuotedValue(pszRest);

        pSection->ReadFromFile(pFileManager, hFile);
    }

    if (pFileManager)
        pFileManager->Close(hFile);                                      // slot 17
    else
        CloseHandle(hFile);
    return 1;
}
