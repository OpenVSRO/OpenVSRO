#include "__PML_TAG_LAYER.h"
#include "CPMLParser.h"                         // CPMLParser::ParseAttributes
#include "gfxmainframe/String/StringProcessW.h"   // CStringProcessW

namespace
{
    // 0x9B1C50 ParseRectangle(out[4], reader): four comma-separated integers, terminated by the
    // closing quote.
    void ParseRectangle(int out[4], CStringProcessW* pReader)
    {
        bool bValid;
        for (int i = 0; i < 4; ++i)
        {
            out[i] = pReader->ReadInt(&bValid, true);
            if (i < 3)
                pReader->SkipTo(L',', true);
        }
        pReader->SkipTo(L'"', true);
    }
}

// 0x9B53A0: COMMAND ctor chain, LAYER vftable (implicit), m_btKind = 2, zeroed area rect.
__PML_TAG_LAYER::__PML_TAG_LAYER()
{
    m_btKind = 2;
    m_rcArea[0] = 0;
    m_rcArea[1] = 0;
    m_rcArea[2] = 0;
    m_rcArea[3] = 0;
}

// slot 0 (0x9B61A0).
BOOL __PML_TAG_LAYER::ParseCommand(CPMLParser* pParser, int nTagId, BOOL bClosing, CStringProcessW* pReader)
{
    m_btKind = 2;
    m_dwTagId = nTagId;
    if (bClosing)
    {
        m_btClosing = 1;
        return TRUE;
    }
    m_btClosing = 0;
    return nTagId == 14 && pParser->ParseAttributes(this, pReader);
}

// slot 1 (0x9B68C0).
void __PML_TAG_LAYER::ParseAttribute(CPMLParser* pParser, int nAttrId, CStringProcessW* pReader)
{
    if (nAttrId == 23)   // area
        ParseRectangle(m_rcArea, pReader);
    else
        __PML_TAG_COMMAND::ParseAttribute(pParser, nAttrId, pReader);
}
