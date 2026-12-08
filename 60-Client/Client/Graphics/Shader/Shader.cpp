#include "Shader.h"
#include <intrin.h>           // __debugbreak
#include "BSLib/BSDebug.h"   // BSAssertDialog (0x49E490)

// 0xC81970
HRESULT AssembleShader(const void* pSrcData, UINT nSrcLen, ID3DXBuffer** ppShader)
{
    HRESULT hr = D3DXAssembleShader(static_cast<LPCSTR>(pSrcData), nSrcLen, NULL, NULL, 0, ppShader, NULL);   // 0xAC5F32
    if (hr != D3D_OK)
    {
        if (!BSAssertDialog(11, "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\Shader.cpp",
                            "Failed to assemble VertexShader from file"))
            __debugbreak();
    }
    return hr;
}
