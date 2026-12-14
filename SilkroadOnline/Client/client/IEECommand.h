#pragma once

#include <windows.h>

struct IEEParameter;

// IEECommand (RTTI .?AUIEECommand@@, vftable 0x00E0ED00, 5 slots). Root of the easy-effect commands
// (SEECommandP1<T>, SEECFuncP0<T>, SEECFuncP1<T,P>, ...): a command is made by the factory of its
// command type (SEECommandType::m_pfnCreate), bound to one or two parameters
// (SEESourceRecord::CreateCommand), numbered within its frame by the programs (m_nIndex) and run
// against its target each frame (Execute). Commands are released with free() - no virtual destructor.
// The derived classes keep their own members from +0x0C (SEECommandP1<T>::BindParameter0 0xC90C60
// stores the bound value at +0x0C; SEECFuncP0<T> keeps its function at +0x0C). The constructor
// (0xC8FC50, dead) only installs the vftable; neither field is initialised by it.
struct IEECommand
{
public:
    IEECommand();

    // 0xC8FC60 (vslot 0): bind the first parameter (default: ignore it).
    virtual void BindParameter0(IEEParameter* pParam);
    // 0xC8FC70 (vslot 1): bind the second parameter (default: ignore it).
    virtual void BindParameter1(IEEParameter* pParam);
    // 0xC8FC80 (vslot 2): the bound first value (default NULL).
    virtual void* GetParameter0();
    // 0xC8FC90 (vslot 3): the bound second value (default NULL).
    virtual void* GetParameter1();
    // 0xC8FCA0 (vslot 4): run the command on its target (default: nothing).
    virtual void Execute(void* pTarget);

public:
    int     m_nCommandId; // +04 the id of the command's kind (set by its factory); CEFElement's key
                          //     interpreter and the render switch of CEFEffect dispatch on it
    int     m_nIndex;   // +08 position of the command within its frame (CEEProgram / CEEOneCommand)
};

C_ASSERT(sizeof(IEECommand) == (sizeof(void*) == 8 ? 16 : 0x0C));
