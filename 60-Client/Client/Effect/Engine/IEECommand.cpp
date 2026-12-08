#include "IEECommand.h"

// 0xC8FC50 (dead): installs the vftable only.
IEECommand::IEECommand()
{
}

// 0xC8FC60
void IEECommand::BindParameter0(IEEParameter* /*pParam*/)
{
}

// 0xC8FC70
void IEECommand::BindParameter1(IEEParameter* /*pParam*/)
{
}

// 0xC8FC80
void* IEECommand::GetParameter0()
{
    return NULL;
}

// 0xC8FC90
void* IEECommand::GetParameter1()
{
    return NULL;
}

// 0xC8FCA0
void IEECommand::Execute(void* /*pTarget*/)
{
}
