#pragma once

#include <windows.h>

struct SAttachmentInfo;
struct ObjGeneralInfo;

// IResObject (RTTI .?AVIResObject@@, vftable 0x00E0B0F4, 5 slots). Abstract polymorphic root, no base
// (not derived from IUnknown / IResourceMgr / CResObject). vptr-only: proven extent 0x04, no fields.
// Base of CResObject and friends (their own batches).
class IResObject
{
public:
    // 0x00BC7F80: install the vftable. Returns this. (IDA marks the standalone copy dead.)
    IResObject();

    // 0x00BCA590 (slot 0 scalar deleting destructor 0x00BCA5A0): the ordinary destructor only
    // reinstalls the vftable. The scalar deleting thunk frees this when its flags bit 0 is set and
    // returns the original this.
    virtual ~IResObject();

    // slots 1..4 (0xB436FD __purecall): four distinct abstract virtuals (CResObject implements them):
    // the packed type the resource manager makes a compound of (CreateCompoundByType), the general info
    // the compound applies (ApplyGeneralInfo), the attachment block (NULL unless attachable) and the
    // animation reset.
    virtual int         GetPackedType() = 0;
    virtual const ObjGeneralInfo* GetGeneralInfo() = 0;
    virtual const SAttachmentInfo* GetAttachmentInfo() = 0;
    virtual void        ResetAnimations() = 0;
};

C_ASSERT(sizeof(IResObject) == (sizeof(void*) == 8 ? 8 : 0x04));
