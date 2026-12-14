#pragma once

#include <windows.h>
#include <stddef.h>                  // offsetof
#include "BSLib/PoolStl.h"           // LMap / LMultiMap / LString
#include "CCObjAnimation.h"          // the base: the engine model wrapper
#include "CharacterVisualChange.h"   // VisualData / VisualOutput
#include "TypeID.h"                  // STypeID

class CICharactor;
struct SItemRecord;

// CCObjCharacter (RTTI .?AVCCObjCharacter@@, vftable 0xDE5FD8, 9 slots; source
// "D:\vss-od\Silkroad\Client\client\CObjCharacter.cpp"): the model of a character that wears
// equipment - a CCObjAnimation that also tracks the nine equipment visual slots (twice: the normal set
// and the set worn while transformed), the visual-change objects attached to the model
// (CharacterVisualChange), the two default clothes of a naked body, the item sets the character
// wears, and the animation set its weapon or visual change selects. sizeof 0x1A4 (CICCos /
// CICUser operator new 0x1A4); held by CIObject::m_pAnimation and owned there.
//
// "Transformed" (IsTransformed) means the owner wears an override ref object (a transformation): the
// equipment / visual calls then work on the alternate slot set and the alternate maps unless the
// caller asks for the primary ones (bPrimaryOnly). SwapAppearanceEquipment moves the sets across.
class CCObjCharacter : public CCObjAnimation
{
public:
    enum
    {
        EQUIP_VISUAL_COUNT = 9,   // the visual equipment slots (assert "dwSlotPos < EQUIP_VISUAL_COUNT")
        DEFAULT_WEAR_NUM   = 2    // the default clothes (top, bottom)
    };

    // One visual equipment slot: the item worn, its plus value and the visual-change object it maps to.
    struct SEquipSlot
    {
        DWORD dwItemId;     // +0x00 ref item id (0 = empty)
        BYTE  byPlus;       // +0x04 the plus value (selects the item glow)
        BYTE  abPad05[3];   // +0x05
        DWORD dwVisualId;   // +0x08 CDataManager::FindVisualForItem(dwItemId) (0 = none)
    };

    // A visual attached to the model (value of m_mapEquipVisuals, keyed by the visual-change object
    // id). The resources are the engine handles ICompoundObj::DispatchResourceOperation returned; the
    // animations the handles PlayEquipmentAnimation returned for them.
    struct SEquipVisual
    {
        DWORD dwItemId;      // +0x00 the item the visual belongs to (0 for a visual-change object)
        int   nResource;     // +0x04 the main model resource
        int   nResource2;    // +0x08 the second one (the left hand of a dual weapon / the add-attach model)
        DWORD dwSlot;        // +0x0C the equipment slot (VisualOutput::nField08; -1 = none)
        void* pAnimation;    // +0x10 the animation of nResource
        void* pAnimation2;   // +0x14 the animation of nResource2
        BYTE  byFlag;        // +0x18 the priority byte of the visual
        BYTE  abPad19[3];    // +0x19
        DWORD dwVisualId;    // +0x1C the visual-change object id (the map key)
    };

    // A default cloth (worn when no equipment covers that body part).
    struct SDefaultWear
    {
        void* pResource;     // +0x00 the resource object (IResourceMgr::AcquireResourceObject)
        int   nResource;     // +0x04 its engine handle (AttachResource)
    };

    // The pieces of one item set the character wears (value of m_mapEquipSets; operator new(8),
    // released with free).
    struct SEquipSetTrack
    {
        DWORD dwSlotMask;    // +0x00 one bit per worn slot
        DWORD nCount;        // +0x04 the number of bits set
    };

    typedef LMap<DWORD, SEquipVisual>::Type     EquipVisualMap;   // visual id -> attached visual
    typedef LMultiMap<DWORD, DWORD>::Type       AttachMap;        // priority byte -> visual id
    typedef LMap<DWORD, DWORD>::Type            ItemVisualMap;    // item id -> visual id
    typedef LMap<DWORD, DWORD>::Type            VisualMaskMap;    // mask key -> mask bits
    typedef LMap<DWORD, SEquipSetTrack*>::Type  EquipSetMap;      // set id -> worn pieces

    // 0xA61C90: the base, the empty containers, pOwner (NULL for a model without a character), all slots
    // empty, no attachment selected, then ResetAnimationResource and ResetVisualMask.
    explicit CCObjCharacter(CICharactor* pOwner);
    // slot 0 (0xA61EC0) / body 0xA615F0: the containers tear down (the set trackers are not freed),
    // then the base.
    virtual ~CCObjCharacter();

