#include "CGhachaItemSetData.h"
#include "CGachaFreeParam.h"

#include <new>                                      // operator new
#include "gfx/gfxmainframe/StringProcessW.h"        // CStringProcessW (ReadInt / ReadToken)
#include "gfx/gfxmainframe/StringSeparatorsW.h"     // STRING_SEPARATORS_W
#include "StringConvert.h"                          // WideToLString

// 0x7444B0
CGhachaItemSetData::CGhachaItemSetData()
{
    // m_vecStrings default-constructs first (member init): the VC8 std::vector ctor sets first/last/end
    // at +0x34/+0x38/+0x3C and deliberately leaves the proxy word at +0x30 untouched - byte-identical
    // to the original, which also zeroes only field34/38/3C. The scalar fields follow.
    m_state04 = 0;
    m_result05 = 0;
    m_token08 = 0;
    m_word0C = 0;
    m_dword10 = 0;
    m_dword14 = 0;
    m_pFreeParam = NULL;
}

// 0x743930
CGhachaItemSetData::~CGhachaItemSetData()
{
    delete m_pFreeParam;
    // The vftable reset and the m_vecStrings member dtor are compiler-emitted. The member dtor is the
    // original's 0x4EAB10 teardown: destroy each LWString (0x4E9FC0) and pool-free the element buffer.
}

// 0x744BD0
BYTE CGhachaItemSetData::ReadItemCategoryRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    if (!(BYTE)pLine->ReadInt(NULL, true))
        return 0;
    m_result05 = (BYTE)pLine->ReadInt(NULL, true);
    m_token08  = (DWORD)pLine->ReadInt(NULL, true);
    m_word0C   = (WORD)pLine->ReadInt(NULL, true);
    m_dword10  = (DWORD)pLine->ReadInt(NULL, true);
    m_dword14  = (DWORD)pLine->ReadInt(NULL, true);
    pLine->ReadInt(NULL, true);                              // the column is not kept

    m_vecStrings.clear();
    // operator new(sizeof CGachaFreeParam) + its constructor; NULL on a failed allocation. The object
    // of a previous row is released first.
    delete m_pFreeParam;
    void* pBlock = operator new(sizeof(CGachaFreeParam));
    m_pFreeParam = NULL;
    if (pBlock)
        m_pFreeParam = new (pBlock) CGachaFreeParam();

    for (int i = 0; i < 4; ++i)
    {
        m_anSlotKind[i] = pLine->ReadInt(NULL, true);
        LWString strText;
        pLine->ReadToken(&strText, pSeparators, true, false);
        m_vecStrings.push_back(strText);
        if (m_anSlotKind[i] == 1 && m_pFreeParam)
        {
            LString strExpression = WideToLString(strText.c_str());
            m_pFreeParam->ParseExpressionText(&strExpression);
        }
    }
    return m_result05;
}
