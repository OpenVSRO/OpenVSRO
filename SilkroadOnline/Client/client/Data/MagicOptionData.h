#pragma once

// MagicOptionData.h: CMagicOptionData, one row of magicoption.txt (a magic option: name,
// attribute, level, probability, parameters and the item groups it applies to). Obj
// MagicOptionData.cpp (0x97AF70..0x97B430; 0x97B280 / 0x97B2F0 / 0x97B370 / 0x97B3C0 / 0x97B3E0 are
// another record's, not this class's). Created and read by the data loader 0x952890
// (GlobalDataManager.cpp, data type 24: new 0x1E4), filed under the ID Read returns; GetData is
// read by CIFScrollManager 0x813F90 and CGInterface 0x814120.

#include <windows.h>

// MagicOptionRecord.h: SMagicOptionRecord, the data part of CMagicOptionData (MagicOptionData.h).
// No RTTI; name ours, member names after the server's _RefMagicOpt columns (magicoption.txt has
// no header line; 49 columns = the server's: Service, ID, MOptName128, AttrType, MLevel, Prob,
// Weight, Param1..16, ExcFunc1..6, AvailItemGroup1 / ReqClass1 .. 10). Unlike the server row
// (RefMagicOpt: Service first, group / class pairs, narrow strings) the client keeps no Service,
// wide strings, and the ten groups before the ten classes. Implicit constructor 0x97AF70 and
// destructor 0x97AFF0 (out of line, called by CMagicOptionData's).


#include "BSLib/PoolStl.h"          // LWString

// SMagicOptionRecord (0x1E0)
struct SMagicOptionRecord
{
    int         nID;                        // +000 ID
    LWString    strMOptName128;             // +004 MOptName128 (MATTR_... code name)
    LWString    strAttrType;                // +020 AttrType
    int         nMLevel;                    // +03C MLevel
    float       fProb;                      // +040 Prob
    int         nWeight;                    // +044 Weight
    int         anParam[16];                // +048 Param1..Param16
    int         anExcFunc[6];               // +088 ExcFunc1..ExcFunc6
    LWString    astrAvailItemGroup[10];     // +0A0 AvailItemGroup1..10
    int         anReqClass[10];             // +1B8 ReqClass1..10
};

C_ASSERT(FIELD_OFFSET(SMagicOptionRecord, astrAvailItemGroup) == (sizeof(void*) == 8 ? 176 : 0xA0));
C_ASSERT(FIELD_OFFSET(SMagicOptionRecord, anReqClass) == (sizeof(void*) == 8 ? 496 : 0x1B8));
C_ASSERT(sizeof(SMagicOptionRecord) == (sizeof(void*) == 8 ? 536 : 0x1E0));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CMagicOptionData (vftable 0xDE112C, 1 slot), size 0x1E4.
class CMagicOptionData
{
public:
    // 0x97B380
    CMagicOptionData();
    // 0x97B0A0 (scalar deleting dtor 0x97B3A0)
    virtual ~CMagicOptionData();                                                // 0

    // 0x97B3D0
    SMagicOptionRecord* GetData();
    // 0x97B0B0: the 48 columns after the Service column. Returns the ID column.
    int Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SMagicOptionRecord m_Data;  // +04
};

C_ASSERT(sizeof(CMagicOptionData) == (sizeof(void*) == 8 ? 544 : 0x1E4));