    // --- CCObjAnimation overrides -----------------------------------------------------------------
    // slot 1 (0xA5CF90): the base reset, no body shape, the attached visuals forgotten (not detached),
    // the default clothes and the fortress fields cleared.
    virtual void ResetAnimationResource();
    // slot 2 (0xA5B900): jmp to the base slot 0xA5B520 (record lookup + LoadAnimationByName).
    virtual void LoadCharacterAnimationResource(DWORD dwRefObjId, int nFlags);
    // slot 3 (0xA5FAF0): play nIndex of the visual-change animation set (not while riding), else of
    // the weapon set.
    virtual void* PlayDefaultAnimation(int nIndex, DWORD dwMode, DWORD dwParam5, DWORD dwFlags, float fBlend, float fRange);
    // slot 5 (0xA5E190): queue the per-handle command of nIndex in the same set order.
    virtual int  FindDefaultAnimation(int nIndex, DWORD dwParam);
    // slot 6 (0xA5C9F0): queue the weight of nIndex of the weapon set.
    virtual void SetDefaultAnimationSpeed(int nIndex, float fWeight);
    // slot 7 (0xA5BCD0): let the owner re-apply its attachment rule (kind 2), then the base hook.
    virtual void OnAnimationPlay(LString* pName, int nIndex);
    // slot 8 (0xA61C60): re-pick the weapon set, rebuild the equipment visuals, refresh the model.
    virtual void RefreshAnimation();

    // --- body shape -------------------------------------------------------------------------------
    // 0xA5B910: the uniform scale of the body shape (0 for none).
    float GetBodyScale() const;
    // 0xA5B960: remember byShape (low nibble: the scale preset 0..4, high nibble: the height level
    // 0..7) and apply it to the model.
    void SetBodyShape(BYTE byShape, int bForce);

    // --- owner state --------------------------------------------------------------------------------
    // 0xA5BA70: the owner wears an override ref object (it is transformed).
    BOOL IsTransformed() const;
    // 0xA5BE70: the owner rides something.
    BOOL IsRiding() const;
    // 0xA5C630: the owner's ref object is a player character (bionic, TypeID 1 / 1).
    BOOL IsOwnerPlayerCharacter() const;

    // --- equipment slots ----------------------------------------------------------------------------
    // 0xA5BB50 / 0xA5BB90: the item / plus value in primary slot nSlot.
    DWORD GetEquipItemId(UINT nSlot) const;
    BYTE  GetEquipPlus(UINT nSlot) const;
    // 0xA5BBD0: the item record in primary slot nSlot (NULL when empty).
    SItemRecord* GetEquippedItemData(UINT nSlot) const;
    // 0xA5BFE0: the slot whose visual (primary or alternate) is dwVisualId, else -1.
    int FindEquipmentSlot(DWORD dwVisualId) const;
    // 0xA61010: wear dwItemId (0 = take off) in nSlot (< 9; 9..12 only count towards the item set),
    // updating the attached visuals, the set tracking and the set models. bPrimaryOnly forces the
    // primary set while transformed. Returns 1 for a visual slot.
    int SetEquipVisual(UINT nSlot, DWORD dwItemId, BYTE byPlus, int bPrimaryOnly);
    // 0xA5FA50: everything taken off; the default clothes come back.
    void ResetEquipment();
    // 0xA605A0: bTransformed: move the primary set into the alternate one (restoring the attached
    // visual-change objects), else back.
    void SwapAppearanceEquipment(int bTransformed);

    // --- item visuals (CharacterVisualChange objects per item) ----------------------------------------
    // 0xA60EF0: attach the visual of dwItemId (and its game-time visual) and remember it.
    void AddItemVisuals(DWORD dwItemId);
    // 0xA60470: the reverse.
    void RemoveItemVisuals(DWORD dwItemId);
    // 0xA5E1F0: dwItemId has a remembered visual (in the current set).
    BOOL HasItemVisual(DWORD dwItemId) const;
    // 0xA5D950: the item whose remembered visual is dwVisualId, else -1 (primary set only).
    int FindItemByVisual(DWORD dwVisualId) const;
    // 0xA60F90: switch the selected attachment (an OptimizeCloth visual; -1 = none).
    void SetSelectedAttachment(int nAttachment);
    // 0xA5B9D0: an attachment is selected.
    BOOL HasSelectedAttachment() const { return m_nSelectedAttachment >= 0; }

