#include "RefRecords.h"

#include "RefDataParser.h"

// Lectura de una columna en un campo: el campo se asigna aunque la columna falte (el original
// tambiÃ©n asigna antes de mirar el indicador); devuelve si la columna existÃ­a.
template <class T>
static inline bool ReadIntColumn(CRefDataParser& parser, T& value)
{
    bool bOk = false;
    value = (T)parser.GetInt(&bOk);
    return bOk;
}

static inline bool ReadFloatColumn(CRefDataParser& parser, float& value)
{
    bool bOk = false;
    value = parser.GetFloat(&bOk);
    return bOk;
}

static inline bool ReadStringColumn(CRefDataParser& parser, std::string& value)
{
    bool bOk = false;
    value = parser.GetString(&bOk);
    return bOk;
}

// Columnas que el plugin lee y descarta.
static inline bool SkipIntColumn(CRefDataParser& parser)
{
    bool bOk = false;
    parser.GetInt(&bOk);
    return bOk;
}

static inline bool SkipStringColumn(CRefDataParser& parser)
{
    bool bOk = false;
    parser.GetString(&bOk);
    return bOk;
}

// Los campos del tipo (RefTypeID) se leen como enteros recortados a su anchura de bits.
static inline bool ReadTypeIDColumns(CRefDataParser& parser, RefTypeID& type)
{
    bool bOk = false;
    type.TypeID1 = (WORD)parser.GetInt(&bOk);
    if (!bOk)
        return false;
    type.TypeID2 = (WORD)parser.GetInt(&bOk);
    if (!bOk)
        return false;
    type.TypeID3 = (WORD)parser.GetInt(&bOk);
    if (!bOk)
        return false;
    type.TypeID4 = (WORD)parser.GetInt(&bOk);
    return bOk;
}

// 0x100394C0
bool RefObjCommon::Read(CRefDataParser& parser)
{
    if (!ReadIntColumn(parser, Service))
        return false;
    if (!ReadIntColumn(parser, ID))
        return false;
    if (!ReadStringColumn(parser, CodeName128))
        return false;
    if (!ReadStringColumn(parser, ObjName128))
        return false;
    if (!ReadStringColumn(parser, OrgObjCodeName128))
        return false;
    dwOrgObjLink = 0;
    if (!ReadStringColumn(parser, NameStrID128))
        return false;
    if (!ReadStringColumn(parser, DescStrID128))
        return false;

    bool bOk = false;
    TypeID.CashItem = (WORD)parser.GetInt(&bOk);
    if (!bOk)
        return false;
    TypeID.Bionic = (WORD)parser.GetInt(&bOk);
    if (!bOk)
        return false;
    if (!ReadTypeIDColumns(parser, TypeID))
        return false;

    if (!ReadIntColumn(parser, DecayTime))
        return false;
    if (!ReadIntColumn(parser, Country))
        return false;
    if (!ReadIntColumn(parser, Rarity))
        return false;
    if (!ReadIntColumn(parser, CanTrade))
        return false;
    if (!ReadIntColumn(parser, CanSell))
        return false;
    if (!ReadIntColumn(parser, CanBuy))
        return false;
    if (!ReadIntColumn(parser, CanBorrow))
        return false;
    if (!ReadIntColumn(parser, CanDrop))
        return false;
    if (!ReadIntColumn(parser, CanPick))
        return false;
    if (!ReadIntColumn(parser, CanRepair))
        return false;
    if (!ReadIntColumn(parser, CanRevive))
        return false;
    if (!ReadIntColumn(parser, CanUse))
        return false;
    if (!ReadIntColumn(parser, CanThrow))
        return false;
    if (!ReadIntColumn(parser, Price))
        return false;
    if (!ReadIntColumn(parser, CostRepair))
        return false;
    if (!ReadIntColumn(parser, CostRevive))
        return false;
    if (!ReadIntColumn(parser, CostBorrow))
        return false;
    if (!ReadIntColumn(parser, KeepingFee))
        return false;
    if (!ReadIntColumn(parser, SellPrice))
        return false;
    if (!ReadIntColumn(parser, ReqLevelType1))
        return false;
    if (!ReadIntColumn(parser, ReqLevel1))
        return false;
    if (!ReadIntColumn(parser, ReqLevelType2))
        return false;
    if (!ReadIntColumn(parser, ReqLevel2))
        return false;
    if (!ReadIntColumn(parser, ReqLevelType3))
        return false;
    if (!ReadIntColumn(parser, ReqLevel3))
        return false;
    if (!ReadIntColumn(parser, ReqLevelType4))
        return false;
    if (!ReadIntColumn(parser, ReqLevel4))
        return false;
    if (!ReadIntColumn(parser, MaxContain))
        return false;
    if (!ReadIntColumn(parser, RegionID))
        return false;
    if (!ReadIntColumn(parser, Dir))
        return false;
    if (!ReadIntColumn(parser, OffsetX))
        return false;
    if (!ReadIntColumn(parser, OffsetY))
        return false;
    if (!ReadIntColumn(parser, OffsetZ))
        return false;
    if (!ReadIntColumn(parser, Speed1))
        return false;
    if (!ReadIntColumn(parser, Speed2))
        return false;
    if (!ReadIntColumn(parser, Scale))
        return false;
    if (!ReadIntColumn(parser, BCHeight))
        return false;
    if (!ReadIntColumn(parser, BCRadius))
        return false;
    if (!ReadIntColumn(parser, EventID))
        return false;
    if (!ReadStringColumn(parser, AssocFileObj128))
        return false;
    if (!ReadStringColumn(parser, AssocFileDrop128))
        return false;
    if (!ReadStringColumn(parser, AssocFileIcon128))
        return false;
    if (!ReadStringColumn(parser, AssocFile1_128))
        return false;
    return ReadStringColumn(parser, AssocFile2_128);
}

