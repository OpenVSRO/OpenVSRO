#pragma once

// LDIBVIDEO.h: CLDIBVIDEO (RTTI .?AVCLDIBVIDEO@@, base CLBaseVideo, vftable 0xE0951C: the scalar
// deleting destructor only; 0x13D8 bytes), the windowed 2D video level: the frame buffer is a GDI DIB
// (CLDibMem) drawn to the window. Code in the LDibMem.cpp obj range (0xBAD170..0xBAD1D0); file named
// after the class. Member names ours.

#include "gfx/gfxmainframe/LBaseVideo.h"
#include "gfx/gfxmainframe/LDibMem.h"

class CLDIBVIDEO : public CLBaseVideo
{
public:
    // 0xBAD170
    CLDIBVIDEO();
    // 0xBAD190 (scalar deleting 0xBAD1D0)
    virtual ~CLDIBVIDEO();                                                      // 0

public:
    char*       m_pszFileName;      // +13A4 set only by the dead 0xBAB440 (the argument with the ".mmc"
                                    //       extension, made into a static buffer)
    DWORD       m_dw13A8;           // +13A8 not used
    CLDibMem    m_DibMem;           // +13AC the window frame buffer
};

C_ASSERT(sizeof(CLDIBVIDEO) == (sizeof(void*) == 8 ? 5176 : 0x13D8));
