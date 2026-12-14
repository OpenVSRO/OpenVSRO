#pragma once
#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LMap<K,V>::Type, LString
#include "CShaderBlock.h"

// CShaderBlockManager (vftable 0xE0DE80, 1 slot; object extent 0x2C) — the cache of CShaderBlock parsed
// shader files, keyed by file path. It owns each block (created on demand by the lookup helper, deleted
// here). Constructed by CObjRendererVS::CreateVertexShaders.
class CShaderBlockManager
{
public:
    // path -> owned CShaderBlock*.
    typedef LMap<LString, CShaderBlock*>::Type BlockMap;

    // 0xC595E0: install the vptr; the map and string default-construct empty.
    CShaderBlockManager();

    // 0xC594C0 (slot 0, scalar deleting dtor 0xC59630): Clear(), then the members tear down.
    virtual ~CShaderBlockManager();

    // 0xC57AA0: delete every owned block, then empty the map and the string.
    void Clear();

    // 0xC57B50: every "#define <name>" line of *pText (up to CR LF) appends the value of <name> from the
    // first block that has it, and CR LF, to *pOut. FALSE for an empty text or a name no block has.
    BOOL ResolveDefines(const LString* pText, LString* pOut);
    // 0xC58010 (dead in the original: only the dead 0xCB4FF0 calls it): the section of m_str after the
    // marker "##<name>" between the next '{' and '}', resolved into *pOut (ResolveDefines). FALSE (with
    // *pOut cleared) when the name is empty or the marker or a delimiter is missing.
    BOOL ExtractSectionByName(const LString* pName, LString* pOut);
    // 0xC59650: the block loaded from pPath -- the cached one, else a new block read through pFileManager
    // (CShaderBlock::LoadFromFile) and cached under the path. NULL when the file cannot be read.
    CShaderBlock* GetOrLoadShaderBlock(IFileManager* pFileManager, const LString* pPath);

public:
    BlockMap m_blocks;   // +0x04
    LString  m_str;      // +0x10  vestigial in the ported methods (only cleared/destroyed)
};

C_ASSERT(offsetof(CShaderBlockManager, m_blocks) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CShaderBlockManager, m_str) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(sizeof(CShaderBlockManager) == (sizeof(void*) == 8 ? 56 : 0x2C));
