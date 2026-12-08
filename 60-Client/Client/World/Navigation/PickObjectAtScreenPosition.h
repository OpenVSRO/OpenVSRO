#pragma once

class CIGIDObject;

// 0x78EE20 (free, cdecl; GInterface.cpp range): the object under the screen point (x, y). Nine world
// rays are cast through a 3 x 3 grid around the point (1.6% of the back buffer apart) against every
// object of the CIGIDObject list (IntersectRay); the nearest hit wins, the centre ray's hit over the
// others. Inactive objects are skipped; characters, monsters and COS only while their state 0 is
// active. nFlags 0 (a plain click) also skips the local player and its ride and tests every character
// that way; nFlags 1 tests only monsters and COS so. A picked character with a rider gives the rider.
// NULL: nothing under the point.
CIGIDObject* PickObjectAtScreenPosition(int x, int y, int nFlags);
