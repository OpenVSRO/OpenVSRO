#include "CEEObject.h"

// 0x00E0FBC0 (name string 0x00E0FBB4)
const SEERuntimeClass CEEObject::classCEEObject = { "CEEObject", sizeof(CEEObject), NULL, NULL };

// Installs the vftable only. The binary's standalone constructor body is dead (no callers); this default
// constructor reproduces the vptr store it would have done.
CEEObject::CEEObject()
{
}

// 0xCC4C50
const SEERuntimeClass* CEEObject::GetRuntimeClass()
{
    return &classCEEObject;
}
