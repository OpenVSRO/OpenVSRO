#include "SMapMarker.h"
#include "CTextureCache.h"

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

// Not in the original (fix): the original 0x611AA0 clears list nodes only.
void ClearMapDestinationMarkers(LList<SMapMarker*>::Type& markers)
{
    for ( LList<SMapMarker*>::Type::iterator it = markers.begin(); it != markers.end(); ++it )
    {
        SMapMarker* marker = *it;
        if ( marker->pTexNormal )
            ReleaseCachedTextureByName(marker->strTexture);
        if ( marker->apTexAlt[0] || marker->apTexAlt[1] )
        {
            const LString baseName = marker->strTexture.substr(0, marker->strTexture.size() - 4);
            if ( marker->apTexAlt[0] )
                ReleaseCachedTextureByName(baseName + "_focus.ddj");
            if ( marker->apTexAlt[1] )
                ReleaseCachedTextureByName(baseName + "_press.ddj");
        }
        delete marker;
    }
    markers.clear();
}
