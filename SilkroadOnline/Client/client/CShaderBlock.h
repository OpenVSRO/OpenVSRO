#pragma once
#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LMap<K,V>::Type, LString

class IFileManager;   // GFXFileManager/FileManager.h

// CShaderBlock (vftable 0xE0DE78, 1 slot; heap object, operator new(0x2C)) — the parsed "#ifdef … #endif"
// parameter block of one shader source file. Each parameter is a preprocessor macro: a name mapped to a
// freshly-allocated C-string value. Owned by CShaderBlockManager (keyed by file path).

class CShaderBlock
{
public:
    // The macro table: name -> value text. The value is a raw operator-new'd C string, owned by the block
    // and released with free() (see Clear); hence char*, not LString.
    typedef LMap<LString, char*>::Type ParamMap;

    // 0xC59570: install the vptr; the map and string default-construct empty.
    CShaderBlock();

    // 0xC593A0 (slot 0, scalar deleting dtor 0xC595C0): Clear(), then the members tear down.
    virtual ~CShaderBlock();

    // 0xC57A00: free every parameter value, then empty the map and the string.
    void Clear();

    // 0xC56F40: look a parameter up by name; return its value string, or NULL when absent (tree lookup).
    const char* FindParameter(const LString& name);

    // 0xC58C70: the parameter blocks of the shader file pPath (through pFileManager): every
    // "#ifdef <name>" line followed by its text up to "#endif" becomes a parameter. FALSE when the file
    // does not open, a block has no end or an empty text, or a name repeats.
    BOOL LoadFromFile(IFileManager* pFileManager, const LString* pPath);

public:
    ParamMap m_params;   // +0x04
    LString  m_str;      // +0x10  the file the blocks were loaded from (LoadFromFile)
};

C_ASSERT(offsetof(CShaderBlock, m_params) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CShaderBlock, m_str) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(sizeof(CShaderBlock) == (sizeof(void*) == 8 ? 56 : 0x2C));
