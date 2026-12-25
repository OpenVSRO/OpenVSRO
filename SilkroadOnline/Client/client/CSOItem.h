#pragma once

#include <windows.h>    // BYTE, WORD, DWORD, C_ASSERT
#include <stddef.h>     // offsetof
#include <stdlib.h>     // free

#include "BSLib/PoolStl.h"          // LWString, LMap, LVector
#include "CSObject.h"
#include "SRentItemRecord.h"

class CMsgStreamBuffer;
struct SItemRecord;                 // Data/CItemData.h
struct SMagicOptionRecord;          // Data/MagicOptionData.h

// CSOItem (RTTI .?AVCSOItem@@, vftable 0xD94A38, 7 slots; base CSObject -> CObjChild -> CObj),
// sizeof 0x1D0 (MemCacheAlloc(0x1D0) at every heap creation). One item instance of the client: an
// equipment / inventory / avatar / COS slot, a shop window item, a package item. Only the destructor
// (slot 2) is overridden. Source file per the asserts: D:\vss-od\Silkroad\Client\client\SOItem.cpp
// (0x8BA310..0x8BF0A0). The implicit copy constructor (0x5D2A80) is used by the inventory code.
class CSOItem : public CSObject
{
public:
    enum
    {
        MAGIC_OPTION_SLOT_COUNT = 3,
        STAT_ROLL_COUNT         = 12,   // the 5-bit rolls packed in m_qwVariance
        MAX_MAGPARAM_PER_ITEM   = 12,
    };

    // CheckRequirements bits.
    enum
    {
        REQ_VALID           = 0x001,    // the slot holds an item
        REQ_EQUIPMENT       = 0x002,    // the item is equipment
        REQ_DURABILITY      = 0x004,    // not broken (durability 0 with a max durability)
        REQ_STRENGTH        = 0x008,
        REQ_INTELLECT       = 0x010,
        REQ_LEVEL           = 0x020,    // the character-level requirements
        REQ_RACE            = 0x040,
        REQ_GARMENT_SET     = 0x080,    // garment / non-garment armor are not mixed
        REQ_MASTERY         = 0x100,    // the mastery-level requirements
        REQ_COUNTRY         = 0x200,
        REQ_GUILD_AUTHORITY = 0x400,
        REQ_RENT_ACTIVE     = 0x800,    // the rental term is running
    };

    // One fixed magic option of m_aMagicOptions (ReadOptionData type 1).
    struct SMagicOptionSlot
    {
        DWORD dwId;         // +00 -1: empty
        DWORD dwValue;      // +04 the low byte of the packet value
    };

    // The derived stats of the item (+0xE0, 0x64 bytes, trivially copied): ApplyStatRoll fills them
    // from the item record's ranges, the 5-bit rolls and the plus value. Constructor 0x8BA3D0 zeroes
    // the first 19 dwords (+0x00 .. +0x48).
    struct SStats
    {
        // 0x8BA3D0
        SStats();

        int     nPhyAtkMax;         // +00 weapon roll 4 (columns +0x260 / +0x264)
        int     nPhyAtkMin;         // +04 weapon roll 4 (columns +0x258 / +0x25C)
        int     nMagAtkMax;         // +08 weapon roll 5
        int     nMagAtkMin;         // +0C weapon roll 5
        int     nBlockRate;         // +10 shield roll 3
        int     nDurability;        // +14 the max durability (roll 0 of weapon / shield / armor)
        float   fPhyDef;            // +18 shield roll 4, armor roll 3
        int     nParry;             // +1C armor roll 5 (base of nParryTotal)
        float   fPhyAbsorb;         // +20 accessory roll 0
        int     nHitRate;           // +24 weapon roll 3 (base of nHitRateTotal)
        int     nCritical;          // +28 weapon roll 6
        float   fMagDef;            // +2C shield roll 5, armor roll 4
        float   fMagAbsorb;         // +30 accessory roll 1
        float   fPhyReinforceMin;   // +34 weapon roll 1
        float   fPhyReinforceMax;   // +38 weapon roll 1
        float   fMagReinforceMin;   // +3C weapon roll 2
        float   fMagReinforceMax;   // +40 weapon roll 2
        float   fPhyReinforce;      // +44 shield / armor roll 1
        float   fMagReinforce;      // +48 shield / armor roll 2
        int     nParryTotal;        // +4C nParry with the MATTR_ER / MATTR_ER_SET options
        int     nHitRateTotal;      // +50 nHitRate with the MATTR_HR options
        // The roll each stat was computed from (0..31).
        BYTE    byRollPhyAtk;       // +54
        BYTE    byRollMagAtk;       // +55
        BYTE    byRollBlockRate;    // +56
        BYTE    byRollDurability;   // +57
        BYTE    byRollPhyDef;       // +58
        BYTE    byRollParry;        // +59
        BYTE    byRollPhyAbsorb;    // +5A
        BYTE    byRollHitRate;      // +5B
        BYTE    byRollCritical;     // +5C
        BYTE    byRollMagDef;       // +5D
        BYTE    byRollMagAbsorb;    // +5E
        BYTE    byRollPhyReinforceW;    // +5F weapon
        BYTE    byRollMagReinforceW;    // +60 weapon
        BYTE    byRollPhyReinforce;     // +61 shield / armor
        BYTE    byRollMagReinforce;     // +62 shield / armor
        BYTE    byPad63;                // +63
    };

