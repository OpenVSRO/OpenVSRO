#include "SPackagePaymentData.h"

// 0x667120. The original fills the table on the first call (guard bit 0xEE9B64).
const DWORD* GetPaymentDeviceKinds()
{
    static const DWORD s_adwKinds[PAYMENT_DEVICE_COUNT] = { 1, 2, 2, 3, 2, 3, 4, 4, 4, 4, 4 };
    return s_adwKinds;
}

// 0x667CB0
DWORD SPackagePaymentData::HasDevice(int nDevice) const
{
    GetPaymentDeviceKinds();
    return dwDeviceMask & (1 << nDevice);
}

// 0x78EC50
void SPackagePaymentData::Reset()
{
    for (int i = 0; i < PAYMENT_DEVICE_COUNT; ++i)
        allPrice[i] = 0;
    dwDeviceMask = 0;
}

// 0x78ECE0
__int64 SPackagePaymentData::GetKind3Price() const
{
    for (int i = 0; i < PAYMENT_DEVICE_COUNT; ++i)
    {
        if ((dwDeviceMask & (1 << i)) && GetPaymentDeviceKinds()[i] == 3)
            return allPrice[i];
    }
    return 0;
}

// 0x78F140
void SPackagePaymentData::SetPrice(int nDevice, __int64 nPrice)
{
    if ( GetPaymentDeviceKinds()[nDevice] == 3 && GetKind3Price() )
        return;
    dwDeviceMask |= 1 << nDevice;
    if ( nDevice < PAYMENT_DEVICE_COUNT )
        allPrice[nDevice] = nPrice;
}