// 0x10039AE0
bool RefObjChar::Read(CRefDataParser& parser)
{
    if (!RefObjCommon::Read(parser))
        return false;
    if (!ReadIntColumn(parser, Lvl))
        return false;
    if (!ReadIntColumn(parser, CharGender))
        return false;
    if (!ReadIntColumn(parser, MaxHP))
        return false;
    if (!ReadIntColumn(parser, MaxMP))
        return false;
    if (!ReadIntColumn(parser, InventorySize))
        return false;
    // CanStore_TID1..4 van en los campos TypeID1..4; CashItem y Bionic quedan a 0.
    CanStore.CashItem = 0;
    CanStore.Bionic = 0;
    if (!ReadTypeIDColumns(parser, CanStore))
        return false;
    if (!ReadIntColumn(parser, CanBeVehicle))
        return false;
    if (!ReadIntColumn(parser, CanControl))
        return false;
    if (!ReadIntColumn(parser, DamagePortion))
        return false;
    if (!ReadIntColumn(parser, MaxPassenger))
        return false;
    if (!ReadIntColumn(parser, AssocTactics))
        return false;
    if (!ReadIntColumn(parser, PD))
        return false;
    if (!ReadIntColumn(parser, MD))
        return false;
    if (!ReadIntColumn(parser, PAR))
        return false;
    if (!ReadIntColumn(parser, MAR))
        return false;
    if (!ReadIntColumn(parser, ER))
        return false;
    if (!ReadIntColumn(parser, BR))
        return false;
    if (!ReadIntColumn(parser, HR))
        return false;
    if (!ReadIntColumn(parser, CHR))
        return false;
    if (!ReadIntColumn(parser, ExpToGive))
        return false;
    if (!ReadIntColumn(parser, CreepType))
        return false;
    if (!ReadIntColumn(parser, Knockdown))
        return false;
    if (!ReadIntColumn(parser, KO_RecoverTime))
        return false;
    for (int nSkill = 0; nSkill < 10; ++nSkill)
    {
        if (!ReadIntColumn(parser, DefaultSkill[nSkill]))
            return false;
    }
    if (!ReadIntColumn(parser, TextureType))
        return false;
    // Except_1..Except_10: se leen y se descartan.
    for (int nExcept = 0; nExcept < 10; ++nExcept)
    {
        if (!SkipIntColumn(parser))
            return false;
    }
    return true;
}

