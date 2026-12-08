#include "D3DDeviceCombo.h"

// 0xBB27C0: vftable only (never called directly; inlined by CD3DEnumeration::EnumerateDeviceCombos,
// which fills the scalars and the six lists right after the allocation). The members are intentionally
// left uninitialised here, as in the original.
D3DDeviceCombo::D3DDeviceCombo()
{
}

// 0xBB2680 (scalar deleting dtor 0xBB26F0, compiler re-emitted): delete each non-NULL option list in
// declaration order.
D3DDeviceCombo::~D3DDeviceCombo()
{
    if (pDepthStencilFormatList)
        delete pDepthStencilFormatList;
    if (pMultiSampleTypeList)
        delete pMultiSampleTypeList;
    if (pMultiSampleQualityList)
        delete pMultiSampleQualityList;
    if (pDSMSConflictList)
        delete pDSMSConflictList;
    if (pVertexProcessingTypeList)
        delete pVertexProcessingTypeList;
    if (pPresentIntervalList)
        delete pPresentIntervalList;
}