    // --- attached visual-change objects -------------------------------------------------------------
    // 0xA609F0: add dwVisualId to the attach map (by its priority) unless it is there.
    void AddAttachedVisual(DWORD dwVisualId, int bPrimaryOnly);
    // 0xA5FB90: remove the first entry of dwVisualId from the attach map.
    void RemoveAttachedVisual(DWORD dwVisualId, int bPrimaryOnly);
    // 0xA5E270: dwVisualId is in the attach map (the alternate one while transformed, unless
    // bPrimaryOnly is 1).
    BOOL HasAttachedVisual(DWORD dwVisualId, int bPrimaryOnly) const;
    // 0xA5D010: both attach maps emptied.
    void ClearAttachmentMaps();

    // --- the visuals on the model -------------------------------------------------------------------
    // 0xA611E0: drop the visuals whose objects no longer accept the character, then load every attached
    // visual that wins its mask, the default clothes and the animation set of the visual change.
    void RebuildEquipmentVisuals();
    // 0xA60A90: build the visual output of object dwVisualId for this character and load it.
    int AttachVisualObject(DWORD dwVisualId);
    // 0xA604F0: load the visual pVisual describes and apply the object's visual change to the owner.
    SEquipVisual LoadVisualAttachment(const CharacterVisualChange::VisualOutput* pVisual);
    // 0xA5F4F0: load the model resources of one visual (an item model with its weapon variants, or
    // a visual-change model), play their animations and remember it under dwVisualId.
    SEquipVisual LoadEquipmentVisual(const LString* pstrVisual, DWORD dwSlot, const SItemRecord* pItem,
                                     BYTE byFlag, DWORD dwVisualId);
    // 0xA5F3E0: the glow (by plus value) and the palette effects of dwItemId on resource nResource.
    void ApplyItemVisualEffects(DWORD dwItemId, int nResource, BYTE byPlus);
    // 0xA5BB00: detach the two resources of pVisual and restore its object's visual change.
    void ReleaseEquipVisual(const SEquipVisual* pVisual);
    // 0xA5FCA0: release the visual dwVisualId (bErase 1: also forget it). 0 when it is not attached.
    int RemoveEquipVisual(DWORD dwVisualId, int bErase);
    // 0xA5FD30: dwVisualId is attached.
    BOOL HasEquipVisual(DWORD dwVisualId) const;
    // 0xA5FD70: the attached visual dwVisualId shows another item / plus value than its slot.
    BOOL IsEquipVisualChanged(DWORD dwVisualId) const;
    // 0xA5BC20: play animation nIndex for resource nResource (index 0 while riding); a current
    // animation pCurrent is kept unless the set has another one for the resource.
    void* PlayEquipmentAnimation(int nResource, int nIndex, void* pCurrent);
    // 0xA5E100: PlayEquipmentAnimation for every attached visual.
    void UpdateEquipmentAnimations(int nIndex);

    // --- visual mask --------------------------------------------------------------------------------
    // 0xA5D080: no mask bits, no mask entries, no visual animation set.
    void ResetVisualMask();
    // 0xA5FE00: add the mask of visual dwVisualId (and pick up its animation set). 0 without a record.
    int AddVisualMask(DWORD dwVisualId);
    // 0xA5DA10: the mask accumulated so far as seen by mask key dwKey, into pOut's leading fields.
    int BuildVisualMask(DWORD dwKey, CharacterVisualChange::VisualData* pOut) const;

    // --- default clothes ----------------------------------------------------------------------------
    // 0xA5E010: wear each default cloth unless an attached visual covers its body part (or the option
    // hides them).
    int RefreshDefaultWear();
    // 0xA5CCA0: load default cloth nWear for the owner's race / gender and armour category.
    void LoadDefaultWear(UINT nWear, UINT nEquipSlot);
    // 0xA5BA90: take default cloth nWear off.
    void RemoveDefaultWear(UINT nWear);
    // 0xA5C670: 1 / 2 / 3 for the armour category of the first worn armour piece, else 0.
    int GetArmorCategory() const;
    // 0xA5C760: the type id of default cloth nWear for the race byCountry.
    STypeID BuildDefaultWearType(BYTE byCountry, UINT nWear) const;

    // --- animation sets -----------------------------------------------------------------------------
    // 0xA5C740: the weapon animation set (picked on first use).
    const LString* GetAnimationSetName();
    // 0xA5BD10: pick the weapon set (rider set while riding); when it changes, re-enter the owner's
    // stance states. 1 when it changed.
    int UpdateWeaponAnimationSet();
    // 0xA5BEB0: apply a changed visual-change animation set the same way.
    void UpdateVisualAnimationSet();