    // A timed effect of the item (heap 0x14, ::operator new / free): the buffs of a pet item
    // (ReadFromPacket) counted down by UpdateTimedEffects.
    struct STimedEffect
    {
        BYTE    byKind;             // +00 0 or 5; 0 marks a free entry for SetTimedEffect
        BYTE    byPad01;
        WORD    wRefs;              // +02 not in the original (padding there): the items that hold the entry
        DWORD   dwId;               // +04
        DWORD   dwRemainMs;         // +08
        DWORD   dwParam;            // +0C kind 5: a tag ('1SCB' = 0x42435331 starts the COS entry)
        DWORD   dwValue;            // +10 kind 5: a byte value
    };

    typedef LMap<WORD, DWORD>::Type                 MagicParamMap;      // option id -> value
    typedef LVector<SMagicOptionRecord*>::Type      CategoryOptionVec;

    // The timed effects of an item. An item copy shares the entries with its source, as in the
    // original (the slot windows count the entries of their item down).
    // Not in the original (fix): the entries are counted, so the last item that holds an entry frees
    // it. The original freed an entry only when it ran out: it leaked with the item, and the copies
    // kept a pointer to the freed entry.
    class TimedEffectVec : public LVector<STimedEffect*>::Type
    {
        typedef LVector<STimedEffect*>::Type Base;
    public:
        TimedEffectVec() {}
        TimedEffectVec(const TimedEffectVec& other) : Base(other) { AddRefs(); }
        ~TimedEffectVec() { ReleaseEntries(); }
        TimedEffectVec& operator=(const TimedEffectVec& other)
        {
            if (this != &other)
            {
                other.AddRefs();
                ReleaseEntries();
                Base::operator=(other);
            }
            return *this;
        }
        void clear()
        {
            ReleaseEntries();
            Base::clear();
        }
        // One holder less; the last one frees the entry.
        static void Release(STimedEffect* pEffect)
        {
            if (--pEffect->wRefs == 0)
                free(pEffect);      // allocated with ::operator new (malloc) in SetTimedEffect
        }
    private:
        void AddRefs() const
        {
            for (const_iterator it = begin(); it != end(); ++it)
                ++(*it)->wRefs;
        }
        void ReleaseEntries()
        {
            for (iterator it = begin(); it != end(); ++it)
                Release(*it);
        }
    };

public:
    // 0x8BEF90: the empty item (Reset).
    CSOItem();
    // 0x8BEDD0 (scalar deleting dtor 0x5D2CB0, slot 2). The members free what they hold,
    // the timed effects included (see TimedEffectVec).
    virtual ~CSOItem();

    // --- static helpers on an item record (cdecl in the original) ---
    // 0x8BA600: the record's rarity is 2 or 6.
    static bool IsRarity2Or6(const SItemRecord* pRecord);
    // 0x8BA640: the record's rarity is 3 or more.
    static bool IsHighRarity(const SItemRecord* pRecord);
    // 0x8BA6E0: (degree - 1) mod 3 of the record (-1 for degree 0).
    static int GetDegreeStep(const SItemRecord* pRecord);

    // --- the record and the plain fields ---
    // 0x8BA440: the item record of m_dwRefItemId (read on demand), NULL for item 0.
    SItemRecord* GetRefObjData();
    // 0x8BA620: the record's rarity, 0 without a record.
    DWORD GetRarity();
    // 0x8BA660: one of the three fixed magic options is set.
    bool HasMagicOptions();
    // 0x8BAC80: both slots hold the same item.
    bool IsSameItem(CSOItem* pOther);

