#pragma once

#include <windows.h>
#include <stddef.h>

// CGScript derives from CGWnd alone: its member pointers are one code address (the original stores the
// handlers' plain addresses in its function table).
class __single_inheritance CGScript;
class CScriptCommandBase;
class CStringProcessW;
struct STRING_SEPARATORS_W;

// The execute handler of a script command ("Process_<token>" in CGScript's function table): runs pCommand
// on the script. -1 stops the script, 2 ends this frame's run after the command, anything else continues.
typedef int (CGScript::*PFN_SCRIPT_PROCESS)(CScriptCommandBase* pCommand);
// The parse handler of a script token ("<token>" in CGScript's function table): allocates the token's
// SC_* command into *ppCommand and reads its arguments from the rest of pLine.
typedef void (CGScript::*PFN_SCRIPT_PARSE)(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                            STRING_SEPARATORS_W* pSeparators);

// A value of CGScript's function table: the parse handler of a token or the execute handler of
// "Process_<token>" (one code address either way).
union UScriptFunction
{
    PFN_SCRIPT_PARSE   pfnParse;
    PFN_SCRIPT_PROCESS pfnProcess;
};
C_ASSERT(sizeof(PFN_SCRIPT_PROCESS) == (sizeof(void*) == 8 ? 8 : 4));
C_ASSERT(sizeof(UScriptFunction) == (sizeof(void*) == 8 ? 8 : 4));

// CScriptCommandBase (RTTI .?AVCScriptCommandBase@@, vftable 0xD82FA0 with one slot: the virtual
// destructor). The base of the 53 SC_* script commands a CGScript parses from a script line
// (`<seconds> <token> args...`) and queues by time. Its constructor and destructor exist only inlined
// (the emissions 0x503590 / 0x504510 are unreferenced). sizeof 0x0C; the SC_* add their arguments.
class CScriptCommandBase
{
public:
    CScriptCommandBase() : m_pfnProcess(NULL), m_dwTimeMs(0) {}
    virtual ~CScriptCommandBase() {}

    PFN_SCRIPT_PROCESS m_pfnProcess;   // +0x04 the "Process_" handler of the command's token
    DWORD              m_dwTimeMs;     // +0x08 the script time the command runs at (ms)
};

C_ASSERT(offsetof(CScriptCommandBase, m_pfnProcess) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CScriptCommandBase, m_dwTimeMs) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(sizeof(CScriptCommandBase) == (sizeof(void*) == 8 ? 24 : 0x0C));
