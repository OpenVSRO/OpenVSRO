#include "CSObject.h"

// 0x8BA310
CSObject::CSObject()
    : m_dwObjectFlags(0)
    , m_byState24(0)
{
}

// 0x8BA330
CSObject::~CSObject()
{
}

// 0x5D2A40 (slot 2): scalar deleting destructor emitted from the virtual ~CSObject: ~CSObject, then
// MemCacheFree (0xB96130) of this when flags bit 0 is set.
