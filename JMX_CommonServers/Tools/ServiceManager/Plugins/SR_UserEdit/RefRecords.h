#pragma once

#include <windows.h>

#include <string>
#include <vector>

class CRefDataParser;

// Registros de SR_GameRefData en el formato de texto del cliente (lo carga CGameRefData). Son
// propios del plugin: no tienen nada que ver con las clases homónimas de los servidores, que
// leen la base de datos.
//
// Cada registro tiene una sola virtual, Read (ranura 0): lee sus columnas, en orden, con el
// CRefDataParser. Read asigna cada campo antes de mirar si la columna existía y devuelve false
// en la primera que falta. Los destructores no son virtuales: los mapas de CGameRefData borran
// cada registro con su tipo exacto.

// Tipo de objeto: CashItem, Bionic y TypeID1..TypeID4 en una palabra, como el TypeID del
// cliente (CashItem + Bionic << 1 + TypeID1 << 2 + TypeID2 << 5 + TypeID3 << 7 + TypeID4 << 11).
// Los constructores de los registros lo dejan a 0.
struct RefTypeID
{
    RefTypeID()
    {
        wValue = 0;
    }

    union
    {
        struct
        {
            WORD CashItem : 1;
            WORD Bionic : 1;
            WORD TypeID1 : 3;
            WORD TypeID2 : 2;
            WORD TypeID3 : 4;
            WORD TypeID4 : 5;
        };
        WORD wValue;
    };
};

// RefObjCommon (vtable 0x100BBF4C, 424 bytes): columnas comunes de CharacterData.txt e
// ItemData.txt (las del _RefObjCommon, sin Link). Constructor 0x10045590.
struct RefObjCommon
{
    RefObjCommon() {}

    // 0x100394C0
    virtual bool Read(CRefDataParser& parser);

    BYTE            Service;                    // +4
    RefTypeID       TypeID;                     // +6
    int             ID;                         // +8   clave del mapa
    std::string     CodeName128;                // +12
    std::string     ObjName128;                 // +40
    std::string     OrgObjCodeName128;          // +68
    DWORD           dwOrgObjLink;               // +96  no es columna: Read lo pone a 0
    std::string     NameStrID128;               // +100 clave de texto del nombre
    std::string     DescStrID128;               // +128
    int             DecayTime;                  // +156
    BYTE            Country;                    // +160
    int             Rarity;                     // +164
    BYTE            CanTrade;                   // +168
    BYTE            CanSell;                    // +169
    BYTE            CanBuy;                     // +170
    BYTE            CanBorrow;                  // +171
    BYTE            CanDrop;                    // +172
    BYTE            CanPick;                    // +173
    BYTE            CanRepair;                  // +174
    BYTE            CanRevive;                  // +175
    BYTE            CanUse;                     // +176
    BYTE            CanThrow;                   // +177
    int             Price;                      // +180
    int             CostRepair;                 // +184
    int             CostRevive;                 // +188
    int             CostBorrow;                 // +192
    int             KeepingFee;                 // +196
    int             SellPrice;                  // +200
    int             ReqLevelType1;              // +204
    int             ReqLevel1;                  // +208
    int             ReqLevelType2;              // +212
    int             ReqLevel2;                  // +216
    int             ReqLevelType3;              // +220
    int             ReqLevel3;                  // +224
    int             ReqLevelType4;              // +228
    int             ReqLevel4;                  // +232
    int             MaxContain;                 // +236
    int             RegionID;                   // +240
    int             Dir;                        // +244
    int             OffsetX;                    // +248
    int             OffsetY;                    // +252
    int             OffsetZ;                    // +256
    int             Speed1;                     // +260
    int             Speed2;                     // +264
    int             Scale;                      // +268
    int             BCHeight;                   // +272
    int             BCRadius;                   // +276
    int             EventID;                    // +280
    std::string     AssocFileObj128;            // +284
    std::string     AssocFileDrop128;           // +312
    std::string     AssocFileIcon128;           // +340
    std::string     AssocFile1_128;             // +368
    std::string     AssocFile2_128;             // +396

    DWORD GetKey() const
    {
        return ID;
    }
};

// RefObjChar (vtable 0x100BBF54, 572 bytes): una fila de CharacterData.txt. Constructor
// (dentro de 0x10045130): el de RefObjCommon y CanStore a 0.
struct RefObjChar : public RefObjCommon
{
    RefObjChar() {}

