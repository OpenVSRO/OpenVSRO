#pragma once

#include <windows.h>

class CPFileManager;

// SLockEnumContext.h: the pUser block of the LOCK traversal (name ours). CPFileManager::
// LockDirectory 0x10011C2D builds it on the stack and passes it to TraverseDirectory (slot 48) with
// LockEnumCallback 0x10011ADA, which upper / lower cases the names by dwCaseMode and adds every file
// to pManager->m_lockCache.

struct SLockEnumContext
{
    CPFileManager*  pManager;   // +00
    DWORD           dwCaseMode; // +04 the LockDirectory argument: 1 = _strupr, 2 = _strlwr, else as is
};

C_ASSERT(sizeof(SLockEnumContext) == 8);
