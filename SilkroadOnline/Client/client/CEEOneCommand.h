#pragma once

#include "BSLib/PoolStl.h"
#include "CEESource.h"

struct IEECommand;

// CEEOneCommand (RTTI .?AVCEEOneCommand@@, base CEESource, vftable 0xE0F50C, 3 slots; sizeof 0x40). A
// one-source program with a command slot per frame of the effect: the frames the record's range covers
// get a command each, the others stay NULL.
class CEEOneCommand : public CEESource
{
public:
    explicit CEEOneCommand(CEEGlobalData* pGlobalData)
        : CEESource(pGlobalData)
    {
    }

    // 0xCA3E20 (the scalar deleting destructor 0xCA4120 is compiler-generated)
    virtual ~CEEOneCommand();

    // 0xCA65E0 (vslot 2): one command per frame of the record's range.
    virtual void RebuildCommands();

public:
    LVector<IEECommand*>::Type m_frameCommands;    // +0x30 indexed by frame, released with free()
};

C_ASSERT(offsetof(CEEOneCommand, m_frameCommands) == (sizeof(void*) == 8 ? 80 : 0x30));
C_ASSERT(sizeof(CEEOneCommand) == (sizeof(void*) == 8 ? 104 : 0x40));
