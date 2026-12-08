#include "CPrimDummy.h"

// 0xBFB960
CPrimDummy::CPrimDummy()
{
    // CPrimNode() has run (vftable, empty child list, null bone record / parent / pose, base format word
    // 0x1FFFF). A dummy retags the format word (CSubPrim::m_field04) with its own format.
    m_field04 = 0x10002;   // format type 2 = dummy
}

// slot 0 (0xBFB9B0): base CPrimNode teardown + compiler-emitted scalar deleting thunk.
CPrimDummy::~CPrimDummy()
{
}