// 0x10039E20
bool RefObjItem::Read(CRefDataParser& parser)
{
    if (!RefObjCommon::Read(parser))
        return false;
    if (!ReadIntColumn(parser, MaxStack))
        return false;
    if (!ReadIntColumn(parser, ReqGender))
        return false;
    if (!ReadIntColumn(parser, ReqStr))
        return false;
    if (!ReadIntColumn(parser, ReqInt))
        return false;
    if (!ReadIntColumn(parser, ItemClass))
        return false;
    if (!ReadIntColumn(parser, SetID))
        return false;
    if (!ReadIntColumn(parser, Dur_L))
        return false;
    if (!ReadIntColumn(parser, Dur_U))
        return false;
    if (!ReadFloatColumn(parser, PD_L))
        return false;
    if (!ReadFloatColumn(parser, PD_U))
        return false;
    if (!ReadFloatColumn(parser, PDInc))
        return false;
    if (!ReadIntColumn(parser, ER_L))
        return false;
    if (!ReadIntColumn(parser, ER_U))
        return false;
    if (!ReadFloatColumn(parser, ERInc))
        return false;
    if (!ReadFloatColumn(parser, PAR_L))
        return false;
    if (!ReadFloatColumn(parser, PAR_U))
        return false;
    if (!ReadFloatColumn(parser, PARInc))
        return false;
    if (!ReadIntColumn(parser, BR_L))
        return false;
    if (!ReadIntColumn(parser, BR_U))
        return false;
    if (!ReadFloatColumn(parser, MD_L))
        return false;
    if (!ReadFloatColumn(parser, MD_U))
        return false;
    if (!ReadFloatColumn(parser, MDInc))
        return false;
    if (!ReadFloatColumn(parser, MAR_L))
        return false;
    if (!ReadFloatColumn(parser, MAR_U))
        return false;
    if (!ReadFloatColumn(parser, MARInc))
        return false;
    if (!ReadFloatColumn(parser, PDStr_L))
        return false;
    if (!ReadFloatColumn(parser, PDStr_U))
        return false;
    if (!ReadFloatColumn(parser, MDInt_L))
        return false;
    if (!ReadFloatColumn(parser, MDInt_U))
        return false;
    if (!ReadIntColumn(parser, Quivered))
        return false;
    for (int nAmmo = 0; nAmmo < 5; ++nAmmo)
    {
        if (!ReadIntColumn(parser, Ammo_TID4[nAmmo]))
            return false;
    }
    if (!ReadIntColumn(parser, SpeedClass))
        return false;
    if (!ReadIntColumn(parser, TwoHanded))
        return false;
    if (!ReadIntColumn(parser, Range))
        return false;
    if (!ReadIntColumn(parser, PAttackMin_L))
        return false;
    if (!ReadIntColumn(parser, PAttackMin_U))
        return false;
    if (!ReadIntColumn(parser, PAttackMax_L))
        return false;
    if (!ReadIntColumn(parser, PAttackMax_U))
        return false;
    if (!ReadFloatColumn(parser, PAttackInc))
        return false;
    if (!ReadIntColumn(parser, MAttackMin_L))
        return false;
    if (!ReadIntColumn(parser, MAttackMin_U))
        return false;
    if (!ReadIntColumn(parser, MAttackMax_L))
        return false;
    if (!ReadIntColumn(parser, MAttackMax_U))
        return false;
    if (!ReadFloatColumn(parser, MAttackInc))
        return false;
    if (!ReadFloatColumn(parser, PAStrMin_L))
        return false;
    if (!ReadFloatColumn(parser, PAStrMin_U))
        return false;
    if (!ReadFloatColumn(parser, PAStrMax_L))
        return false;
    if (!ReadFloatColumn(parser, PAStrMax_U))
        return false;
    if (!ReadFloatColumn(parser, MAInt_Min_L))
        return false;
    if (!ReadFloatColumn(parser, MAInt_Min_U))
        return false;
    if (!ReadFloatColumn(parser, MAInt_Max_L))
        return false;
    if (!ReadFloatColumn(parser, MAInt_Max_U))
        return false;
    if (!ReadIntColumn(parser, HR_L))
        return false;
    if (!ReadIntColumn(parser, HR_U))
        return false;
    if (!ReadFloatColumn(parser, HRInc))
        return false;
    if (!ReadIntColumn(parser, CHR_L))
        return false;
    if (!ReadIntColumn(parser, CHR_U))
        return false;
    for (int nParam = 0; nParam < 20; ++nParam)
    {
        if (!ReadIntColumn(parser, Param[nParam]))
            return false;
        if (!ReadStringColumn(parser, Desc128[nParam]))
            return false;
    }
    if (!ReadIntColumn(parser, MaxMagicOptCount))
        return false;
    return ReadIntColumn(parser, ChildItemCount);
}

