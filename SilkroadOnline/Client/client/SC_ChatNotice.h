#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"        // LWString
#include "CScriptCommandBase.h"

// SC_ChatNotice (RTTI .?AVSC_ChatNotice@@): the S_ChatNotice command of a CGScript:
// `S_ChatNotice <text in quotes>`: a notice line (the notify window of the interface).
// Parsed by CGScript::Parse_S_ChatNotice (0x5119E0),
// run by CGScript::Process_S_ChatNotice (0x50EAD0). sizeof 0x28.
class SC_ChatNotice : public CScriptCommandBase
{
public:
    // 0x50A970 (inline); scalar deleting destructor 0x50C210
    SC_ChatNotice() {}

    LWString m_strText;                     // +0x0C CGScript::ExpandText
};

C_ASSERT(offsetof(SC_ChatNotice, m_strText) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(sizeof(SC_ChatNotice) == (sizeof(void*) == 8 ? 56 : 0x28));
