#include "CEEStaticProgram.h"

#include <stdlib.h>

#include "IEECommand.h"

// 0xCC2A20
CEEStaticProgram::CEEStaticProgram(CEEGlobalData* pGlobalData)
    : CEESourceList(pGlobalData)
{
}

// 0xCA42B0
CEEStaticProgram::~CEEStaticProgram()
{
    for (LList<IEECommand*>::Type::iterator it = m_commands.begin(); it != m_commands.end(); )
    {
        free(*it);  // commands have no destructor; the blocks are freed only
        it = m_commands.erase(it);
    }
}

// 0xCA6C70
void CEEStaticProgram::RebuildCommands()
{
    EvaluateSources();

    for (LList<IEECommand*>::Type::iterator it = m_commands.begin(); it != m_commands.end(); )
    {
        free(*it);
        it = m_commands.erase(it);
    }

    for (LList<SEESourceRecord*>::Type::iterator it = m_sources.begin(); it != m_sources.end(); ++it)
        m_commands.push_back((*it)->CreateCommand());
}

// 0xCA3510
void CEEStaticProgram::Execute(void* pTarget)
{
    for (LList<IEECommand*>::Type::iterator it = m_commands.begin(); it != m_commands.end(); ++it)
        (*it)->Execute(pTarget);
}
