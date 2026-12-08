#include "CShaderBlock.h"

#include <stdlib.h>   // free (the parameter values are raw operator-new'd C strings)
#include <string.h>   // memcpy, strlen
#include "GFXFileManager/FileManager.h"   // IFileManager

// 0xC59570
CShaderBlock::CShaderBlock()
{
    // vptr install is compiler-emitted; m_params and m_str default-construct empty.
}

// 0xC593A0 (slot 0)
CShaderBlock::~CShaderBlock()
{
    Clear();
    // m_params and m_str then tear themselves down (pool-free their nodes/buffer).
}

// 0xC57A00
void CShaderBlock::Clear()
{
    for ( ParamMap::iterator it = m_params.begin(); it != m_params.end(); ++it )
        free(it->second);     // the value string was allocated with operator new (a malloc wrapper)
    m_params.clear();
    m_str.clear();
}

// 0xC56F40
const char* CShaderBlock::FindParameter(const LString& name)
{
    ParamMap::iterator it = m_params.find(name);
    if ( it == m_params.end() )
        return 0;
    return it->second;
}

// 0xC58C70
BOOL CShaderBlock::LoadFromFile(IFileManager* pFileManager, const LString* pPath)
{
    Clear();
    m_str.assign(*pPath, 0, LString::npos);
    HANDLE hFile = pFileManager->Open(pPath->c_str(), GENERIC_READ, 0);
    if ( hFile == INVALID_HANDLE_VALUE )
        return FALSE;
    const DWORD dwSize = pFileManager->GetFileSize(hFile, NULL);
    char* pszText = static_cast<char*>(::operator new(dwSize + 1));
    DWORD dwRead;
    pFileManager->Read(hFile, pszText, dwSize, &dwRead);
    pFileManager->Close(hFile);
    pszText[dwSize] = 0;
    const LString strSource(pszText, strlen(pszText));
    free(pszText);   // operator new maps to malloc in this CRT

    const LString strIfdef("#ifdef ", 7);
    const LString strEndif("#endif", 6);
    const LString strEol("\r\n", 2);
    LString strName;
    size_t nPos = 0;
    for ( ;; )
    {
        const size_t nIfdef = strSource.find(strIfdef.c_str(), nPos, strIfdef.size());
        if ( nIfdef == LString::npos )
            return TRUE;
        const size_t nEol = strSource.find(strEol.c_str(), nIfdef, strEol.size());
        if ( nEol == LString::npos )
            return FALSE;
        strName.assign(strSource.substr(nIfdef + strIfdef.size(), nEol - strIfdef.size() - nIfdef), 0,
                       LString::npos);
        if ( m_params.find(strName) != m_params.end() )
            return FALSE;   // a name repeats
        const size_t nText = nEol + strEol.size();
        const size_t nEndif = strSource.find(strEndif.c_str(), nText, strEndif.size());
        nPos = nEndif;
        if ( nEndif == LString::npos || (int)(nEndif - nText) <= 0 )
            return FALSE;
        const size_t nLength = nEndif - nText;
        char* pszValue = static_cast<char*>(::operator new(nLength + 1));   // freed by Clear
        pszValue[nLength] = 0;
        memcpy(pszValue, strSource.substr(nText, nLength).c_str(), nLength);
        m_params.insert(ParamMap::value_type(strName, pszValue));
    }
}
