#include "ICompoundObj.h"

// 0xC26DC0 (nondeleting destructor, slot 0 via scalar deleting thunk 0xC26DD0). The compiler stores
// the ICompoundObj vftable (0xE0D25C) to [this] and returns; no free, no base or member teardown
// (there is no base and no proven field past the vptr). EAX is left as its incoming machine value.
// An empty body reproduces this exactly; the scalar deleting thunk and the CRT free boundary
// (j__free 0xB42C7C) are compiler-emitted.
ICompoundObj::~ICompoundObj()
{
}

// 0xC1FBB0 (slot 59): xor eax,eax; ret 4. Return 0, ignore the argument, touch no object state.
int ICompoundObj::FindResourceKeyByKind(int /*nAttachKind*/)
{
    return 0;
}

// 0xC1FBC0 (slot 60): identical body, distinct interface operation.
int ICompoundObj::RemoveResourceByKind(int /*nAttachKind*/)
{
    return 0;
}

// 0xC1FBD0 (slot 61): identical body, distinct interface operation.
int ICompoundObj::RemoveResourceByKey(DWORD /*dwKey*/)
{
    return 0;
}