    // Inline accessors (out-of-line copies in the original; the index names them after offsets).
    BYTE                IsValid() const                 { return m_bValid; }               // 0x5D2CA0
    CategoryOptionVec*  GetCategoryOptions()            { return &m_vecCategoryOptions; }  // 0x8BA410
    void                SetSlot(DWORD dwSlot)           { m_dwSlot = dwSlot; }              // 0x8BA420
    DWORD               GetSlot() const                 { return m_dwSlot; }                // 0x8BA430
    DWORD               GetOverlapCount() const         { return m_dwQuantity; }            // 0x8BA460
    DWORD               GetRefItemId() const            { return m_dwRefItemId; }           // 0x8BA470
    void                SetDurability(DWORD dwValue)    { m_dwDurability = dwValue; }       // 0x8BA480
    void                SetQuantity(DWORD dwValue)      { m_dwQuantity = dwValue; }         // 0x8BA490
    DWORD               GetDurability() const           { return m_dwDurability; }          // 0x8BA4A0
    SStats*             GetStats()                      { return &m_stats; }                // 0x8BA4B0
    void                SetRefItemId(DWORD dwId)        { m_dwRefItemId = dwId; }           // 0x8BA4C0
    BYTE                GetSetBonusLevel() const        { return m_bySetBonusLevel; }       // 0x8BA4D0
    void                SetOptLevel(BYTE byLevel)       { m_byOptLevel = byLevel; }         // 0x8BA4E0
    void                SetVariance(unsigned __int64 qw) { m_qwVariance = qw; }             // 0x8BA4F0
    void                SetState(BYTE byState)          { m_byState = byState; }            // 0x8BA540
    void                SetCosRefObjId(DWORD dwId)      { m_dwCosRefObjId = dwId; }         // 0x8BA550
    void                SetCosUniqueId(DWORD dwId)      { m_dwCosUniqueId = dwId; }         // 0x8BA560
    BYTE                GetOptLevel() const             { return m_byOptLevel; }            // 0x8BA570
    BYTE                GetState() const                { return m_byState; }               // 0x8BA580
    DWORD               GetCosRefObjId() const          { return m_dwCosRefObjId; }         // 0x8BA590
    DWORD               GetCosUniqueId() const          { return m_dwCosUniqueId; }         // 0x8BA5A0
    __int64             GetRemainTime() const           { return m_n64RemainMs; }           // 0x8BA5B0
    unsigned __int64    GetVariance() const             { return m_qwVariance; }            // 0x8BA5C0
    BYTE                GetMagicParamNum() const        { return m_byMagicParamNum; }       // 0x8BA5D0
    BYTE                GetPositiveParamNum() const     { return m_byPositiveParamNum; }    // 0x8BA5E0
    MagicParamMap*      GetMagicParams()                { return &m_mapMagicParams; }       // 0x8BA5F0
    SMagicOptionSlot*   GetMagicOptionSlot(int nIndex)  { return &m_aMagicOptions[nIndex]; } // 0x8BA6B0
    void                SetMagicParamNum(BYTE byNum)    { m_byMagicParamNum = byNum; }      // 0x8BA720
    TimedEffectVec*     GetTimedEffects()               { return &m_vecTimedEffects; }      // 0x8BA730
    SRentItemRecord*    GetRentInfo()                   { return &m_rent; }                 // 0x8BA740

    // --- packet readers ---
    // 0x8BE4F0: the item of an item packet; bValid is kept in m_bValid (0 for an empty slot).
    void Read(CMsgStreamBuffer* pMsg, BYTE bValid);
    // 0x8BB130: the rental terms (a dword of RENT_FLAG_* bits first).
    void ReadRentInfo(CMsgStreamBuffer* pMsg);
    // 0x8BCDF0: the magic parameters (a count byte, then 8-byte id / value pairs).
    void ReadMagicParams(CMsgStreamBuffer* pMsg);
    // 0x8BB070: the two option blocks (type 1: the fixed magic options; type 2: the advanced plus).
    void ReadOptionData(CMsgStreamBuffer* pMsg);

