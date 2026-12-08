#include "D3DDeviceInfo.h"

#include "D3DDeviceCombo.h"   // the owned element type (deleted by the destructor)

// 0xBB27B0: vptr only; EnumerateDevices inlines this and then fills the object.
D3DDeviceInfo::D3DDeviceInfo()
{
}

// 0xBB2BC0
D3DDeviceInfo::~D3DDeviceInfo()
{
    if (pDeviceComboList)
    {
        for (UINT i = 0; i < pDeviceComboList->Count(); ++i)
        {
            D3DDeviceCombo* pCombo = (D3DDeviceCombo*)pDeviceComboList->GetPtr(i);
            if (pCombo)
                delete pCombo;
        }
        delete pDeviceComboList;
    }
}
