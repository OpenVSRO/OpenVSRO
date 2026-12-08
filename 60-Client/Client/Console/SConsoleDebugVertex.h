#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof

// SConsoleDebugVertex: a D3DFVF_XYZ | D3DFVF_DIFFUSE vertex of the debug grid the console builds
// around the local player ("Liner_Draw", CIFConsole::BuildTerrainDebugTriangles) and draws as a
// wireframe triangle list (CIFConsole::RenderDebugTriangles). No RTTI; the name is ours.
struct SConsoleDebugVertex
{
    float x;            // +0x00
    float y;            // +0x04
    float z;            // +0x08
    DWORD dwColor;      // +0x0C ARGB
};
C_ASSERT(sizeof(SConsoleDebugVertex) == 0x10);
C_ASSERT(offsetof(SConsoleDebugVertex, dwColor) == 0x0C);
