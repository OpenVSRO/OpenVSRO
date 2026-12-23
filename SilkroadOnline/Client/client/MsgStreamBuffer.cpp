#include "MsgStreamBuffer.h"

#include <string.h>

#include "BSLib/BSDebug.h"          // BSAssertDialog
#include "EngineCommon/AllocPool.h" // CAllocPool::DumpMemory (static)
#include "CGFXMainFrame.h"          // g_pMainFrame: the current process for the check assert
#include "CProcess.h"
#include "SGWndRuntimeClass.h"

// The MSG001 pool instance (0xEECD98). The stream nodes are its objects.
CMemPool<0x4d53473030310000ui64, CMsgStreamBuffer::SMsgStreamNode, 20, 1> g_poolMsgStreamNode;

namespace
{
    // The assert source path and the two diagnostic format strings, with their exact original bytes
    // (0xD82494 / 0xD83150). The ASCII prefix fixes the vararg order; the trailing bytes are the
    // original Korean message (CP949), kept verbatim rather than translated.
    const char g_szAssertFile[] = "d:\\vss-od\\silkroad\\client\\client\\MsgStreamBuffer.h";
    // 0xD82494: "MSGID:0x%X,R(%d),W(%d),T(%d) " + "\xB3\xD6..\xD4".
    const char g_szFmtOverflow[] = "MSGID:0x%X,R(%d),W(%d),T(%d) "
        "\xB3\xD6\xC0\xBA\xB0\xCD\x20\xBA\xB8\xB4\xD9\x20\xB8\xB9\xC0\xCC\x20\xC0\xD0\xC0\xBB\xB6\xF3\xB0\xED\xC7\xD4";
    // 0xD83150: "(%s) MSGID:0x%X,R(%d),W(%d),(" + "\xB4\xFA..\xBD)".
    const char g_szFmtCheck[] = "(%s) MSGID:0x%X,R(%d),W(%d),("
        "\xB4\xFA\xBB\xAF\xC0\xBD\x29";
}


CMsgStreamBuffer::SMsgStreamNode* CMsgStreamBuffer::AllocNode()
{
    SMsgStreamNode* p = static_cast<SMsgStreamNode*>(g_poolMsgStreamNode.Alloc());
    if (p)
    {
        p->pNext = 0;
        p->pData = p->abData;
    }
    return p;
}

// 0x508F90
CMsgStreamBuffer::CMsgStreamBuffer()
{
    m_nMode = 0;
    m_wMsgID = 0;
    SMsgStreamNode* node = AllocNode();
    m_pHead = node;
    m_pCur = node;
    m_nWritten = 0;
    m_nRead = 0;
}

// 0x53CEA0
CMsgStreamBuffer::CMsgStreamBuffer(WORD wMsgID)
{
    m_nMode = 0;
    m_wMsgID = wMsgID;
    SMsgStreamNode* node = AllocNode();
    m_pHead = node;
    m_pCur = node;
    m_nWritten = 0;
    m_nRead = 0;
}

// 0x833030
CMsgStreamBuffer::CMsgStreamBuffer(WORD wMsgID, const void* pData, int nSize, int bCopy)
{
    m_wMsgID = wMsgID;
    m_nMode = bCopy ? 0 : 2;
    m_nRead = 0;
    if (nSize < 0)
        nSize = 0;                // the original takes a negative size (a huge memcpy)
    m_nWritten = nSize;

    SMsgStreamNode* node = AllocNode();
    m_pHead = node;
    m_pCur = node;

    const char* src = static_cast<const char*>(pData);
    int remaining = nSize;
    for (;;)
    {
        if (bCopy)
        {
            size_t chunk = remaining <= 4096 ? remaining : 4096;
            memcpy(m_pCur->abData, src, chunk);
        }
        else
        {
            m_pCur->pData = const_cast<char*>(src);     // borrow the source slice
        }
        // Not in the original (fix): a full last node is not followed by an empty one, as in WriteBytes.
        if (remaining <= 4096)
            break;
        src += 4096;
        remaining -= 4096;
        SMsgStreamNode* next = AllocNode();
        m_pCur->pNext = next;
        m_pCur = next;
    }
    m_pCur = m_pHead;
}

// 0x5097A0 (scalar deleting destructor 0x509870)
CMsgStreamBuffer::~CMsgStreamBuffer()
{
    CheckFullyRead();
    m_pCur = m_pHead;
    while (m_pCur)
    {
        SMsgStreamNode* n = m_pCur;
        m_pCur = n->pNext;
        g_poolMsgStreamNode.FreeRaw(n);
    }
    m_pHead = NULL;
}

// 0x4F7220
int CMsgStreamBuffer::ReadBytes(void* pDest, int nSize)
{
    // A negative size, or one past the written data, is refused (the original's signed test
    // nSize + m_nRead > m_nWritten lets a negative size or an overflowing sum through).
    if (nSize < 0 || nSize > m_nWritten - m_nRead)
    {
        DumpContents();
        if (!BSAssertDialog(247, g_szAssertFile, g_szFmtOverflow, m_wMsgID, m_nRead, m_nWritten, nSize))
            __debugbreak();
        return 0;
    }
    if (nSize > 0)
    {
        int remaining = nSize;
        do
        {
            size_t chunk = remaining;
            int off = m_nRead % 4096;
            // The node holding the read offset. A read ending exactly on a node boundary
            // leaves m_pCur on the next node (or NULL when the writer allocated no spare),
            // so re-derive it from the head instead of trusting the saved cursor.
            SMsgStreamNode* cur = m_pHead;
            for (int nIndex = m_nRead / 4096; nIndex > 0 && cur; --nIndex)
                cur = cur->pNext;
            m_pCur = cur;
            void* data = cur->pData;
            if (remaining >= 4096 - off)
            {
                chunk = 4096 - off;
                m_pCur = cur->pNext;
            }
            if (pDest)
            {
                memcpy(pDest, static_cast<char*>(data) + off, chunk);
                pDest = static_cast<char*>(pDest) + chunk;
            }
            m_nRead += chunk;
            remaining -= chunk;
        }
        while (remaining > 0);
        return nSize;
    }
    return nSize;
}