// 0x1003A490
bool RefSkill::Read(CRefDataParser& parser)
{
    if (!SkipIntColumn(parser))     // Service
        return false;
    if (!ReadIntColumn(parser, ID))
        return false;
    if (!ReadIntColumn(parser, GroupID))
        return false;
    if (!ReadStringColumn(parser, Basic_Code))
        return false;
    if (!ReadStringColumn(parser, Basic_Name))
        return false;
    if (!ReadStringColumn(parser, Basic_Group))
        return false;
    if (!ReadIntColumn(parser, Basic_Original))
        return false;
    if (!ReadIntColumn(parser, Basic_Level))
        return false;
    if (!ReadIntColumn(parser, Basic_Activity))
        return false;
    if (!ReadIntColumn(parser, Basic_ChainCode))
        return false;
    if (!ReadIntColumn(parser, Basic_RecycleCost))
        return false;
    if (!ReadIntColumn(parser, Action_PreparingTime))
        return false;
    if (!ReadIntColumn(parser, Action_CastingTime))
        return false;
    if (!ReadIntColumn(parser, Action_ActionDuration))
        return false;
    if (!ReadIntColumn(parser, Action_ReuseDelay))
        return false;
    if (!ReadIntColumn(parser, Action_CoolTime))
        return false;
    if (!ReadIntColumn(parser, Action_FlyingSpeed))
        return false;
    if (!ReadIntColumn(parser, Action_Interruptable))
        return false;
    if (!ReadIntColumn(parser, Action_Overlap))
        return false;
    if (!ReadIntColumn(parser, Action_AutoAttackType))
        return false;
    if (!ReadIntColumn(parser, Action_InTown))
        return false;
    if (!ReadIntColumn(parser, Action_Range))
        return false;
    if (!ReadIntColumn(parser, Target_Required))
        return false;
    if (!ReadIntColumn(parser, TargetType_Animal))
        return false;
    if (!ReadIntColumn(parser, TargetType_Land))
        return false;
    if (!ReadIntColumn(parser, TargetType_Building))
        return false;
    if (!ReadIntColumn(parser, TargetGroup_Self))
        return false;
    if (!ReadIntColumn(parser, TargetGroup_Ally))
        return false;
    if (!ReadIntColumn(parser, TargetGroup_Party))
        return false;
    if (!ReadIntColumn(parser, TargetGroup_Enemy_M))
        return false;
    if (!ReadIntColumn(parser, TargetGroup_Enemy_P))
        return false;
    if (!ReadIntColumn(parser, TargetGroup_Neutral))
        return false;
    if (!ReadIntColumn(parser, TargetGroup_DontCare))
        return false;
    if (!ReadIntColumn(parser, TargetEtc_SelectDeadBody))
        return false;
    for (int nMastery = 0; nMastery < 2; ++nMastery)
    {
        if (!ReadIntColumn(parser, ReqCommon_Mastery[nMastery]))
            return false;
    }
    for (int nMastery = 0; nMastery < 2; ++nMastery)
    {
        if (!ReadIntColumn(parser, ReqCommon_MasteryLevel[nMastery]))
            return false;
    }
    if (!ReadIntColumn(parser, ReqCommon_Str))
        return false;
    if (!ReadIntColumn(parser, ReqCommon_Int))
        return false;
    for (int nSkill = 0; nSkill < 3; ++nSkill)
    {
        if (!ReadIntColumn(parser, ReqLearn_Skill[nSkill]))
            return false;
    }
    for (int nSkill = 0; nSkill < 3; ++nSkill)
    {
        if (!ReadIntColumn(parser, ReqLearn_SkillLevel[nSkill]))
            return false;
    }
    if (!ReadIntColumn(parser, ReqLearn_SP))
        return false;
    if (!ReadIntColumn(parser, ReqLearn_Race))
        return false;
    for (int nRestriction = 0; nRestriction < 2; ++nRestriction)
    {
        if (!ReadIntColumn(parser, Req_Restriction[nRestriction]))
            return false;
    }
    for (int nWeapon = 0; nWeapon < 2; ++nWeapon)
    {
        if (!ReadIntColumn(parser, ReqCast_Weapon[nWeapon]))
            return false;
    }
    if (!ReadIntColumn(parser, Consume_HP))
        return false;
    if (!ReadIntColumn(parser, Consume_MP))
        return false;
    if (!ReadIntColumn(parser, Consume_HPRatio))
        return false;
    if (!ReadIntColumn(parser, Consume_MPRatio))
        return false;
    if (!ReadIntColumn(parser, Consume_WHAN))
        return false;
    if (!ReadIntColumn(parser, UI_SkillTab))
        return false;
    if (!ReadIntColumn(parser, UI_SkillPage))
        return false;
    if (!ReadIntColumn(parser, UI_SkillColumn))
        return false;
    if (!ReadIntColumn(parser, UI_SkillRow))
        return false;
    if (!ReadStringColumn(parser, UI_IconFile))
        return false;
    if (!ReadStringColumn(parser, UI_SkillName))
        return false;
    if (!ReadStringColumn(parser, UI_SkillToolTip))
        return false;
    if (!ReadStringColumn(parser, UI_SkillToolTip_Desc))
        return false;
    if (!ReadStringColumn(parser, UI_SkillStudy_Desc))
        return false;
    if (!ReadIntColumn(parser, AI_AttackChance))
        return false;
    if (!ReadIntColumn(parser, AI_SkillType))
        return false;
    for (int nParam = 0; nParam < 50; ++nParam)
    {
        if (!ReadIntColumn(parser, Param[nParam]))
            return false;
    }
    return true;
}

