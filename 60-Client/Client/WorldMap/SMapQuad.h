#pragma once

#include "Client/Interface/Controls/SIFVertex.h"

// SMapQuad: four pre-transformed vertices drawn as a triangle fan (DrawPrimitiveUP, 2 primitives),
// clockwise from the top left. The world map windows (CNIFWorldMap, CIFWorldMap) keep their map
// tiles, markers, overlays and guild marks in them. No RTTI; name ours.
struct SMapQuad
{
    SIFVertex aVertices[4];

    // The positions: the rectangle (left, top) .. (right, bottom).
    void SetRect(float left, float top, float right, float bottom)
    {
        aVertices[0].x = left;
        aVertices[0].y = top;
        aVertices[1].x = right;
        aVertices[1].y = top;
        aVertices[2].x = right;
        aVertices[2].y = bottom;
        aVertices[3].x = left;
        aVertices[3].y = bottom;
    }
    // The positions move by (dx, dy).
    void Offset(float dx, float dy)
    {
        for ( int i = 0; i < 4; ++i )
        {
            aVertices[i].x += dx;
            aVertices[i].y += dy;
        }
    }
    // Every vertex gets depth z and reciprocal w rhw.
    void SetDepth(float z, float rhw)
    {
        for ( int i = 0; i < 4; ++i )
        {
            aVertices[i].z = z;
            aVertices[i].rhw = rhw;
        }
    }
    // The texture coordinates: (u0, v0) .. (u1, v1), in the order of the positions.
    void SetTexRect(float u0, float v0, float u1, float v1)
    {
        aVertices[0].u = u0;
        aVertices[0].v = v0;
        aVertices[1].u = u1;
        aVertices[1].v = v0;
        aVertices[2].u = u1;
        aVertices[2].v = v1;
        aVertices[3].u = u0;
        aVertices[3].v = v1;
    }
};

C_ASSERT(sizeof(SMapQuad) == 0x60);