    // 0x10039AE0
    virtual bool Read(CRefDataParser& parser);

    int             Lvl;                        // +424
    int             CharGender;                 // +428
    int             MaxHP;                      // +432
    int             MaxMP;                      // +436
    DWORD           adwNotRead[6];              // +440 la lectura no los toca
    BYTE            InventorySize;              // +464
    RefTypeID       CanStore;                   // +466 CanStore_TID1..4 en los campos TypeID1..4
    BYTE            CanBeVehicle;               // +468
    BYTE            CanControl;                 // +469
    BYTE            DamagePortion;              // +470
    WORD            MaxPassenger;               // +472
    int             AssocTactics;               // +476
    int             PD;                         // +480
    int             MD;                         // +484
    int             PAR;                        // +488
    int             MAR;                        // +492
    int             ER;                         // +496
    int             BR;                         // +500
    int             HR;                         // +504
    int             CHR;                        // +508
    int             ExpToGive;                  // +512
    int             CreepType;                  // +516
    int             Knockdown;                  // +520
    int             KO_RecoverTime;             // +524
    int             DefaultSkill[10];           // +528 DefaultSkill_1..10
    BYTE            TextureType;                // +568
};

// RefObjItem (vtable 0x100BBF5C, 1312 bytes): una fila de ItemData.txt. Constructor 0x100453D0.
struct RefObjItem : public RefObjCommon
{
    RefObjItem() {}

    // 0x10039E20
    virtual bool Read(CRefDataParser& parser);

    int             MaxStack;                   // +424
    int             ReqGender;                  // +428
    int             ReqStr;                     // +432
    int             ReqInt;                     // +436
    BYTE            ItemClass;                  // +440
    int             SetID;                      // +444
    int             Dur_L;                      // +448
    int             Dur_U;                      // +452
    float           PD_L;                       // +456
    float           PD_U;                       // +460
    float           PDInc;                      // +464
    int             ER_L;                       // +468
    int             ER_U;                       // +472
    float           ERInc;                      // +476
    float           PAR_L;                      // +480
    float           PAR_U;                      // +484
    float           PARInc;                     // +488
    int             BR_L;                       // +492
    int             BR_U;                       // +496
    float           MD_L;                       // +500
    float           MD_U;                       // +504
    float           MDInc;                      // +508
    float           MAR_L;                      // +512
    float           MAR_U;                      // +516
    float           MARInc;                     // +520
    float           PDStr_L;                    // +524
    float           PDStr_U;                    // +528
    float           MDInt_L;                    // +532
    float           MDInt_U;                    // +536
    int             Quivered;                   // +540
    int             Ammo_TID4[5];               // +544 Ammo1_TID4..Ammo5_TID4
    int             SpeedClass;                 // +564
    int             TwoHanded;                  // +568
    int             Range;                      // +572
    int             PAttackMin_L;               // +576
    int             PAttackMin_U;               // +580
    int             PAttackMax_L;               // +584
    int             PAttackMax_U;               // +588
    float           PAttackInc;                 // +592
    int             MAttackMin_L;               // +596
    int             MAttackMin_U;               // +600
    int             MAttackMax_L;               // +604
    int             MAttackMax_U;               // +608
    float           MAttackInc;                 // +612
    float           PAStrMin_L;                 // +616
    float           PAStrMin_U;                 // +620
    float           PAStrMax_L;                 // +624
    float           PAStrMax_U;                 // +628
    float           MAInt_Min_L;                // +632
    float           MAInt_Min_U;                // +636
    float           MAInt_Max_L;                // +640
    float           MAInt_Max_U;                // +644
    int             HR_L;                       // +648
    int             HR_U;                       // +652
    float           HRInc;                      // +656
    int             CHR_L;                      // +660
    int             CHR_U;                      // +664
    int             Param[20];                  // +668 Param1..Param20
    std::string     Desc128[20];                // +748 Desc1_128..Desc20_128
    BYTE            MaxMagicOptCount;           // +1308
    BYTE            ChildItemCount;             // +1309
};

// RefSkill (vtable 0x100BBF64, 608 bytes): una fila de SkillData.txt (la columna Service se lee
// y se descarta). Constructor 0x100454A0.
struct RefSkill
{
    RefSkill() {}

    // 0x1003A490
    virtual bool Read(CRefDataParser& parser);

