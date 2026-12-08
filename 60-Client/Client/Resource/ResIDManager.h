#pragma once

// ResIDManager.h: CResIDManager (RTTI .?AVCResIDManager@@, vftable 0xDDF1A4: the scalar deleting
// destructor only). Dead code in the client: the constructor 0x8B5BE0 has no caller and no other
// function uses the vftable; the obj ResIDManager.cpp (0x8B5BE0..0x8B5C20) holds only these three
// bodies. No member is written by the constructor, so the size beyond the vftable is unknown.

#include <windows.h>

// CResIDManager, size 4 as far as the binary shows.
class CResIDManager
{
public:
    // 0x8B5BE0
    CResIDManager();
    // 0x8B5BF0 (scalar deleting dtor 0x8B5C00)
    virtual ~CResIDManager();                                                   // 0
};
