#pragma once

#include <windows.h>

#include "IEECommand.h"

// SEECCodeP0 (RTTI .?AUSEECCodeP0@@, base IEECommand; vftable 0xE0EE80, the 5 IEECommand slots;
// sizeof 0x0C). A key command without a parameter: only its command id, the code the view / render
// switches of CEFElement and CEFEffect dispatch on ("ViewNone" .. "RenderLinkObj", factories 0xC92190
// .. 0xC92320).
struct SEECCodeP0 : public IEECommand
{
    explicit SEECCodeP0(int nCommandId)
    {
        m_nCommandId = nCommandId;
    }
};

C_ASSERT(sizeof(SEECCodeP0) == (sizeof(void*) == 8 ? 16 : 0x0C));
