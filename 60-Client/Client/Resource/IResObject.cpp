#include "IResObject.h"

// 0x00BC7F80
IResObject::IResObject()
{
    // Install the vftable only; no fields.
}

// 0x00BCA590 (scalar deleting destructor 0x00BCA5A0)
IResObject::~IResObject()
{
    // Reinstall the vftable only; no cleanup. The deleting thunk (slot 0) frees this when its flags
    // bit 0 is set and returns the original this.
}
