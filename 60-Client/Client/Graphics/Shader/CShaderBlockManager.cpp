#include "CShaderBlockManager.h"

#include <string.h>   // strlen

// 0xC595E0
CShaderBlockManager::CShaderBlockManager()
{
    // vptr install is compiler-emitted; m_blocks and m_str default-construct empty.
}

// 0xC594C0 (slot 0)
CShaderBlockManager::~CShaderBlockManager()
{
    Clear();
    // m_blocks and m_str then tear themselves down.
}

// 0xC57AA0
void CShaderBlockManager::Clear()
{
    for ( BlockMap::iterator it = m_blocks.begin(); it != m_blocks.end(); ++it )
    {
        if ( it->second )
            delete it->second;     // CShaderBlock vslot 0 scalar deleting dtor (flag 1 -> free)
    }
    m_blocks.clear();
    m_str.clear();
}

// 0xC57B50
BOOL CShaderBlockManager::ResolveDefines(const LString* pText, LString* pOut)
{
    if ( pText->empty() )
        return FALSE;
    const LString strDefine("#define ", 8);
    const LString strEol("\r\n", 2);
    size_t nPos = 0;
    for ( ;; )
    {
        const size_t nDefine = pText->find(strDefine.c_str(), nPos, strDefine.size());
        if ( nDefine == LString::npos )
            return TRUE;
        size_t nEnd = pText->find(strEol.c_str(), nDefine, strEol.size());
        if ( nEnd == LString::npos )
            nEnd = pText->size();
        nPos = nEnd;
        const LString strName = pText->substr(nDefine + strDefine.size(), nEnd - strDefine.size() - nDefine);
        // the first block that defines the name
        const char* pszValue = NULL;
        for ( BlockMap::iterator it = m_blocks.begin(); it != m_blocks.end() && !pszValue; ++it )
            pszValue = it->second->FindParameter(strName);
        if ( !pszValue )
            return FALSE;
        pOut->append(pszValue, strlen(pszValue));
        pOut->append(strEol, 0, LString::npos);
    }
}

// 0xC58010
BOOL CShaderBlockManager::ExtractSectionByName(const LString* pName, LString* pOut)
{
    pOut->clear();
    if (pName->size() == 0)
        return FALSE;

    LString strMarker("##", 2);
    strMarker.append(*pName, 0, LString::npos);

    int nMarker = (int)m_str.find(strMarker.c_str(), 0, strMarker.size());
    if (nMarker < 0)
        return FALSE;

    int nOpen = (int)m_str.find("{", nMarker, 1);
    if (nOpen < 0)
        return FALSE;
    int nClose = (int)m_str.find("}", nOpen, 1);
    if (nClose < 0)
        return FALSE;

    LString strSection = m_str.substr(nOpen + 1, nClose - nOpen - 1);
    return ResolveDefines(&strSection, pOut);
}

// 0xC59650
CShaderBlock* CShaderBlockManager::GetOrLoadShaderBlock(IFileManager* pFileManager, const LString* pPath)
{
    BlockMap::iterator it = m_blocks.find(*pPath);   // 0xC56DC0
    if (it != m_blocks.end())
        return it->second;

    CShaderBlock* pBlock = new CShaderBlock;   // 0x2C bytes, ctor 0xC59570
    if (!pBlock->LoadFromFile(pFileManager, pPath))   // 0xC58C70
    {
        delete pBlock;   // slot 0 with the delete flag
        return NULL;
    }
    m_blocks.insert(BlockMap::value_type(*pPath, pBlock));   // 0xC58B00
    return pBlock;
}
