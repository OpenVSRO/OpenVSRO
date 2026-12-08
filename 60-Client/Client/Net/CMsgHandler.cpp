#include "CMsgHandler.h"

// 0x00BA3BF0
CMsgHandler::CMsgHandler()
{
    // mov eax, ecx; mov dword ptr [eax], offset CMsgHandler::`vftable'; retn. The compiler installs the
    // abstract vptr (whose one slot is __purecall) automatically for this constructor.
}
