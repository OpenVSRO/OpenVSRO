#include "CPrimBone.h"

// 0xBFB930
CPrimBone::CPrimBone()
{
    // CPrimNode() has run (vftable, empty child list, null bone record / parent / pose, base format word
    // 0x1FFFF). A bone retags the format word (CSubPrim::m_field04) with its own format.
    m_field04 = 0x10001;   // format type 1 = bone
}

// slot 0 (0xBFB990): base CPrimNode teardown + compiler-emitted scalar deleting thunk.
CPrimBone::~CPrimBone()
{
}
