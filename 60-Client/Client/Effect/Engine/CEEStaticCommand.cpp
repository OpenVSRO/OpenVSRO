#include "CEEStaticCommand.h"

#include <stdlib.h>

#include "IEECommand.h"

// 0xCA1BD0
CEEStaticCommand::~CEEStaticCommand()
{
    if (m_pCommand)
    {
        free(m_pCommand);   // commands have no destructor; the block is freed only
        m_pCommand = NULL;
    }
}

// 0xCA44E0
void CEEStaticCommand::RebuildCommands()
{
    if (m_pCommand)
    {
        free(m_pCommand);
        m_pCommand = NULL;
    }
    m_pCommand = m_record.CreateCommand();
}
