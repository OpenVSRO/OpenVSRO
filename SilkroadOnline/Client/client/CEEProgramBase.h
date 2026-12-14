#pragma once
#include <windows.h>
#include <stddef.h>

class CEEGlobalData;
struct SEETypeRegistry;

// CEEProgramBase (RTTI .?AVCEEProgramBase@@, vftable 0xE0F4CC, 3 slots). Abstract root of the
// easy-effect programs: the single-command sources (CEESource -> CEEStaticCommand / CEEOneCommand)
// and the source lists (CEESourceList -> CEEStaticProgram / CEEProgram). It keeps the owning effect's
// global data and its type registry. Slot 1 lets the sources' parameters recompute their values,
// slot 2 rebuilds the commands from the sources (pure here).
class CEEProgramBase
{
public:
    // 0xCA19E0 (inlined by every derived constructor)
    explicit CEEProgramBase(CEEGlobalData* pGlobalData);

    // 0xCA1A00 (the scalar deleting destructor 0xCA1A20 is compiler-generated)
    virtual ~CEEProgramBase();

    // 0xCA1A10 (vslot 1): recompute the sources' parameters (empty here).
    virtual void EvaluateSources();

    // vslot 2 (__purecall here): rebuild the commands from the sources.
    virtual void RebuildCommands() = 0;

public:
    SEETypeRegistry*    m_pRegistry;    // +0x04 copied from the global data
    CEEGlobalData*      m_pGlobalData;  // +0x08 the owning effect's global data
};

C_ASSERT(sizeof(CEEProgramBase) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(CEEProgramBase, m_pRegistry) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CEEProgramBase, m_pGlobalData) == (sizeof(void*) == 8 ? 16 : 0x08));
