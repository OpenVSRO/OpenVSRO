#include "DNameNode.h"

// 0x00B6D785
DNameNode::DNameNode()
{
    // Install the vftable (compiler-emitted), then zero m_initialState.
    m_initialState = 0;
}
