#include "SMapMarker.h"

// 0x612670
SMapMarker::SMapMarker()
    : dwID(0),
      pTexture(NULL),
      pTexNormal(NULL),
      bBlink(0)
{
    apTexAlt[0] = NULL;
    apTexAlt[1] = NULL;
    quad.SetDepth(1.0f, 0.1f);
}

// 0x6127A0 (the strings free themselves)
SMapMarker::~SMapMarker()
{
}