    // --- item sets ----------------------------------------------------------------------------------
    // 0xA5FF00 / 0xA5FFD0: count / uncount slot bit nBit (the slots 9..12) of dwItemId's set.
    void AddEquipmentSetSlot(BYTE nBit, DWORD dwItemId);
    void RemoveEquipmentSetSlot(BYTE nBit, DWORD dwItemId);
    // 0xA60080 / 0xA60160: the same for the item's own equipment slot.
    void AddEquipmentSetItem(DWORD dwItemId);
    void RemoveEquipmentSetItem(DWORD dwItemId);
    // 0xA60220: every piece of dwItemId's set is worn.
    BOOL IsEquipmentSetComplete(DWORD dwItemId) const;
    // 0x6763E0 / 0x676440 (the set help of CIFSlotWithHelp, CSOItem): the number of worn pieces / the
    // slot bits of the worn pieces of item set dwSetId; 0 when none of it is worn.
    int   GetEquippedSetCount(DWORD dwSetId);
    DWORD GetEquippedSetMask(DWORD dwSetId);
    // 0xA5F330: forget every set (the trackers freed).
    void ClearEquipmentSets();
    // 0xA60C60: switch the models of the worn set pieces between their normal and complete-set files.
    void ApplyEquipmentSetModels(BOOL bEquip, DWORD dwItemId);

    // --- copies -------------------------------------------------------------------------------------
    // 0xA617D0: wear what pSource wears (its alternate set when bTransformed) and its body shape.
    void CopyCharacterAppearance(const CCObjCharacter* pSource, int bTransformed);
    // 0xA619E0: the same on a fresh model loaded from pstrModel (the ref object of pSource's
    // transformation when bTransformed is 1 and it has one, else pRefData).
    void LoadCopiedCharacterAppearance(LString* pstrModel, const CCObjCharacter* pSource,
                                       SObjectDefinition* pRefData, int bTransformed);

    // 0x00EC64B0: the uniform model scale of the body-shape presets 0..4 (also the preview window
    // CIFCharacterWnd blends to it).
    enum { BODY_SHAPE_COUNT = 5 };
    static const float s_afBodyScales[BODY_SHAPE_COUNT];

private:
    // The current slot set (alternate while transformed unless bPrimaryOnly).
    SEquipSlot& CurrentSlot(UINT nSlot, int bPrimaryOnly);

public:
    BYTE            m_byBodyShape;                         // +0x030 0xFF = none
    BYTE            abPad031[3];                           // +0x031
    CICharactor*    m_pOwner;                              // +0x034 the character (NULL for a preview)
    SEquipSlot      m_slots[EQUIP_VISUAL_COUNT];           // +0x038 the normal set
    SEquipSlot      m_slotsTransformed[EQUIP_VISUAL_COUNT];// +0x0A4 the set worn while transformed
    EquipVisualMap  m_mapEquipVisuals;                     // +0x110 the visuals on the model
    SDefaultWear    m_defaultWear[DEFAULT_WEAR_NUM];       // +0x11C
    DWORD           m_dwUnknown12C;                        // +0x12C zeroed only
    DWORD           m_dwUnknown130;                        // +0x130 zeroed only
    int             m_nSelectedAttachment;                 // +0x134 -1 = none
    DWORD           m_bFortressAppearance;                 // +0x138 the fortress appearance code
    int             m_nFortressResource;                   // +0x13C  (LoadFortressAppearance 0xA5D2F0 /
    int             m_nFortressVisualId;                   // +0x140  RemoveFortressAppearance 0xA5BA20, dead)
    AttachMap       m_mapAttach;                           // +0x144 the attached visual-change objects
    AttachMap       m_mapAttachTransformed;                // +0x150  ... while transformed
    ItemVisualMap   m_mapItemVisuals;                      // +0x15C the item visuals
    ItemVisualMap   m_mapItemVisualsTransformed;           // +0x168  ... while transformed
    DWORD           m_dwVisualMask;                        // +0x174 the body parts the visuals cover
    BYTE            m_byVisualMaskFlag;                    // +0x178 the priority of the last mask
    BYTE            abPad179[3];                           // +0x179
    VisualMaskMap   m_mapVisualMask;                       // +0x17C
    const LString*  m_pVisualAnimationSet;                 // +0x188 the set the visual change asks for
    const LString*  m_pAnimationSetName;                   // +0x18C the weapon set (g_aAnimationSetNames)
    const LString*  m_pAppliedVisualAnimationSet;          // +0x190 the visual-change set in use
    EquipSetMap     m_mapEquipSets;                        // +0x194 the worn item sets
    BYTE            m_bSetComplete;                        // +0x1A0 a worn set is complete
    BYTE            m_bSetModelsApplied;                   // +0x1A1 the complete-set models were applied
    BYTE            m_bSetModelsRestored;                  // +0x1A2 the normal models came back
    BYTE            byPad1A3;                              // +0x1A3
};

