#pragma once

#include <windows.h>

// CJArchiveMem (RTTI .?AVCJArchiveMem@@, vftable 0xDD2BE4: deleting destructor only).
// The supplied bodies establish the members through +18, not the total original size.
// The two DWORDs at +04 / +08 are untouched by these bodies; their purpose is unknown.
// Member names ours. No CMsgStreamBuffer base or member appears in this class's RTTI or code.
class CJArchiveMem
{
public:
    // 0x835890: operator new(nSize), ownership set, position zero. +04 / +08 stay untouched.
    CJArchiveMem(size_t nSize);
    // 0x8368E0 (scalar deleting 0x836910): free an owned buffer, clear pointer and ownership.
    virtual ~CJArchiveMem();                                                    // 0

public:
    DWORD   m_dw04;             // +04 unknown, not initialized
    DWORD   m_dw08;             // +08 unknown, not initialized
    bool    m_bOwnBuffer;       // +0C
    void*   m_pBuffer;          // +10
    size_t  m_nSize;            // +14
    DWORD   m_nPosition;        // +18
};

C_ASSERT(FIELD_OFFSET(CJArchiveMem, m_bOwnBuffer) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(FIELD_OFFSET(CJArchiveMem, m_pBuffer) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(FIELD_OFFSET(CJArchiveMem, m_nSize) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(FIELD_OFFSET(CJArchiveMem, m_nPosition) == (sizeof(void*) == 8 ? 40 : 0x18));
