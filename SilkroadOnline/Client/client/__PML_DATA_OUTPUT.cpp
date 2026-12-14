#include "__PML_DATA_OUTPUT.h"

#include <intrin.h>           // __debugbreak
#include "BSLib/BSDebug.h"    // BSAssertDialog (0x49E490)
#include "PMLTagPools.h"

// 0x9B6B70
void __PML_DATA_OUTPUT::ClearTags()
{
    for (LList<__PML_TAG_BASIC*>::Type::iterator it = m_listTags.begin(); it != m_listTags.end(); ++it)
    {
        __PML_TAG_BASIC* pTag = *it;
        if (!pTag)
            continue;
        switch (pTag->m_btType)
        {
        case 0:
            g_pmlBasicTagPool.Delete(pTag);
            break;
        case 1:
            g_pmlStringTagPool.Delete(static_cast<__PML_TAG_STRING*>(pTag));
            break;
        case 2:
        {
            __PML_TAG_COMMAND* pCommand = static_cast<__PML_TAG_COMMAND*>(pTag);
            switch (pCommand->m_btKind)
            {
            case 0:
                g_pmlCommandTagPool.Delete(pCommand);
                break;
            case 1:
                g_pmlImageTagPool.Delete(static_cast<__PML_TAG_IMAGE*>(pCommand));
                break;
            case 2:
                g_pmlLayerTagPool.Delete(static_cast<__PML_TAG_LAYER*>(pCommand));
                break;
            default:
                if (!BSAssertDialog(51, "D:\\vss-od\\Silkroad\\Client\\client\\PMLTag.cpp", "FALSE"))
                    __debugbreak();
                break;
            }
            break;
        }
        default:
            if (!BSAssertDialog(56, "D:\\vss-od\\Silkroad\\Client\\client\\PMLTag.cpp", "FALSE"))
                __debugbreak();
            break;
        }
    }
    m_listTags.clear();
    m_mapTables.clear();
}

// 0x9B65A0
SPMLTableInfo* __PML_DATA_OUTPUT::FindTable(DWORD dwKey)
{
    LMap<DWORD, SPMLTableInfo>::Type::iterator it = m_mapTables.find(dwKey);
    return it == m_mapTables.end() ? NULL : &it->second;
}

// 0x9B6540
const SPMLTableInfo* __PML_DATA_OUTPUT::FindTable(DWORD dwKey) const
{
    LMap<DWORD, SPMLTableInfo>::Type::const_iterator it = m_mapTables.find(dwKey);
    return it == m_mapTables.end() ? NULL : &it->second;
}
