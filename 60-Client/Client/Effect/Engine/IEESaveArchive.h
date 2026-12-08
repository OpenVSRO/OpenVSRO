#pragma once

#include <windows.h>   // DWORD
#include <stddef.h>

#include "BSLib/PoolStl.h"

// IEESaveArchive (RTTI .?AVIEESaveArchive@@, vftable 0x00E0FB98, 1 slot = __purecall). The write side
// of the easy-effect serialisation: the controllers, parameters and programs write their settings
// through Write; CEEMemSaveArchive collects the bytes in memory (CEFFileSaveArchive then writes them
// to a file). Reading goes through CJArchiveFm instead. No virtual destructor in the interface.
class IEESaveArchive
{
public:
    // 0xCC4050: installs the vftable only.
    IEESaveArchive();

    // vslot 0: append nSize bytes (CEEMemSaveArchive::Write 0xCC4A00).
    virtual void Write(const void* pData, size_t nSize) = 0;

    // 0xC9A030: the length (DWORD) and the characters of a string.
    IEESaveArchive& WriteString(const LString& str);
};
