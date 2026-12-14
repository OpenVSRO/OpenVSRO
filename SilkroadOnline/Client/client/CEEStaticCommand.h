#pragma once

#include "CEESource.h"

struct IEECommand;

// CEEStaticCommand (RTTI .?AVCEEStaticCommand@@, base CEESource, vftable 0xE0F4EC, 3 slots; sizeof
// 0x34). A one-source program with a single command for the whole effect (no frame range). Its
// constructor is inlined into its owners (CEFStoredObject: the extinct / view / render commands).
class CEEStaticCommand : public CEESource
{
public:
    explicit CEEStaticCommand(CEEGlobalData* pGlobalData)
        : CEESource(pGlobalData), m_pCommand(NULL)
    {
    }

    // 0xCA1BD0 (the scalar deleting destructor 0xCA2470 is compiler-generated)
    virtual ~CEEStaticCommand();

    // 0xCA44E0 (vslot 2): replace the command with a new one of the record's type.
    virtual void RebuildCommands();

public:
    IEECommand* m_pCommand;     // +0x30 released with free()
};

C_ASSERT(offsetof(CEEStaticCommand, m_pCommand) == (sizeof(void*) == 8 ? 80 : 0x30));
C_ASSERT(sizeof(CEEStaticCommand) == (sizeof(void*) == 8 ? 88 : 0x34));
