#pragma once

#include <d3d9.h>     // D3DDISPLAYMODE

// 0x835510 (free, cdecl; index ApplyClientResolution): switch the client to the resolution of *pMode
// (the option windows): in a window the frame gets a caption and is resized around the new client
// area, centred on the screen; then the interface resources and the video object take the size.
void ApplyClientResolution(D3DDISPLAYMODE* pMode);
