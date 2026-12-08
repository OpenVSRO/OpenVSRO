#include "D3DAdapterInfo.h"

#include "D3DDeviceInfo.h"   // the owned element type (deleted by the destructor)

// 0xBB27A0: vptr only; Enumerate inlines this and then fills the object.
D3DAdapterInfo::D3DAdapterInfo()
{
}

// 0xBB2B30
D3DAdapterInfo::~D3DAdapterInfo()
{
    if (pDisplayModeList)
        delete pDisplayModeList;      // AL_VALUE: frees the array only (no owned elements)

    if (pDeviceInfoList)
    {
        for (UINT i = 0; i < pDeviceInfoList->Count(); ++i)
        {
            D3DDeviceInfo* pDeviceInfo = (D3DDeviceInfo*)pDeviceInfoList->GetPtr(i);
            if (pDeviceInfo)
                delete pDeviceInfo;
        }
        delete pDeviceInfoList;
    }
}
