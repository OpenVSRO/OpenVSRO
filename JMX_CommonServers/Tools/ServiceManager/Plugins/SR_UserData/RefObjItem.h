#pragma once

#include "RefObjCommon.h"

// An ItemData row: _RefObjCommon and _RefObjItem (RTTI RefObjItem : RefObjCommon, vftable
// 0x100A78D4, 1 slot: Parse; 0x520 bytes).
class RefObjItem : public RefObjCommon
{
public:
    // 0x10032680
    RefObjItem();

    // 0x10026AF0: the common columns, then the _RefObjItem ones.
    virtual bool Parse(CRefDataParser& parser);

public:
    DWORD       m_dwMaxStack;           // +1A8
    DWORD       m_dwReqGender;          // +1AC
    DWORD       m_dwReqStr;             // +1B0
    DWORD       m_dwReqInt;             // +1B4
    BYTE        m_byItemClass;          // +1B8 degree
    DWORD       m_dwSetID;              // +1BC
    DWORD       m_dwDur_L;              // +1C0
    DWORD       m_dwDur_U;              // +1C4
    float       m_fPD_L;                // +1C8
    float       m_fPD_U;                // +1CC
    float       m_fPDInc;               // +1D0
    DWORD       m_dwER_L;               // +1D4
    DWORD       m_dwER_U;               // +1D8
    float       m_fERInc;               // +1DC
    float       m_fPAR_L;               // +1E0
    float       m_fPAR_U;               // +1E4
    float       m_fPARInc;              // +1E8
    DWORD       m_dwBR_L;               // +1EC
    DWORD       m_dwBR_U;               // +1F0
    float       m_fMD_L;                // +1F4
    float       m_fMD_U;                // +1F8
    float       m_fMDInc;               // +1FC
    float       m_fMAR_L;               // +200
    float       m_fMAR_U;               // +204
    float       m_fMARInc;              // +208
    float       m_fPDStr_L;             // +20C
    float       m_fPDStr_U;             // +210
    float       m_fMDInt_L;             // +214
    float       m_fMDInt_U;             // +218
    DWORD       m_dwQuivered;           // +21C
    DWORD       m_adwAmmo_TID4[5];      // +220
    DWORD       m_dwSpeedClass;         // +234
    DWORD       m_dwTwoHanded;          // +238
    DWORD       m_dwRange;              // +23C
    DWORD       m_dwPAttackMin_L;       // +240
    DWORD       m_dwPAttackMin_U;       // +244
    DWORD       m_dwPAttackMax_L;       // +248
    DWORD       m_dwPAttackMax_U;       // +24C
    float       m_fPAttackInc;          // +250
    DWORD       m_dwMAttackMin_L;       // +254
    DWORD       m_dwMAttackMin_U;       // +258
    DWORD       m_dwMAttackMax_L;       // +25C
    DWORD       m_dwMAttackMax_U;       // +260
    float       m_fMAttackInc;          // +264
    float       m_fPAStrMin_L;          // +268
    float       m_fPAStrMin_U;          // +26C
    float       m_fPAStrMax_L;          // +270
    float       m_fPAStrMax_U;          // +274
    float       m_fMAInt_Min_L;         // +278
    float       m_fMAInt_Min_U;         // +27C
    float       m_fMAInt_Max_L;         // +280
    float       m_fMAInt_Max_U;         // +284
    DWORD       m_dwHR_L;               // +288
    DWORD       m_dwHR_U;               // +28C
    float       m_fHRInc;               // +290
    DWORD       m_dwCHR_L;              // +294
    DWORD       m_dwCHR_U;              // +298
    DWORD       m_adwParam[20];         // +29C
    std::string m_astrDesc128[20];      // +2EC
    BYTE        m_byMaxMagicOptCount;   // +51C
    BYTE        m_byChildItemCount;     // +51D
};
