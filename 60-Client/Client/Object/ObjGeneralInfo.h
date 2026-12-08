#pragma once
#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LString : the client's pooled (allocator_nonthread) narrow std::string

// ObjGeneralInfo (RTTI .?AUObjGeneralInfo@@ — a struct; vftable 0x00E0B430, 2 slots: slot 0 Write,
// slot 1 Read). Polymorphic, no base, object extent 0x2C. It carries a packed type word, an embedded
// narrow string, and two trailing dwords, and serializes through a CJArchiveFm.

class CJArchiveFm;   // the buffered file archive (GFXFileManager/JArchiveFm.h)

// The embedded name is a real pooled narrow string (LString = std::basic_string over
// allocator_nonthread), sizeof 0x1C, proxy-first layout (proxy +0x00, SSO buffer char[16] +0x04,
// size +0x14, capacity +0x18). Its ctor/dtor/assign are the inlined string ops the original showed.
C_ASSERT(sizeof(LString) == 0x1C);

struct ObjGeneralInfo
{
    // 0xBD47C0: install the vptr, empty the name, set packedType=0x0002FFFF and both trailing dwords to
    // -1. (IDA marks the body dead because callers inline it, but it is the real constructor.)
    ObjGeneralInfo();

    // 0xBD48E0: non-virtual destructor; the name member's own destructor frees its heap buffer.
    ~ObjGeneralInfo();

    // 0xBD47F0 (vftable slot 0): serialize packedType, the name, and the two dwords into the archive.
    virtual int Write(CJArchiveFm* archive);

    // 0xBD8B80 (vftable slot 1): deserialize the same fields from the archive.
    virtual int Read(CJArchiveFm* archive);

    unsigned packedType;  // +0x04  resource type OR 0x30000 (exact enum unknown)
    LString  name;        // +0x08  embedded name string (0x1C)
    int      fieldA;      // +0x24  trailing dword (ctor = -1)
    int      fieldB;      // +0x28  trailing dword (ctor = -1)
};

C_ASSERT(sizeof(ObjGeneralInfo)              == 0x2C);
C_ASSERT(offsetof(ObjGeneralInfo, packedType) == 0x04);
C_ASSERT(offsetof(ObjGeneralInfo, name)       == 0x08);
C_ASSERT(offsetof(ObjGeneralInfo, fieldA)     == 0x24);
C_ASSERT(offsetof(ObjGeneralInfo, fieldB)     == 0x28);