// 0x508FE0
void* CMsgStreamBuffer::WriteBytes(const void* pSrc, int nSize)
{
    void* result = const_cast<void*>(pSrc);
    const char* in = static_cast<const char*>(pSrc);
    if (nSize < 0)
    {
        DumpContents();
        if (!BSAssertDialog(247, g_szAssertFile, g_szFmtOverflow, m_wMsgID, m_nRead, m_nWritten, nSize))
            __debugbreak();
        return NULL;
    }
    if (nSize > 0)
    {
        do
        {
            size_t chunk = nSize;
            int off = m_nWritten % 4096;
            // The node holding the write offset, allocated when the chain ends before it.
            // Not in the original (fix): no spare node on an exact-fill write; the successor is linked only
            // when a later write needs it.
            SMsgStreamNode* cur = m_pHead;
            for (int nIndex = m_nWritten / 4096; nIndex > 0 && cur; --nIndex)
            {
                if (!cur->pNext)
                    cur->pNext = AllocNode();
                cur = cur->pNext;
                if (!cur)
                    break;
            }
            m_pCur = cur;
            void* data = cur->pData;
            // Only a write that crosses the node boundary moves on to the next one
            // (allocated when absent), since the offset in the node is m_nWritten % 4096.
            if (nSize > 4096 - off)
            {
                chunk = 4096 - off;
                SMsgStreamNode* next = cur->pNext;
                if (!next)
                {
                    next = AllocNode();
                    cur->pNext = next;
                }
                m_pCur = next;
            }
            result = const_cast<char*>(in);
            if (in)
            {
                result = memcpy(static_cast<char*>(data) + off, in, chunk);
                in += chunk;
            }
            m_nWritten += chunk;
            nSize -= chunk;
        }
        while (nSize > 0);
    }
    return result;
}

// 0x833380
void* CMsgStreamBuffer::AppendRemaining(CMsgStreamBuffer* pSrc)
{
    void* result = 0;
    char buf[4096];
    for (int i = pSrc->m_nWritten - pSrc->m_nRead; i > 0; )
    {
        int chunk = 4096;
        if (i <= 4096)
            chunk = i;
        pSrc->ReadBytes(buf, chunk);
        result = WriteBytes(buf, chunk);
        i -= chunk;
    }
    return result;
}

// 0x4F7180
int CMsgStreamBuffer::DumpContents()
{
    int remaining = m_nWritten;
    int saved = m_nRead;
    SMsgStreamNode* pSavedCur = m_pCur;
    int result = m_nRead;
    m_nRead = 0;
    m_pCur = m_pHead;
    for (; remaining > 0; )
    {
        int chunk = remaining;
        if (remaining >= 16)
            chunk = 16;
        BYTE line[16];
        ReadBytes(line, chunk);
        char text[800];
        CAllocPool::DumpMemory(text, 0x320, 0, line, chunk, 0);
        result = 0;
        BSDebugOutput(text);
        remaining -= chunk;
    }
    m_nRead = saved;
    m_pCur = pSavedCur;    // the current node goes back with R (the original restores R only)
    return result;
}

// 0x5061C0
int CMsgStreamBuffer::CheckFullyRead()
{
    int result = m_nRead;
    if (m_nRead != m_nWritten)
    {
        DumpContents();
        // The class name of the current process (main frame +0x24, its slot 0 runtime-class record).
        const SGWndRuntimeClass* pClass =
            static_cast<const SGWndRuntimeClass*>(g_pMainFrame->m_pProcess->GetClassMetadataAddress());
        result = BSAssertDialog(186, g_szAssertFile, g_szFmtCheck, pClass->pszName,
                                m_wMsgID, m_nRead, m_nWritten);
        if (!static_cast<BYTE>(result))
            __debugbreak();
        m_nRead = m_nWritten;
    }
    return result;
}

// 0x4F7A70
CMsgStreamBuffer& CMsgStreamBuffer::operator>>(LString& str)
{
    short nLength;
    ReadBytes(&nLength, 2);
    // The original grows with append(n, 0) or shrinks with erase(n): resize.
    str.resize(nLength);
    ReadBytes(&str[0], nLength);
    return *this;
}

// 0x5B5E50
CMsgStreamBuffer& CMsgStreamBuffer::operator>>(LWString& str)
{
    short nLength;
    ReadBytes(&nLength, 2);
    // The original grows with append(n, 0) or shrinks with erase(n): resize.
    str.resize(nLength);
    ReadBytes(&str[0], 2 * nLength);
    return *this;
}

// 0x53D8C0
CMsgStreamBuffer& CMsgStreamBuffer::operator<<(const LString& str)
{
    short nLength = (short)str.size();
    WriteBytes(&nLength, 2);
    WriteBytes(str.c_str(), nLength);
    return *this;
}

// 0x53D880
CMsgStreamBuffer& CMsgStreamBuffer::WriteString(const char* psz)
{
    short nLength = (short)lstrlenA(psz);
    WriteBytes(&nLength, 2);
    WriteBytes(psz, nLength);
    return *this;
}

// 0x8631E0
CMsgStreamBuffer& CMsgStreamBuffer::WriteWideString(const wchar_t* psz)
{
    WORD wLength = (WORD)wcslen(psz);
    WriteBytes(&wLength, 2);
    WriteBytes(psz, 2 * (short)wLength);
    return *this;
}
