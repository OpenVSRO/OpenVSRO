#include "__PML_TAG_IMAGE.h"
#include "CPMLParser.h"                         // CPMLParser::ParseAttributes
#include "gfxmainframe/String/StringProcessW.h"   // CStringProcessW + STRING_SEPARATORS_W

namespace
{
    // 0x9B1CD0 ParseTextureCoordinates(out[8], reader): four "(u,v)" pairs, each bracketed and
    // comma-separated, pairs separated by ',', terminated by the closing quote.
    void ParseTextureCoordinates(float out[8], CStringProcessW* pReader)
    {
        bool bValid;
        for (int i = 0; i < 4; ++i)
        {
            pReader->SkipTo(L'(', true);
            float u = pReader->ReadFloat(&bValid, true);
            pReader->SkipTo(L',', true);
            float v = pReader->ReadFloat(&bValid, true);
            pReader->SkipTo(L')', true);
            out[2 * i] = u;
            out[2 * i + 1] = v;
            if (i < 3)
                pReader->SkipTo(L',', true);
        }
        pReader->SkipTo(L'"', true);
    }
}

// 0x9B5300: COMMAND ctor chain, IMAGE vftable (implicit), m_btKind = 1, empty src, full-quad UVs.
__PML_TAG_IMAGE::__PML_TAG_IMAGE()
{
    m_btKind = 1;
    // UV corners (u,v): (0,0) (1,0) (1,1) (0,1).
    m_fUV[0] = 0.0f; m_fUV[1] = 0.0f;
    m_fUV[2] = 1.0f; m_fUV[3] = 0.0f;
    m_fUV[4] = 1.0f; m_fUV[5] = 1.0f;
    m_fUV[6] = 0.0f; m_fUV[7] = 1.0f;
}

// slot 0 (0x9B6150).
BOOL __PML_TAG_IMAGE::ParseCommand(CPMLParser* pParser, int nTagId, BOOL bClosing, CStringProcessW* pReader)
{
    m_btKind = 1;
    m_dwTagId = nTagId;
    if (bClosing)
    {
        m_btClosing = 1;
        return TRUE;
    }
    m_btClosing = 0;
    if (nTagId == 13)   // <img>
    {
        m_btClosing = 2;
        return pParser->ParseAttributes(this, pReader) != 0;
    }
    return FALSE;
}

// slot 1 (0x9B67E0).
void __PML_TAG_IMAGE::ParseAttribute(CPMLParser* pParser, int nAttrId, CStringProcessW* pReader)
{
    if (nAttrId == 21)   // src
    {
        STRING_SEPARATORS_W sep;
        sep.AddSeparator(L'"');
        pReader->ReadToken(&m_strSrc, &sep, false, false);
        // Step the cursor past the closing quote the token stopped before.
        if (pReader->m_nPos < pReader->m_nLen)
            ++pReader->m_nPos;
    }
    else if (nAttrId == 22)   // uv
    {
        ParseTextureCoordinates(m_fUV, pReader);
    }
    else
    {
        __PML_TAG_COMMAND::ParseAttribute(pParser, nAttrId, pReader);
    }
}

// 0x9B68F0: pool teardown. The real string and map members release their own storage; clearing
// both reproduces the original's buffer free + attribute-tree erase.
void __PML_TAG_IMAGE::Destroy()
{
    m_strSrc.clear();
    m_mapAttrs.clear();
}
