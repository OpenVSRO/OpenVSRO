#pragma once

#include <windows.h>   // C_ASSERT
#include <stddef.h>

#include "BSLib/PoolStl.h"
#include "IEESaveArchive.h"

// CEEMemSaveArchive (RTTI .?AVCEEMemSaveArchive@@, base IEESaveArchive, vftable 0xE0FBA0, 2 slots;
// sizeof 0x14). Collects written bytes in memory, one heap block per Write, and counts them; the
// stored-effect writer uses a temporary one to size a controller block before writing it.
// CEFFileSaveArchive writes the collected bytes to a file.
class CEEMemSaveArchive : public IEESaveArchive
{
public:
    // One Write: the bytes are copied into their own block (operator new, released with free()).
    struct SChunk
    {
        size_t  nSize;  // +00
        void*   pData;  // +04
    };

    // 0xCC47D0
    CEEMemSaveArchive();

    // 0xCC46E0 (vslot 1, the scalar deleting destructor 0xCC4770 is compiler-generated)
    virtual ~CEEMemSaveArchive();

    // 0xCC4A00 (vslot 0)
    virtual void Write(const void* pData, size_t nSize);

    // 0xCC4600: release every block and empty the list.
    void FreeChunks();

    // 0xCC4A60: join every block into one (the only chunk left) and return it; with nothing
    // written the list is emptied and NULL returned.
    SChunk* Concatenate();

    // 0xCC4B90: join the bytes and write them to another archive (nothing when empty).
    void WriteTo(IEESaveArchive* pArchive);

public:
    LList<SChunk>::Type m_chunks;       // +04
    size_t              m_nTotalSize;   // +10
};

C_ASSERT(sizeof(CEEMemSaveArchive::SChunk) == (sizeof(void*) == 8 ? 16 : 8));
C_ASSERT(offsetof(CEEMemSaveArchive, m_chunks) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CEEMemSaveArchive, m_nTotalSize) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(sizeof(CEEMemSaveArchive) == (sizeof(void*) == 8 ? 32 : 0x14));