C_ASSERT(sizeof(CCObjCharacter::SEquipSlot)      == 0x0C);
C_ASSERT(sizeof(CCObjCharacter::SEquipVisual) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(CCObjCharacter::SEquipVisual, dwVisualId) == (sizeof(void*) == 8 ? 36 : 0x1C));
C_ASSERT(sizeof(CCObjCharacter::SDefaultWear) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(sizeof(CCObjCharacter::SEquipSetTrack)  == 0x08);
C_ASSERT(offsetof(CCObjCharacter, m_byBodyShape) == (sizeof(void*) == 8 ? 72 : 0x030));
C_ASSERT(offsetof(CCObjCharacter, m_pOwner) == (sizeof(void*) == 8 ? 80 : 0x034));
C_ASSERT(offsetof(CCObjCharacter, m_slots) == (sizeof(void*) == 8 ? 88 : 0x038));
C_ASSERT(offsetof(CCObjCharacter, m_slotsTransformed) == (sizeof(void*) == 8 ? 196 : 0x0A4));
C_ASSERT(offsetof(CCObjCharacter, m_mapEquipVisuals) == (sizeof(void*) == 8 ? 304 : 0x110));
C_ASSERT(offsetof(CCObjCharacter, m_defaultWear) == (sizeof(void*) == 8 ? 320 : 0x11C));
C_ASSERT(offsetof(CCObjCharacter, m_nSelectedAttachment) == (sizeof(void*) == 8 ? 360 : 0x134));
C_ASSERT(offsetof(CCObjCharacter, m_nFortressVisualId) == (sizeof(void*) == 8 ? 372 : 0x140));
C_ASSERT(offsetof(CCObjCharacter, m_mapAttach) == (sizeof(void*) == 8 ? 376 : 0x144));
C_ASSERT(offsetof(CCObjCharacter, m_mapAttachTransformed) == (sizeof(void*) == 8 ? 392 : 0x150));
C_ASSERT(offsetof(CCObjCharacter, m_mapItemVisuals) == (sizeof(void*) == 8 ? 408 : 0x15C));
C_ASSERT(offsetof(CCObjCharacter, m_mapItemVisualsTransformed) == (sizeof(void*) == 8 ? 424 : 0x168));
C_ASSERT(offsetof(CCObjCharacter, m_dwVisualMask) == (sizeof(void*) == 8 ? 440 : 0x174));
C_ASSERT(offsetof(CCObjCharacter, m_byVisualMaskFlag) == (sizeof(void*) == 8 ? 444 : 0x178));
C_ASSERT(offsetof(CCObjCharacter, m_mapVisualMask) == (sizeof(void*) == 8 ? 448 : 0x17C));
C_ASSERT(offsetof(CCObjCharacter, m_pVisualAnimationSet) == (sizeof(void*) == 8 ? 464 : 0x188));
C_ASSERT(offsetof(CCObjCharacter, m_pAnimationSetName) == (sizeof(void*) == 8 ? 472 : 0x18C));
C_ASSERT(offsetof(CCObjCharacter, m_pAppliedVisualAnimationSet) == (sizeof(void*) == 8 ? 480 : 0x190));
C_ASSERT(offsetof(CCObjCharacter, m_mapEquipSets) == (sizeof(void*) == 8 ? 488 : 0x194));
C_ASSERT(offsetof(CCObjCharacter, m_bSetComplete) == (sizeof(void*) == 8 ? 504 : 0x1A0));
C_ASSERT(sizeof(CCObjCharacter) == (sizeof(void*) == 8 ? 512 : 0x1A4));

// 0xA5A7D0 (CObjCharacter.cpp): the animation set of a weapon by its type word (TypeID4) and the
// wearer's race (byCountry: the one-handed sword of race 1); NULL for no weapon kind.
const LString* GetWeaponAnimationSet(WORD wTypeBits, BYTE byCountry);
// 0xA5B7E0 (CObjCharacter.cpp): scale the body bones of pModel for height level fLevel (0..4, 2 =
// neutral; skipped at 2 unless bForce).
void ApplyBodyHeightScales(ICompoundObj* pModel, float fLevel, int bForce);
