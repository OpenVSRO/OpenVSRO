#include "client/CIFTSection.h"
#include "client/IFTText.h"             // ReadLine, WriteText

#include <stdio.h>      // sprintf_s
#include <string.h>     // strcmp, strchr, strlen

// 0xB3E5F0
CIFTSection::CIFTSection()
    : m_varRect(IFT_VECTOR4, 0)
    , m_varFloat(IFT_FLOAT, 0)
    , m_pFirstControl(NULL)
    , m_pLastControl(NULL)
{
    // m_strName and m_mapControls construct themselves. The two SIFTVariable members allocate their
    // pool elements (uninitialised); the ctor then zeroes them (quirk 9).
    Vector4* pRect = m_varRect.GetVector4();
    pRect->x = 0.0f;
    pRect->y = 0.0f;
    pRect->z = 0.0f;
    pRect->w = 0.0f;
    *m_varFloat.GetFloat() = 0.0f;
}

// 0xB3E3A0: delete every child control, then the map / SIFTVariable members / name tear themselves
// down. (quirk 1: m_pFirstControl/m_pLastControl are not reset.)
CIFTSection::~CIFTSection()
{
    for (LMap<LString, CIFTControl*>::Type::iterator it = m_mapControls.begin();
         it != m_mapControls.end(); ++it)
    {
        delete it->second;
    }
}

// slot 0 (0xB3DCB0): names in tail-to-head order (quirk 4).
void CIFTSection::GetControlNames(LList<LString>::Type* pOut)
{
    pOut->clear();
    for (CIFTControl* pControl = m_pLastControl; pControl; pControl = pControl->m_pPrev)
        pOut->push_back(pControl->m_strName);
}

// slot 1 (0xB3DA20)
IInterfaceControl* CIFTSection::FindControl(const LString& strName)
{
    LMap<LString, CIFTControl*>::Type::iterator it = m_mapControls.find(strName);
    if (it == m_mapControls.end())
        return NULL;
    return it->second;
}

// 0xB3D7C0
CIFTControl* CIFTSection::FindControlByName(const char* pszName)
{
    if (!pszName)
        return NULL;
    LString strKey(pszName);
    LMap<LString, CIFTControl*>::Type::iterator it = m_mapControls.find(strKey);
    if (it == m_mapControls.end())
        return NULL;
    return it->second;
}

// 0xB3DEA0
CIFTControl* CIFTSection::AddControl(const char* pszName)
{
    if (!pszName)
        return NULL;
    LString strKey(pszName);
    if (m_mapControls.find(strKey) != m_mapControls.end())
        return NULL;                                    // duplicate name

    CIFTControl* pControl = new CIFTControl();
    pControl->m_pParent = this;
    pControl->m_strName = strKey;                        // IInterfaceControl::m_strName
    m_mapControls[strKey] = pControl;

    if (!m_pFirstControl)
    {
        m_pFirstControl = pControl;
    }
    else
    {
        m_pLastControl->m_pNext = pControl;
        pControl->m_pPrev = m_pLastControl;
    }
    m_pLastControl = pControl;
    return pControl;
}

// 0xB3E4D0: the control lines carry one leading tab. A line without ':' is skipped, and the body of
// a duplicate control name is read into a control that is dropped (the original writes through the
// NULLs).
int CIFTSection::ReadFromFile(IFileManager* pFileManager, HANDLE hFile)
{
    char szLine[0x400];
    if (ReadLine(pFileManager, hFile, szLine))
    {
        while (strcmp(szLine, "{") != 0 && ReadLine(pFileManager, hFile, szLine))
            ;
    }

    int nResult;
    while ((nResult = ReadLine(pFileManager, hFile, szLine)) != 0)
    {
        if (!szLine[0])
            continue;
        if (strcmp(szLine, "}") == 0)
            return nResult;

        char* pszName = szLine + 1;
        char* pszTypeName = strchr(pszName, ':');
        if (!pszTypeName)
            continue;
        *pszTypeName++ = 0;
        CIFTControl* pControl = AddControl(pszName);
        if (!pControl)
        {
            CIFTControl duplicate;              // AddControl returns NULL for a duplicate name
            duplicate.ReadFromFile(pFileManager, hFile);
            continue;
        }
        pControl->m_strTypeName.assign(pszTypeName, strlen(pszTypeName));
        pControl->ReadFromFile(pFileManager, hFile);
    }
    return nResult;
}

// 0xB3C770
int CIFTSection::WriteToFile(IFileManager* pFileManager, HANDLE hFile)
{
    char szLine[0x400];
    {
        LString strFloat = m_varFloat.ToQuotedString();
        LString strRect = m_varRect.ToQuotedString();
        sprintf_s(szLine, 0x400, "\r\nSection = %s,%s,%s\r\n{\r\n", m_strName.c_str(), strRect.c_str(),
                  strFloat.c_str());
    }
    WriteText(pFileManager, hFile, szLine);

    for (CIFTControl* pControl = m_pFirstControl; pControl; pControl = pControl->m_pNext)
        pControl->WriteToFile(pFileManager, hFile);

    sprintf_s(szLine, 0x400, "}\r\n");
    return WriteText(pFileManager, hFile, szLine);
}
