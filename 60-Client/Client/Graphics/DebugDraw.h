#pragma once

#include "SDebugDrawDevice.h"

// The debug-draw helpers of the object engine (0xBBB6B0..0xBBD9xx, beside CLogViewer). Every one of
// them is dead in the shipped client except SetEmissiveMaterialColor, which SWorld's debug overlays
// (terrain grid, tile attributes, navigation cells) call.

// 0x011116B4: the debug-draw device. Set only by the dead 0xBBB6B0, so it stays NULL.
extern SDebugDrawDevice* g_pDebugDrawDevice;

// 0xBBB6F0 (the index name SetWorldTranslation is wrong: it fills a D3DMATERIAL9): give the debug-draw
// device a material that is black except for the emissive colour (fRed, fGreen, fBlue, alpha 0).
void SetEmissiveMaterialColor(float fRed, float fGreen, float fBlue);
