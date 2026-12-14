#pragma once

#include "BSLib/PoolStl.h"
#include "CEESourceList.h"

struct IEECommand;

// CEEStaticProgram (RTTI .?AVCEEStaticProgram@@, base CEESourceList, vftable 0xE0F51C, 3 slots; sizeof
// 0x24). A source list with one command per source for the whole effect (no frame range).
class CEEStaticProgram : public CEESourceList
{
public:
    // 0xCC2A20
    explicit CEEStaticProgram(CEEGlobalData* pGlobalData);

    // 0xCA42B0 (the scalar deleting destructor 0xCA4430 is compiler-generated)
    virtual ~CEEStaticProgram();

    // 0xCA6C70 (vslot 2): one new command per source (NULL for a source without a type).
    virtual void RebuildCommands();

    // 0xCA3510: run every command on pTarget (the effect updater), in order. A source without a type
    // has a NULL command, which is not checked.
    void Execute(void* pTarget);

public:
    LList<IEECommand*>::Type m_commands;    // +0x18 released with free()
};

C_ASSERT(offsetof(CEEStaticProgram, m_commands) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(sizeof(CEEStaticProgram) == (sizeof(void*) == 8 ? 56 : 0x24));
