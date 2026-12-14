#pragma once

#include <windows.h>
#include <stddef.h>

// DNameNode (RTTI .?AVDNameNode@@, vftable 0x00E052DC, 3 slots all __purecall). Abstract polymorphic
// root, no base. Minimum proven extent 0x08; exact sizeof unproven. The only recovered body is the
// constructor (0x00B6D785), which IDA marks dead/unreferenced; it is reproduced here so the class is
// constructible. The three virtual slots are pure (no concrete bodies exist in the binary).
class DNameNode
{
public:
    // 0x00B6D785: install the vftable and zero m_initialState.
    DNameNode();

    // The vftable has EXACTLY three slots, all __purecall; there is NO destructor slot, so none is
    // declared here (adding one would shift the three slots and change the vtable layout).
    // slots 0,1,2 (0xB436FD __purecall): three distinct abstract virtuals; signatures unknown.
    virtual void NameNodeVFunc0() = 0;
    virtual void NameNodeVFunc1() = 0;
    virtual void NameNodeVFunc2() = 0;

public:
    int m_initialState;  // +0x04  zeroed by the constructor; meaning not established
};

C_ASSERT(offsetof(DNameNode, m_initialState) == (sizeof(void*) == 8 ? 8 : 0x04));
