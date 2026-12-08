#pragma once

// SPackagePaymentData.h: the prices of a shop package by payment device (CRefPackageItemData
// +0xD0, filled from refpricepolicyofitem.txt by CRefPackageItemData::ApplyPaymentData; copied out
// by GetPaymentData 0x9809C0). Name ours (no RTTI, no vtable). Bit i of dwDeviceMask set: the
// package can be paid with device i at allPrice[i]. One struct per file.

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, DWORD

enum
{
    PAYMENT_DEVICE_COUNT = 11,      // the devices of GetPaymentDeviceKinds
};

struct SPackagePaymentData
{
    // 0x667CB0 (index TestFlag): device nDevice is set (the kind table is made first, unused).
    DWORD HasDevice(int nDevice) const;
    // 0x78EC50 (index Reset): no device, every price 0 (dwPad04 is left as it is).
    void Reset();
    // 0x78ECE0 (index FindFirstKind3SlotValue): the price of the first set device of kind 3
    // (GetPaymentDeviceKinds); 0 when there is none.
    __int64 GetKind3Price() const;
    // 0x78F140 (index SetActionParameter): device nDevice can pay nPrice - unless it is a kind-3 device
    // and a kind-3 price is already set.
    void SetPrice(int nDevice, __int64 nPrice);

    DWORD   dwDeviceMask;                       // +00
    DWORD   dwPad04;                            // +04 never written
    __int64 allPrice[PAYMENT_DEVICE_COUNT];     // +08
};

C_ASSERT(FIELD_OFFSET(SPackagePaymentData, allPrice) == 0x08);
C_ASSERT(sizeof(SPackagePaymentData) == 0x60);

// 0x667120 (index GetTypeCountTable; a function-local static table): the kind of each payment
// device, PAYMENT_DEVICE_COUNT entries.
const DWORD* GetPaymentDeviceKinds();
