#pragma once

#include "BSLib/PoolStl.h"
#include "CEEMemSaveArchive.h"

// CEFFileSaveArchive (RTTI .?AVCEFFileSaveArchive@@, base CEEMemSaveArchive, vftable 0xE0FBAC, 2 slots;
// sizeof 0x30). The stored-effect writer (CEFStoredEffect::SaveFile 0xCB9120): the bytes are collected
// in memory and SaveToFile writes them to m_path in one go.
class CEFFileSaveArchive : public CEEMemSaveArchive
{
public:
    // 0xCC48A0
    explicit CEFFileSaveArchive(const char* path);

    // (the scalar deleting destructor 0xCC4930 is compiler-generated: the path, then the base)

    // 0xCC4BB0: join the bytes, create the file through the EasyFx file manager, write and close it,
    // then release the bytes. Nothing happens when nothing was written.
    void SaveToFile();

public:
    LString m_path;     // +14
};

C_ASSERT(offsetof(CEFFileSaveArchive, m_path) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(sizeof(CEFFileSaveArchive) == (sizeof(void*) == 8 ? 64 : 0x30));