// 0x1003AB50
bool RefSkillMastery::Read(CRefDataParser& parser)
{
    if (!ReadIntColumn(parser, ID))
        return false;
    if (!SkipStringColumn(parser))  // nombre
        return false;
    if (!ReadStringColumn(parser, NameCode))
        return false;
    if (!ReadIntColumn(parser, GroupNum))
        return false;
    if (!ReadStringColumn(parser, DescCode))
        return false;
    if (!ReadStringColumn(parser, TabNameCode))
        return false;
    if (!ReadIntColumn(parser, TabID))
        return false;
    if (!ReadIntColumn(parser, SkillToolTipType))
        return false;
    for (int nWeapon = 0; nWeapon < 3; ++nWeapon)
    {
        if (!ReadIntColumn(parser, WeaponType[nWeapon]))
            return false;
    }
    if (!ReadStringColumn(parser, IconFile))
        return false;
    return ReadStringColumn(parser, FocusIconFile);
}

// 0x1003ACC0
bool RefQuest::Read(CRefDataParser& parser)
{
    if (!SkipIntColumn(parser))     // Service
        return false;
    if (!ReadIntColumn(parser, ID))
        return false;
    if (!ReadStringColumn(parser, CodeName))
        return false;
    if (!ReadIntColumn(parser, Level))
        return false;
    if (!SkipStringColumn(parser))  // DescName
        return false;
    if (!ReadStringColumn(parser, NameString))
        return false;
    if (!ReadStringColumn(parser, PayString))
        return false;
    if (!ReadStringColumn(parser, ContentsString))
        return false;
    if (!ReadStringColumn(parser, PayContents))
        return false;
    if (!ReadStringColumn(parser, NoticeNPC))
        return false;
    return ReadStringColumn(parser, NoticeCondition);
}

