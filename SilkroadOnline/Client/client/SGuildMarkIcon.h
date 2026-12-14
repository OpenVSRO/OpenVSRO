#pragma once

#include <stddef.h>           // offsetof
#include "SMapQuad.h"

struct IDirect3DTexture9;

// SGuildMarkIcon (0x64; constructor 0x610930): one guild emblem inside a fortress guild mark frame of
// the world map (SGuildMarkGroup +0x90). No RTTI; name ours.
struct SGuildMarkIcon
{
    // 0x610930: no texture; the quad at depth 1.0 / rhw 0.1 with the full texture.
    SGuildMarkIcon()
        : pTexture(NULL)
    {
        quad.SetDepth(1.0f, 0.1f);
        quad.SetTexRect(0.0f, 0.0f, 1.0f, 1.0f);
    }

    IDirect3DTexture9*  pTexture;   // +0x00 the emblem (owned by the guild record)
    SMapQuad            quad;       // +0x04
};

C_ASSERT(offsetof(SGuildMarkIcon, quad) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(SGuildMarkIcon) == (sizeof(void*) == 8 ? 104 : 0x64));
