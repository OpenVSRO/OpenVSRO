#include "client/renderer/GfxTypes.h"
#include "STexDescEG.h"
#include "STexData.h"
#include "BSLib/BSDebug.h"   // BSAssertDialog (0x49E490)

namespace
{
    const char kSTexDescEGSourceFile[] = "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\ObjEngine.cpp";
}

// 0xBBDC20
STexDescEG::STexDescEG()
{
    pPage = NULL;
    bReleased = 1;
}

// 0xBBDC30
STexDescEG::~STexDescEG()
{
    if ( !bReleased && !BSAssertDialog(269, kSTexDescEGSourceFile, "bReleased") )
        __debugbreak();
}

// 0xBBDC10
GfxTexture* STexDescEG::GetTexture() const
{
    return pPage ? pPage->pTexture : NULL;
}
