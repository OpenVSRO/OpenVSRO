#include "IPrim.h"

// 0xBC4EE0 (scalar deleting destructor 0xBC4EF0, vftable slot 0)
// The body only reinstalls the vptr; there is no field cleanup. The scalar deleting thunk the compiler
// emits for slot 0 performs the operator delete (j__free) and returns this when its flags bit 0 is set.
IPrim::~IPrim()
{
}
