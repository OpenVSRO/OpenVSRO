#include "GFXFileManager/Pack/CPFileManager.h"

// CAutoSavePath.cpp: CPFileManager::CAutoSavePath, puts the saved directory position back when it
// goes out of scope.

// 0x10003AE8 (body); scalar deleting destructor 0x10003AFD (slot 0).
CPFileManager::CAutoSavePath::~CAutoSavePath()
{
    *m_pTarget = m_qwSaved;
}