    // --- state ---
    // 0x8BCBC0: the empty item.
    void Reset();
    // 0x8BBD40: no magic parameters.
    void ClearMagicParams();
    // 0x8BD760: one magic parameter (kept when the id is already there).
    void AddMagicParam(WORD wId, DWORD dwValue);
    // 0x8BBE10: the time left of a time-limited item; when it runs out the item's expiry effect is
    // attached to the local player.
    void SetRemainTime(__int64 n64RemainMs);
    // 0x8BAE30: a time-limited item whose clock runs (a timed consumable in state 2 / 3, or a
    // time-limited equipment piece in state 1).
    bool IsRemainTimeRunning();
    // 0x8BAED0: a running clock loses nElapsedMs (floored at 0). The time left, -1 when not running.
    __int64 DecreaseRemainTime(int nElapsedMs);
    // 0x8BD7C0: every timed effect loses nElapsedMs; the first one that runs out is dropped.
    void UpdateTimedEffects(int nElapsedMs);
    // 0x8BE270: the timed effect dwId (or the first free entry) takes the values; else a new one.
    STimedEffect* SetTimedEffect(BYTE byKind, DWORD dwId, DWORD dwRemainMs, DWORD dwParam, BYTE byValue);
    // 0x8BCCE0: one charge (1000) of the MATTR_REINFORCE_ITEM parameter is used. FALSE without one.
    BOOL ConsumeReinforceCharge();

    // --- the derived stats ---
    // 0x8BD980: the stat byIndex of the item kind wTypeBits from the roll byRoll (0..31).
    void ApplyStatRoll(WORD wTypeBits, BYTE byIndex, BYTE byRoll);
    // 0x8BE220: the twelve rolls of m_qwVariance.
    void ApplyAllStatRolls(WORD wTypeBits);
    // 0x8BEAE0: the set bonus level of the local player's equipped set pieces (bApply 0: none), then
    // the stats again.
    void UpdateSetBonus(BOOL bApply);
    // 0x8BD220 / 0x8BD3E0 / 0x8BD510: the durability / hit rate / parry with the magic parameters.
    void ApplyDurabilityParams();
    void ApplyHitRateParams();
    void ApplyParryParams();
    // 0x8BE3A0: the magic options assigned to the item kind (magicoptionassign.txt).
    void CollectCategoryOptions();

    // --- queries ---
    // 0x8BACC0: the repair cost (expendables and accessories assert).
    int GetRepairCost();
    // 0x8BD0E0: not equipment, or no MATTR_NOT_REPARABLE / exhausted MATTR_REPAIR parameter.
    bool IsRepairable();
    // 0x8BD660: a MATTR_REPAIR parameter.
    bool HasRepairParam();
    // 0x8BAF10: the item may be traded; bNotify 1 prints the reason when not.
    bool CanTrade(BYTE bNotify);
    // 0x8BB570: the REQ_* checks of wChecks hold for the local player.
    bool CheckRequirements(WORD wChecks);
    // 0x8BB9A0: a fortress item may be used now (byChecks 1: guild authority, 2: siege state,
    // 4: the fortress war state).
    bool CanUseFortressItem(BYTE byChecks);
    // 0x8BBEE0
    LWString GetName();
    // 0x8BC0C0 (index WStringParamDtor2): m_strExtraText becomes strText (by value).
    void SetExtraText(LWString strText);
    // 0x8BC130: the name of the item's set (refsetitemgroup.txt), L"" when none.
    LWString GetSetItemName();

public:
    BYTE                m_bValid;               // +0x028 the slot holds an item (Read's argument)
    BYTE                m_abyPad029[3];         // +0x029
    DWORD               m_dwSlot;               // +0x02C -1: none
    BYTE                m_bHasReinforceParam;   // +0x030 a MATTR_REINFORCE_ITEM parameter was read
    BYTE                m_abyPad031[3];         // +0x031
    DWORD               m_dwRefItemId;          // +0x034 the item record id
    DWORD               m_dwCosRefObjId;        // +0x038 pet items: the COS's character record
    DWORD               m_dwCosUniqueId;        // +0x03C pet items: the COS's unique id
    LWString            m_strName;              // +0x040 pet items: the COS's name
    BYTE                m_byState;              // +0x05C time-limited items: the state; pets: summoned
    BYTE                m_abyPad05D[3];         // +0x05D
    __int64             m_n64RemainMs;          // +0x060 time-limited items: the time left (-1: none)
    DWORD               m_dwRemainStamp;        // +0x068 the time stamp of m_n64RemainMs
    DWORD               m_bRemainRunning;       // +0x06C SetRemainTime: the clock was running
    BYTE                m_bySetBonusLevel;      // +0x070 UpdateSetBonus (MATTR_REINFORCE_ITEM_SET)
    BYTE                m_byAdvancedLevel;      // +0x071 ReadOptionData type 2
    BYTE                m_abyPad072[2];         // +0x072
    SMagicOptionSlot    m_aMagicOptions[MAGIC_OPTION_SLOT_COUNT];  // +0x074
    BYTE                m_byOptLevel;           // +0x08C the plus value (with the advanced plus)
    BYTE                m_abyPad08D[3];         // +0x08D
    unsigned __int64    m_qwVariance;           // +0x090 twelve 5-bit stat rolls
    DWORD               m_dwDurability;         // +0x098
    DWORD               m_dwQuantity;           // +0x09C the stack count (1 for non-expendables)
    DWORD               m_dwGoldAmount;         // +0x0A0 gold and 3/2/3/1 items: a dword amount
    BYTE                m_byMagicParamNum;      // +0x0A4 the count read (<= MAX_MAGPARAM_PER_ITEM)
    BYTE                m_byPositiveParamNum;   // +0x0A5 without the '-' attributes
    BYTE                m_abyPad0A6[2];         // +0x0A6
    LWString            m_strExtraText;         // +0x0A8 3/3/8 items: the text of the packet
    MagicParamMap       m_mapMagicParams;       // +0x0C4
    CategoryOptionVec   m_vecCategoryOptions;   // +0x0D0 the kind's assigned options not yet on the item
    SStats              m_stats;                // +0x0E0
    LVector<DWORD>::Type m_vec144;              // +0x144 no writer in the item code (copied, freed)
    TimedEffectVec      m_vecTimedEffects;      // +0x154
    DWORD               m_dwPad164;             // +0x164
    SRentItemRecord     m_rent;                 // +0x168 the rental terms
};

