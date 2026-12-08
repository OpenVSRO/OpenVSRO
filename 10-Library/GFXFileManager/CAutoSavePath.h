#pragma once

// CAutoSavePath.h: CPFileManager::CAutoSavePath (RTTI .?AVCAutoSavePath@CPFileManager@@, vftable
// 0x100323B0, 1 slot, 0x10 bytes), a stack object that puts a directory position back when it goes
// out of scope (OpenFile 0x1000B30B, CreateWriteFile 0x10008D6B, GetFileName 0x10008179,
// RemoveDirectory 0x10005D3B, RebuildFreeSpaceMap 0x1000AD9D: CPFileManager::m_qwCurDirPos).
// Included at the end of CPFileManager.h (nested class).

#pragma pack(push, 1)
class CPFileManager::CAutoSavePath
{
public:
    // 0x10003ACB: out-of-line copy never called; every user inlines it.
    explicit CAutoSavePath(unsigned __int64* pTarget)
        : m_qwSaved(*pTarget), m_pTarget(pTarget)
    {
    }
    // 0x10003AFD (scalar deleting destructor, slot 0); body 0x10003AE8: *m_pTarget = m_qwSaved.
    virtual ~CAutoSavePath();

public:
    unsigned __int64    m_qwSaved;  // +04
    unsigned __int64*   m_pTarget;  // +0C
};
#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(CPFileManager::CAutoSavePath, m_qwSaved) == 4);
C_ASSERT(FIELD_OFFSET(CPFileManager::CAutoSavePath, m_pTarget) == 12);
C_ASSERT(sizeof(CPFileManager::CAutoSavePath) == 0x10);
