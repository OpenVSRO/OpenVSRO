#include <windows.h>
#include "SOrientedBox.h"

// 0xBBEF30
void SOrientedBox::ComputeCorners()
{
    for ( int i = 0; i < 8; ++i )
    {
        corners[i].x = (i & 1) ? vMax.x : vMin.x;
        corners[i].y = (i & 2) ? vMax.y : vMin.y;
        corners[i].z = (i & 4) ? vMax.z : vMin.z;
    }
}
