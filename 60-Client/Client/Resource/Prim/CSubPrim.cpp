#include "CSubPrim.h"

// 0xBC4960
CSubPrim::CSubPrim()
{
    // Instruction order: install vptr, then +0x08 = 0, then +0x04 = 0x0001FFFF.
    m_field08 = 0;
    m_field04 = 0x0001FFFF;
}

// 0xBC4980 (scalar deleting destructor 0xBC4F10)
CSubPrim::~CSubPrim()
{
    // Reinstall the vftable only; both scalar fields are left as-is. No cleanup, no free.
}

// 0xBC4950: one-byte `ret`; no observable effect. (Slot 3; CPrimNode overrides it as Release.)
void CSubPrim::Release()
{
}
