#include "Tools/ServiceManager/Framework/SMCSetting.h"

// 0x4ED1C0 (dynamic initializer sub_4217C0)
sSMCSetting g_SMCSetting;

// 0x45EFE0
sSMCSetting::~sSMCSetting()
{
    for (SMCSettingSectionMap::iterator it = mapSection.begin(); it != mapSection.end(); ++it)
        delete it->second;
}

// 0x45F1C0
void sSMCSetting::SetValue(const char* pszSection, const char* pszKey, const char* pszValue)
{
    std::string strSection(pszSection);
    SMCSettingSectionMap::iterator it = mapSection.find(strSection);
    if (it == mapSection.end())
    {
        SMCSettingValueMap* pValues = new SMCSettingValueMap;
        pValues->insert(SMCSettingValueMap::value_type(std::string(pszKey),
                                                       std::string(pszValue)));
        mapSection.insert(SMCSettingSectionMap::value_type(strSection, pValues));
        it = mapSection.find(strSection);
    }
    it->second->insert(SMCSettingValueMap::value_type(std::string(pszKey), std::string(pszValue)));
}