C_ASSERT(sizeof(CSOItem::SMagicOptionSlot) == 0x08);
C_ASSERT(offsetof(CSOItem::SStats, nParryTotal)   == 0x4C);
C_ASSERT(offsetof(CSOItem::SStats, byRollPhyAtk)  == 0x54);
C_ASSERT(sizeof(CSOItem::SStats) == 0x64);
C_ASSERT(sizeof(CSOItem::STimedEffect) == 0x14);
C_ASSERT(sizeof(CSOItem::TimedEffectVec) == sizeof(LVector<CSOItem::STimedEffect*>::Type));
C_ASSERT(offsetof(CSOItem, m_bValid)            == 0x028);
C_ASSERT(offsetof(CSOItem, m_dwSlot)            == 0x02C);
C_ASSERT(offsetof(CSOItem, m_bHasReinforceParam) == 0x030);
C_ASSERT(offsetof(CSOItem, m_dwRefItemId)       == 0x034);
C_ASSERT(offsetof(CSOItem, m_strName)           == 0x040);
C_ASSERT(offsetof(CSOItem, m_byState)           == 0x05C);
C_ASSERT(offsetof(CSOItem, m_n64RemainMs)       == 0x060);
C_ASSERT(offsetof(CSOItem, m_bRemainRunning)    == 0x06C);
C_ASSERT(offsetof(CSOItem, m_bySetBonusLevel)   == 0x070);
C_ASSERT(offsetof(CSOItem, m_aMagicOptions)     == 0x074);
C_ASSERT(offsetof(CSOItem, m_byOptLevel)        == 0x08C);
C_ASSERT(offsetof(CSOItem, m_qwVariance)        == 0x090);
C_ASSERT(offsetof(CSOItem, m_dwQuantity)        == 0x09C);
C_ASSERT(offsetof(CSOItem, m_byMagicParamNum)   == 0x0A4);
C_ASSERT(offsetof(CSOItem, m_strExtraText)      == 0x0A8);
C_ASSERT(offsetof(CSOItem, m_mapMagicParams)    == 0x0C4);
C_ASSERT(offsetof(CSOItem, m_vecCategoryOptions) == 0x0D0);
C_ASSERT(offsetof(CSOItem, m_stats)             == 0x0E0);
C_ASSERT(offsetof(CSOItem, m_vec144)            == 0x144);
C_ASSERT(offsetof(CSOItem, m_vecTimedEffects)   == 0x154);
C_ASSERT(offsetof(CSOItem, m_rent)              == 0x168);
C_ASSERT(sizeof(CSOItem) == 0x1D0);
