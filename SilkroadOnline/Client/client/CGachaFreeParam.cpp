#include "CGachaFreeParam.h"
#include <stdlib.h>               // free
#include <new>                    // operator new

namespace
{
    // The text that marks a free-gacha expression, and the characters that open and close a term (.rdata
    // 0x00DD28B8 / 0x00DD28B4 / 0x00DD28B0).
    const char   kExpressionMarker[] = "[BIIV]";
    const char   kTermOpen[]         = "<";
    const char   kTermClose[]        = ">";
    // The term letter whose code (dwCode) takes part in the comparison of two terms.
    const BYTE   kTermLetterCode     = 'M';
    // The kind of a parsed term.
    const BYTE   kKindParsed         = 1;
}

// 0x830720
CGachaFreeParam::CGachaFreeParam()
{
    // The vptr and the empty term list (the proxy word at +0x04 stays untouched, as in the original).
}

// 0x8308F0
CGachaFreeParam::~CGachaFreeParam()
{
    for (size_t i = 0; i < m_terms.size(); ++i)
        free(m_terms[i]);       // the terms come from operator new (malloc); no destructor to run
    // ~vector releases the pointer buffer.
}

// 0x830A70
// A term equal to a kept one is dropped and freed; an unclosed term ends the parse (the original starts
// the search over at the beginning of the text, an endless loop).
void CGachaFreeParam::ParseExpressionText(const LString* pstrText)
{
    if (pstrText->find(kExpressionMarker, 0, 6) == LString::npos)
        return;

    size_t nOpen = pstrText->find(kTermOpen, 0, 1);
    while (nOpen != LString::npos)
    {
        size_t nStart = nOpen + 1;
        size_t nClose = pstrText->find(kTermClose, nStart, 1);
        if (nClose == LString::npos)
            break;
        LString strTerm = pstrText->substr(nStart, nClose - nStart);

        SGachaExprToken* pToken = static_cast<SGachaExprToken*>(operator new(sizeof(SGachaExprToken)));
        pToken->Parse(&strTerm);

        bool bKnown = false;
        for (size_t i = 0; i < m_terms.size(); ++i)
        {
            const SGachaExprToken* pKept = m_terms[i];
            if (pKept->byKind == kKindParsed && pKept->byOp == pToken->byOp &&
                (pKept->byOp != kTermLetterCode || pKept->dwCode == pToken->dwCode))
            {
                bKnown = true;
                break;
            }
        }
        if (!bKnown)
            m_terms.push_back(pToken);
        else
            free(pToken);       // operator new (malloc), as the destructor frees the kept terms

        nOpen = pstrText->find(kTermOpen, nClose + 1, 1);
    }
}
