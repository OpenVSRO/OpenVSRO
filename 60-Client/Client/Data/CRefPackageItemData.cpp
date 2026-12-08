#include "CRefPackageItemData.h"

#include <wchar.h>                              // _wcslwr_s

#include "gfxmainframe/String/StringProcessW.h"    // CStringProcessW
#include "RefDataString.h"               // SetRefDataString
#include "Client/Util/StringConvert.h"               // WideToLString
#include "CRefPricePolicyOfItem.h"

namespace
{
    // The (int, text) column pairs after the icon (read and dropped).
    const int REFPACKAGE_DROPPED_PAIRS = 4;
}

// 0x981040
SRefPackageItemData::SRefPackageItemData()
{
}

// 0x9810A0
SRefPackageItemData::~SRefPackageItemData()
{
}

// 0x981920
CRefPackageItemData::CRefPackageItemData()
{
    m_Payment.Reset();
}

// 0x9819C0
CRefPackageItemData::~CRefPackageItemData()
{
}

// 0x9809C0
SPackagePaymentData CRefPackageItemData::GetPaymentData() const
{
    return m_Payment;
}

// 0x9811F0
int CRefPackageItemData::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_Data.nService = pLine->ReadInt(NULL, true);
    m_Data.nID      = pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strCodeName, strToken.c_str(), REFDATA_FOLDER_NONE);
    m_Data.wSaleTag = (WORD)pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strExpandTerm, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strNameStrID, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_Data.strDescStrID, strToken.c_str(), REFDATA_FOLDER_NONE);

    // The icon column: lowercased in place, then as ANSI under "icon\".
    pLine->ReadToken(&strToken, pSeparators, true, false);
    _wcslwr_s(const_cast<wchar_t*>(strToken.c_str()), strToken.size() + 1);
    SetRefDataString(&m_Data.strAssocFileIcon, WideToLString(strToken).c_str(), REFDATA_FOLDER_ICON);

    for (int i = 0; i < REFPACKAGE_DROPPED_PAIRS; ++i)
    {
        pLine->ReadInt(NULL, true);
        pLine->ReadToken(&strToken, pSeparators, true, false);
    }
    return m_Data.nID;
}

// 0x981B00
void CRefPackageItemData::AddItem(CRefScrapOfPackageItemData* pScrap)
{
    m_vecItems.push_back(pScrap);
}

// 0x980D90
void CRefPackageItemData::ApplyPaymentData(CRefPricePolicyOfItem* pPrice)
{
    m_llPreviousCost = pPrice->GetData()->llPreviousCost;

    int nDevice = 0;
    while (!(pPrice->GetData()->nPaymentDevice & (1 << nDevice)))
    {
        if (++nDevice >= PAYMENT_DEVICE_COUNT)
            return;
    }

    __int64 llCost = pPrice->GetData()->llCost;
    if (GetPaymentDeviceKinds()[nDevice] != 3 || m_Payment.GetKind3Price() == 0)
    {
        m_Payment.dwDeviceMask |= 1 << nDevice;
        m_Payment.allPrice[nDevice] = llCost;
    }
}