    int             ID;                         // +4   clave del mapa
    int             GroupID;                    // +8
    std::string     Basic_Code;                 // +12
    std::string     Basic_Name;                 // +40
    std::string     Basic_Group;                // +68
    int             Basic_Original;             // +96
    BYTE            Basic_Level;                // +100
    BYTE            Basic_Activity;             // +101
    int             Basic_ChainCode;            // +104
    int             Basic_RecycleCost;          // +108
    int             Action_PreparingTime;       // +112
    int             Action_CastingTime;         // +116
    int             Action_ActionDuration;      // +120
    int             Action_ReuseDelay;          // +124
    int             Action_CoolTime;            // +128
    int             Action_FlyingSpeed;         // +132
    int             Action_Interruptable;       // +136
    int             Action_Overlap;             // +140
    int             Action_AutoAttackType;      // +144
    int             Action_InTown;              // +148
    int             Action_Range;               // +152
    BYTE            Target_Required;            // +156
    BYTE            TargetType_Animal;          // +157
    BYTE            TargetType_Land;            // +158
    BYTE            TargetType_Building;        // +159
    BYTE            TargetGroup_Self;           // +160
    BYTE            TargetGroup_Ally;           // +161
    BYTE            TargetGroup_Party;          // +162
    BYTE            TargetGroup_Enemy_M;        // +163
    BYTE            TargetGroup_Enemy_P;        // +164
    BYTE            TargetGroup_Neutral;        // +165
    BYTE            TargetGroup_DontCare;       // +166
    BYTE            TargetEtc_SelectDeadBody;   // +167
    int             ReqCommon_Mastery[2];       // +168 ReqCommon_Mastery1..2
    BYTE            ReqCommon_MasteryLevel[2];  // +176 ReqCommon_MasteryLevel1..2
    int             ReqCommon_Str;              // +180
    int             ReqCommon_Int;              // +184
    int             ReqLearn_Skill[3];          // +188 ReqLearn_Skill1..3
    BYTE            ReqLearn_SkillLevel[3];     // +200 ReqLearn_SkillLevel1..3
    int             ReqLearn_SP;                // +204
    int             ReqLearn_Race;              // +208
    int             Req_Restriction[2];         // +212 Req_Restriction1..2
    int             ReqCast_Weapon[2];          // +220 ReqCast_Weapon1..2
    int             Consume_HP;                 // +228
    int             Consume_MP;                 // +232
    WORD            Consume_HPRatio;            // +236
    WORD            Consume_MPRatio;            // +238
    int             Consume_WHAN;               // +240
    int             UI_SkillTab;                // +244
    int             UI_SkillPage;               // +248
    int             UI_SkillColumn;             // +252
    int             UI_SkillRow;                // +256
    int             AI_AttackChance;            // +260 se lee después de los textos UI_*
    int             AI_SkillType;               // +264
    std::string     UI_IconFile;                // +268
    std::string     UI_SkillName;               // +296
    std::string     UI_SkillToolTip;            // +324
    std::string     UI_SkillToolTip_Desc;       // +352
    std::string     UI_SkillStudy_Desc;         // +380
    int             Param[50];                  // +408 Param1..Param50

    DWORD GetKey() const
    {
        return ID;
    }
};

// RefSkillMastery (vtable 0x100BBF6C, 160 bytes): una fila de SkillMasteryData.txt (la segunda
// columna, el nombre, se lee y se descarta). Constructor 0x1003D980.
struct RefSkillMastery
{
    RefSkillMastery() {}

    // 0x1003AB50
    virtual bool Read(CRefDataParser& parser);

    int             ID;                         // +4   clave del mapa
    std::string     NameCode;                   // +8
    int             GroupNum;                   // +36
    std::string     DescCode;                   // +40
    std::string     TabNameCode;                // +68
    int             TabID;                      // +96
    BYTE            SkillToolTipType;           // +100
    BYTE            WeaponType[3];              // +101 WeaponType1..3
    std::string     IconFile;                   // +104
    std::string     FocusIconFile;              // +132

    DWORD GetKey() const
    {
        return ID;
    }
};

// RefQuest (vtable 0x100BBF74, 208 bytes): una fila de QuestData.txt (Service y DescName se leen
// y se descartan). Constructor 0x1003DA20.
struct RefQuest
{
    RefQuest() {}

    // 0x1003ACC0
    virtual bool Read(CRefDataParser& parser);

