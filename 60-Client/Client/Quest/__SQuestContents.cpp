#include "__SQuestContents.h"

#include <stdlib.h>   // free (the +0x44 buffer is an ordinary-new/CRT-free allocation, not pooled)
#include <stdio.h>    // swprintf_s
#include <string.h>   // memset
#include "Client/Net/MsgStreamBuffer.h"      // CMsgStreamBuffer
#include "Client/Util/StringConvert.h"        // MultiToWide (0x4FC700)
#include "Client/CTextStringManager.h"   // g_TextStringManager (0x00EEDE90)
#include "Client/Interface/CGInterface.h"      // the game interface (g_pCGInterface)

// --- the game interface (CGInterface, g_pCGInterface 0x110F80C) ---
// Show pText as a notice unless it is empty (index name ShowNotificationIfNonEmpty42).

// Allocate the +0x44 entry buffer for a given entry count: the 3 reserved header DWORDs plus one DWORD
// per entry. Ordinary operator new, as in the original (which then frees it with CRT free; operator new
// maps to malloc in this CRT, so the new/free pairing is the original's own).
static SQuestEntryBuffer* AllocEntryBuffer(unsigned int nEntries)
{
    const size_t nDwords = 3 + nEntries;
    return static_cast<SQuestEntryBuffer*>(::operator new(nDwords * sizeof(DWORD)));
}

// 0x008B71D0 (retn 4)
void __SQuestContents::Assign(const __SQuestContents& src)
{
    m_flag04 = src.m_flag04;
    // assign(src, 0, npos) == copy the whole source string into m_text1. m_text2 is intentionally skipped.
    m_text1.assign(src.m_text1, 0, LWString::npos);

    // The raw +0x44 entry buffer: free the old, then re-allocate and copy the entries when the count is
    // non-zero. The reserved header is left uninitialised, matching the original.
    m_entryCount40 = src.m_entryCount40;
    if ( m_buffer44 )
    {
        free(m_buffer44);
        m_buffer44 = 0;
    }
    if ( m_entryCount40 )
    {
        m_buffer44 = AllocEntryBuffer(m_entryCount40);
        for ( unsigned int i = 0; i < m_entryCount40; ++i )
            m_buffer44->entries[i] = src.m_buffer44->entries[i];
    }
}

// 0x008B6E90
void __SQuestContents::Clear()
{
    m_flag04 = 0;
    // The original changes ECX to &m_text1 before this call (the first wide string is the receiver) and
    // assigns the shared empty-wide constant; that is an assign-empty, i.e. clear() (capacity retained).
    m_text1.clear();
    m_entryCount40 = 0;
    if ( m_buffer44 )
    {
        free(m_buffer44);
        m_buffer44 = 0;
    }
}

// 0x008B7550
__SQuestContents::__SQuestContents()
{
    // Both strings default-construct to the empty inline state.
    m_buffer44 = 0;
    Clear();
    m_flag04 = 1;
}

// 0x008B75D0 (scalar deleting destructor 0x008B7760)
__SQuestContents::~__SQuestContents()
{
    // The vftable reinstall at entry is the compiler-emitted vptr reset. Clear runs first (it resets
    // only the first string and the buffer); each string's heap is then freed by its implicit
    // destructor - the second string before the first, matching reverse member-declaration order.
    Clear();
}

// 0x008B6ED0 (retn 4)
void __SQuestContents::ReadFromPacket(CMsgStreamBuffer* pMsg)
{
    LString strKey;
    pMsg->ReadBytes(&m_flag04, 1);
    *pMsg >> strKey;
    pMsg->ReadBytes(&m_entryCount40, 1);

    // An objective that already had a text key before this packet: a changed text is announced.
    const bool bKnownObjective = !m_text1.empty();
    MultiToWide(strKey.c_str(), &m_text1);

    if ( m_buffer44 )
    {
        free(m_buffer44);
        m_buffer44 = 0;
    }

    // BUG(CL-2107): the count is bumped to size the buffer (count + 1 entries after the header) and
    // a count of 255 wraps to 0: no buffer, the count stays 0 and the 255 entry DWORDs are not read,
    // which desynchronises the rest of the packet.
    if ( ++m_entryCount40 == 0 )
        return;

    const unsigned int nSlots = m_entryCount40;
    m_buffer44 = AllocEntryBuffer(nSlots);
    memset(m_buffer44, 0, (3 + nSlots) * sizeof(DWORD));
    --m_entryCount40;

    for ( unsigned int i = 0; i < m_entryCount40; ++i )
    {
        DWORD dwEntry;
        pMsg->ReadBytes(&dwEntry, 4);
        m_buffer44->entries[i] = dwEntry;
        if ( !m_flag04 )
            continue;

        // The displayed text: the key's text-table format, with the entry value when there is
        // only one entry.
        wchar_t szText[4096];
        LWString strText;
        const LWString* pFormat = g_TextStringManager.GetText(m_text1);
        if ( m_entryCount40 == 1 )
        {
            swprintf_s(szText, 4096, pFormat->c_str(), dwEntry);
            strText.assign(szText, wcslen(szText));
        }
        else
        {
            swprintf_s(szText, 4096, pFormat->c_str());
            strText.assign(szText, wcslen(szText));
            // Multi-entry objectives only update the tutorial texts.
            if ( m_text1.find(L"CON_QTUTORIAL_EU", 0, 16) != 0 )
                continue;
        }

        if ( m_text2.compare(0, m_text2.size(), strText.c_str(), strText.size()) != 0 )
        {
            if ( bKnownObjective )
                g_pCGInterface->ShowNotificationIfNonEmpty42(&strText);
            m_text2.assign(strText, 0, LWString::npos);
        }
    }
}
