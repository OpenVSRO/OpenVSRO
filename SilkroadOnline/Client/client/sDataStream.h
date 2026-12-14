#pragma once
#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LString (the real pooled SSO string)

// The "[TAG:NAME,...],[TAG:...]" parameter parser helpers (sDataStream.cpp).
// 0x82E220: skip the spaces at nPos, copy the text up to pszDelim into strOut and return the position
// after the delimiter; -1 when nPos is past the end or there is no delimiter. pszPrefix (when given)
// is skipped before the token.
int   sDataStream_ExtractToken(const LString& strData, int nPos, const char* pszPrefix,
                               const char* pszDelim, LString& strOut);
// 0x82D710: pack a tag of up to four characters right-aligned into a DWORD ("UIU1" -> 'UIU1').
DWORD sDataStream_PackFourCC(const LString& strText);
// Rewrite helper: *pnPos = sDataStream_ExtractToken(..., NULL, pszDelim, ...); FALSE when it is -1.
BOOL  sDataStream_NextToken(const LString& strData, int* pnPos, const char* pszDelim, LString& strToken);

// sDataStream: the base of an item's "[NAME,...]" data-stream parameter (the client twin of the server
// ServerCommon/RefDataMisc.h sDataStream — same 0x28 layout, but the client stores the name in the
// pooled LString instead of std::string). Abstract: each concrete stream (UsedObjectUnLimit / UIU / USU
// / PSU / UsedObjectLimit / BUFF_ITEM / BUF_CHARACTER_STATUS, their own batches) sets the +0x04 tag in
// its constructor and implements Parse. vftable 0xDD2818 (??_7sDataStream@@6B@), 2 slots.
struct sDataStream
{
public:
    enum
    {
        TARGET_A = 0,
        TARGET_P = 1,
    };

    // 0x82D980 (IDA marks it dead; the derived constructors inline it): install the vptr and leave the
    // name empty. Does NOT set m_dw04 or m_nTarget.
    sDataStream()
    {
    }

    // 0x82D9E0 (vftable slot 0, scalar deleting destructor): tear down m_strName, then free via the CRT
    // free when the thunk's flags bit 0 is set.
    virtual ~sDataStream()
    {
    }

    // vftable slot 1: read one parameter from strData at *pnPos and advance it. Pure here; concrete
    // streams implement it.
    virtual BOOL Parse(const LString& strData, int* pnPos) = 0;

    // 0x82D860: set m_nTarget from a one-letter token — "A" -> TARGET_A, "P" -> TARGET_P, otherwise
    // leave it unchanged. (The server twin names this ParseTarget and asserts on anything else; the
    // client has no assert.)
    void SetTagFromText(const LString& strText);

    DWORD   m_dw04;      // +0x04  the stream tag (UIU1 .. BCS1), set by each derived constructor
    LString m_strName;   // +0x08
    int     m_nTarget;   // +0x24  TARGET_*, not initialised by the constructor
};

C_ASSERT(offsetof(sDataStream, m_dw04) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(sDataStream, m_strName) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(sDataStream, m_nTarget) == (sizeof(void*) == 8 ? 48 : 0x24));
C_ASSERT(sizeof(sDataStream) == (sizeof(void*) == 8 ? 56 : 0x28));