// 0x1003AE10
bool RefMagicOption::Read(CRefDataParser& parser)
{
    if (!ReadIntColumn(parser, Service))
        return false;
    if (!ReadIntColumn(parser, ID))
        return false;
    if (!ReadStringColumn(parser, MOptName128))
        return false;
    if (!ReadStringColumn(parser, AttrType))
        return false;
    if (!ReadIntColumn(parser, MLevel))
        return false;
    if (!ReadFloatColumn(parser, Prob))
        return false;
    if (!ReadIntColumn(parser, Weight))
        return false;
    for (int nParam = 0; nParam < 16; ++nParam)
    {
        if (!ReadIntColumn(parser, Param[nParam]))
            return false;
    }
    for (int nFunc = 0; nFunc < 6; ++nFunc)
    {
        if (!ReadIntColumn(parser, ExcFunc[nFunc]))
            return false;
    }
    for (int nGroup = 0; nGroup < 10; ++nGroup)
    {
        if (!ReadStringColumn(parser, AvailItemGroup[nGroup]))
            return false;
        if (!ReadIntColumn(parser, ReqClass[nGroup]))
            return false;
    }
    vecAvailItem.clear();
    vecReqClassItem.clear();
    return true;
}

// 0x1003B040
bool RefMagicOptAssign::Read(CRefDataParser& parser)
{
    if (!SkipIntColumn(parser))     // Service
        return false;
    if (!ReadIntColumn(parser, Race))
        return false;
    if (!ReadIntColumn(parser, TID3))
        return false;
    if (!ReadIntColumn(parser, TID4))
        return false;
    for (int nOption = 0; nOption < 25; ++nOption)
    {
        if (!ReadStringColumn(parser, AvailMOpt[nOption]))
            return false;
    }
    return true;
}

// 0x1003B100
bool RefLevelExpOffset::Read(CRefDataParser& parser)
{
    if (!ReadIntColumn(parser, Lvl))
        return false;
    bool bOk = false;
    Exp_C = parser.GetInt64(&bOk);
    if (!bOk)
        return false;
    // Exp_M, Cost_M, Cost_ST y GUST_Mob_Exp: se leen y se descartan.
    if (!SkipIntColumn(parser))
        return false;
    if (!SkipIntColumn(parser))
        return false;
    if (!SkipIntColumn(parser))
        return false;
    if (!SkipIntColumn(parser))
        return false;
    if (!ReadIntColumn(parser, JobExp_Trader))
        return false;
    if (!ReadIntColumn(parser, JobExp_Robber))
        return false;
    return ReadIntColumn(parser, JobExp_Hunter);
}

// 0x1003B1C0
bool RefSiegeFortress::Read(CRefDataParser& parser)
{
    if (!ReadIntColumn(parser, Service))
        return false;
    if (!ReadIntColumn(parser, FortressID))
        return false;
    if (!ReadStringColumn(parser, CodeName128))
        return false;
    if (!ReadStringColumn(parser, Name))
        return false;
    if (!ReadStringColumn(parser, NameID128))
        return false;
    if (!ReadStringColumn(parser, LinkedTeleportCodeName))
        return false;
    if (!ReadIntColumn(parser, Scale))
        return false;
    if (!ReadIntColumn(parser, MaxAdmission))
        return false;
    if (!ReadIntColumn(parser, MaxGuard))
        return false;
    if (!ReadIntColumn(parser, MaxBarricade))
        return false;
    if (!ReadIntColumn(parser, TaxTargets))
        return false;
    if (!ReadIntColumn(parser, RequestFee))
        return false;
    if (!ReadStringColumn(parser, CrestPath128))
        return false;
    return ReadStringColumn(parser, RequestNPCName128);
}

// 0x1003B370
bool RefServerEventID::Read(CRefDataParser& parser)
{
    return ReadIntColumn(parser, ID);
}
