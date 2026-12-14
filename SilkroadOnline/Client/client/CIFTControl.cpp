#include "client/CIFTControl.h"
#include "client/IFTText.h"             // ReadLine, FindInterfaceTypeByName, WriteText, g_aszIFTTypeName

#include <stdio.h>      // sprintf_s
#include <string.h>     // strcmp, strchr

// 0xB3C020
CIFTControl::CIFTControl()
    : m_pNext(NULL)
    , m_pPrev(NULL)
{
    // The two base strings and the variable map construct themselves. The three fixed variables are
    // defined and cached. m_pParent is left uninitialised (AddControl sets it; quirk 2).
    m_pRect       = SetVariable("Rect", IFT_VECTOR4, NULL);
    m_pColor      = SetVariable("Color", IFT_DWORD, NULL);
    m_pSubSection = SetVariable("SubSection", IFT_STRING, NULL);
}

// 0xB3BE60: unlink from the sibling list, then the map and base strings tear themselves down.
// (quirk 1: the owning section's first/last child pointers are not updated here.)
CIFTControl::~CIFTControl()
{
    if (m_pNext)
        m_pNext->m_pPrev = m_pPrev;
    if (m_pPrev)
        m_pPrev->m_pNext = m_pNext;
}

// slot 0 (0xB3BF00)
Vector4* CIFTControl::GetRect()
{
    return m_pRect->GetVector4();
}

// slot 1 (0xB3BF10)
unsigned long* CIFTControl::GetColor()
{
    return m_pColor->GetColor();
}

// slot 2 (0xB3BF20)
LString* CIFTControl::GetSubSection()
{
    return m_pSubSection->GetString();
}

// slot 3 (0xB3B920)
void CIFTControl::GetVariableNames(LList<LString>::Type* pOut)
{
    pOut->clear();
    for (LMap<LString, SIFTVariable>::Type::iterator it = m_mapVariables.begin();
         it != m_mapVariables.end(); ++it)
    {
        pOut->push_back(it->first);
    }
}

// slot 4 (0xB3B750)
IInterfaceVariable* CIFTControl::FindVariable(const LString& strName)
{
    LMap<LString, SIFTVariable>::Type::iterator it = m_mapVariables.find(strName);
    if (it == m_mapVariables.end())
        return NULL;
    return &it->second;
}

// 0xB3BF30
SIFTVariable* CIFTControl::SetVariable(const char* pszName, int nType, const char* pszValue)
{
    LString strKey(pszName);
    SIFTVariable* pVar = &m_mapVariables[strKey];       // creates SIFTVariable(-1,0) if absent
    pVar->SetType(nType);                               // 0xB36380 (quirk 3: retypes/resets)
    pVar->SetFromString(pszValue);                      // 0xB367B0
    return pVar;
}

// 0xB3B640
SIFTVariable* CIFTControl::FindVariableByName(const char* pszName)
{
    if (!pszName)
        return NULL;
    LString strKey(pszName);
    LMap<LString, SIFTVariable>::Type::iterator it = m_mapVariables.find(strKey);
    if (it == m_mapVariables.end())
        return NULL;
    return &it->second;
}

// 0xB3C110: the lines carry two leading tabs. A line without '=' or ',' is skipped and the "\t{"
// search stops at the end of the file (the original writes through NULL and searches on forever).
int CIFTControl::ReadFromFile(IFileManager* pFileManager, HANDLE hFile)
{
    char szLine[0x400];
    do
    {
        if (!ReadLine(pFileManager, hFile, szLine))
            return 0;
    }
    while (strcmp(szLine, "\t{") != 0);

    int nResult;
    while ((nResult = ReadLine(pFileManager, hFile, szLine)) != 0)
    {
        if (!szLine[0])
            continue;
        if (strcmp(szLine, "\t}") == 0)
            return nResult;

        char* pszName = szLine + 2;
        char* pszType = strchr(pszName, '=');
        if (!pszType)
            continue;
        *pszType++ = 0;
        char* pszValue = strchr(pszType, ',');
        if (!pszValue)
            continue;
        *pszValue++ = 0;

        SIFTVariable* pVar = SetVariable(pszName, FindInterfaceTypeByName(pszType), NULL);
        pVar->ReadQuotedValue(pszValue);
        if (strcmp("Rect", pszName) == 0)
            m_pRect = pVar;
        else if (strcmp("Color", pszName) == 0)
            m_pColor = pVar;
        else if (strcmp("SubSection", pszName) == 0)
            m_pSubSection = pVar;
    }
    return nResult;
}

// 0xB3B270
int CIFTControl::WriteToFile(IFileManager* pFileManager, HANDLE hFile)
{
    char szLine[0x400];
    sprintf_s(szLine, 0x400, "\t%s:%s\r\n\t{\r\n", m_strName.c_str(), m_strTypeName.c_str());
    WriteText(pFileManager, hFile, szLine);

    for (LMap<LString, SIFTVariable>::Type::iterator it = m_mapVariables.begin();
         it != m_mapVariables.end(); ++it)
    {
        SIFTVariable& var = it->second;
        LString strValue = var.ToQuotedString();
        // An out-of-range type tag indexes past the name table (as in the original).
        sprintf_s(szLine, 0x400, "\t\t%s=%s,%s\r\n", var.m_strName.c_str(), g_aszIFTTypeName[var.m_nType],
                  strValue.c_str());
        WriteText(pFileManager, hFile, szLine);
    }

    sprintf_s(szLine, 0x400, "\t}\r\n");
    return WriteText(pFileManager, hFile, szLine);
}