    int             ID;                         // +4   clave del mapa
    std::string     CodeName;                   // +8
    BYTE            Level;                      // +36
    std::string     NameString;                 // +40
    std::string     PayString;                  // +68
    std::string     ContentsString;             // +96
    std::string     PayContents;                // +124
    std::string     NoticeNPC;                  // +152
    std::string     NoticeCondition;            // +180

    DWORD GetKey() const
    {
        return ID;
    }
};

// RefMagicOption (vtable 0x100BBF7C, 520 bytes): una fila de MagicOption.txt. Constructor
// 0x1003DAF0.
struct RefMagicOption
{
    RefMagicOption() {}

    // 0x1003AE10
    virtual bool Read(CRefDataParser& parser);

    BYTE            Service;                    // +4
    int             ID;                         // +8   clave del mapa
    std::string     MOptName128;                // +12
    std::string     AttrType;                   // +40
    int             MLevel;                     // +68
    float           Prob;                       // +72
    int             Weight;                     // +76
    int             Param[16];                  // +80  Param1..Param16
    int             ExcFunc[6];                 // +144 ExcFunc1..ExcFunc6
    std::string     AvailItemGroup[10];         // +168 AvailItemGroup1..10
    int             ReqClass[10];               // +448 ReqClass1..10
    // Read los vacía y el plugin no los llena en ningún sitio.
    std::vector<DWORD> vecAvailItem;            // +488
    std::vector<DWORD> vecReqClassItem;         // +504

    DWORD GetKey() const
    {
        return ID;
    }
};

// RefMagicOptAssign (vtable 0x100BBF84, 708 bytes): una fila de MagicOptionAssign.txt (la columna
// Service se lee y se descarta). El constructor va dentro de 0x1003C8C0.
struct RefMagicOptAssign
{
    RefMagicOptAssign() {}

    // 0x1003B040
    virtual bool Read(CRefDataParser& parser);

    BYTE            Race;                       // +4
    BYTE            TID3;                       // +5
    BYTE            TID4;                       // +6
    std::string     AvailMOpt[25];              // +8   AvailMOpt1..AvailMOpt25

    // Clave del mapa (0x1003C8C0): Race | TID3 << 16 | TID4 << 24.
    DWORD GetKey() const
    {
        return MAKELONG(Race, MAKEWORD(TID3, TID4));
    }
};

// RefLevelExpOffset (vtable 0x100BBF8C, 40 bytes): una fila de LevelData.txt (Exp_M, Cost_M,
// Cost_ST y GUST_Mob_Exp se leen y se descartan). El constructor va dentro de 0x1003CA30.
struct RefLevelExpOffset
{
    RefLevelExpOffset() {}

    // 0x1003B100
    virtual bool Read(CRefDataParser& parser);

    BYTE            Lvl;                        // +8   clave del mapa
    __int64         Exp_C;                      // +16
    int             JobExp_Trader;              // +24
    int             JobExp_Robber;              // +28
    int             JobExp_Hunter;              // +32

    DWORD GetKey() const
    {
        return Lvl;
    }
};

// RefSiegeFortress (vtable 0x100BBF94, 192 bytes): una fila de SiegeFortress.txt. Constructor
// 0x1003DC20.
struct RefSiegeFortress
{
    RefSiegeFortress() {}

    // 0x1003B1C0
    virtual bool Read(CRefDataParser& parser);

    BYTE            Service;                    // +4
    int             FortressID;                 // +8   clave del mapa
    std::string     CodeName128;                // +12
    std::string     Name;                       // +40
    std::string     NameID128;                  // +68
    std::string     LinkedTeleportCodeName;     // +96
    BYTE            Scale;                      // +124
    WORD            MaxAdmission;               // +126
    BYTE            MaxGuard;                   // +128
    BYTE            MaxBarricade;               // +129
    WORD            TaxTargets;                 // +130
    int             RequestFee;                 // +132
    std::string     CrestPath128;               // +136
    std::string     RequestNPCName128;          // +164

    DWORD GetKey() const
    {
        return FortressID;
    }
};

// RefServerEventID (vtable 0x100BBF9C, 8 bytes): una columna de RefServerEventID.txt. El
// constructor va dentro de 0x1003CDE0.
struct RefServerEventID
{
    RefServerEventID() {}

    // 0x1003B370
    virtual bool Read(CRefDataParser& parser);

    int             ID;                         // +4   clave del mapa

    DWORD GetKey() const
    {
        return ID;
    }
};
