#include "CharacterVisualChange.h"

#include "BSLib/BSDebug.h"                          // BS_ASSERT / BSAssertDialog
#include "gfxmainframe/String/StringProcessW.h"        // CStringProcessW
#include "gfxmainframe/String/StringSeparatorsW.h"     // STRING_SEPARATORS_W
#include "Client/Util/StringConvert.h"                          // WideToLString
#include "Client/Resource/Animation/AnimationSetNames.h"                      // FindAnimationSetByName (0xA5B300)
#include "Client/Object/CCObjCharacter.h"                         // the queried character model
#include "Client/Object/ICompoundObj.h"                           // its engine model (m_pAnim)
#include <intrin.h>                                 // __debugbreak


// 0x4E7F80
CharacterVisualChange::Condition::Condition()
{
    // vptr install is compiler-emitted; the body zeroes both fields (stores at +0x04 and +0x08).
    m_value   = 0;
    m_field08 = 0;
}

// 0x4E7FB0 (vftable slot 0, scalar deleting destructor)
CharacterVisualChange::Condition::~Condition()
{
    // Reinstall the vptr only (compiler-emitted); no field teardown. The scalar deleting thunk frees
    // this through j__free when its flags bit 0 is set.
}

// 0x4E8510 (vftable slot 1)
bool CharacterVisualChange::Condition::MatchesTag(const Condition* pOther)
{
    if ( pOther && m_value )
    {
        if ( pOther->m_value == m_value )
            return true;
    }
    return false;
}

// 0x4E84E0 (vftable slot 2) — same predicate body as MatchesTag in the binary.
bool CharacterVisualChange::Condition::MatchesCondition(const Condition* pOther)
{
    if ( pOther && m_value )
    {
        if ( pOther->m_value == m_value )
            return true;
    }
    return false;
}

// 0x4E8540 (vftable slot 3): base stub, returns false.
bool CharacterVisualChange::Condition::LoadArguments(const LVector<int>::Type* pInts,
                                                     const LVector<LWString>::Type* pTokens)
{
    return false;
}

// 0x4E8550 (vftable slot 4): base stub, returns 0.
int CharacterVisualChange::Condition::EvaluatePrimary(CICharactor* pChar)
{
    return 0;
}

// 0x4E8560 (vftable slot 5): base stub, returns 0.
int CharacterVisualChange::Condition::EvaluateSecondary(CICharactor* pChar)
{
    return 0;
}

// ---- CharacterVisualChange::VisualData ----

// 0x4EA1D0: zero the six scalar fields; the two LWString members default-construct empty. The binary
// then calls LWString::assign(L"", 0) twice, a no-op on an already-empty SSO string. Shared owner for
// the derived CObj* CreateVisualData factories (each does `new VisualData`).
CharacterVisualChange::VisualData::VisualData()
    : byFlag(0), nValue04(0), nValue08(0), nValue0C(0), nValue10(0), pAnimationSet(NULL)
{
}

// 0x4EA570
BOOL CharacterVisualChange::VisualData::Parse(CStringProcessW* pStr, STRING_SEPARATORS_W* pStrEnd)
{
    // Original source file/line: CharacterVisualChangeManager.cpp lines 510/511.
    BS_ASSERT( NULL != pStr );
    BS_ASSERT( NULL != pStrEnd );

    nValue04 = pStr->ReadInt(NULL, true);
    nValue08 = pStr->ReadInt(NULL, true);
    nValue0C = pStr->ReadInt(NULL, true);
    byFlag   = (BYTE)pStr->ReadInt(NULL, true);
    nValue10 = pStr->ReadInt(NULL, true);

    // "xxx" is the empty-field sentinel.
    LWString strToken;
    pStr->ReadToken(&strToken, pStrEnd, true, false);
    if (strToken == L"xxx")
        pAnimationSet = NULL;
    else
    {
        LString strName = WideToLString(strToken);
        pAnimationSet = FindAnimationSetByName(&strName);
    }

    for (int i = 0; i < 2; ++i)
    {
        pStr->ReadToken(&strVisual[i], pStrEnd, true, false);
        if (strVisual[i] == L"xxx")
            strVisual[i].clear();
    }
    return TRUE;
}

// ---- CharacterVisualChange::CObject ----

// 0x4E8440
CharacterVisualChange::CObject::CObject()
{
    // vptr install is compiler-emitted; the body zeroes the three fields.
    m_dwID        = 0;
    m_pCondition  = 0;
    m_pVisualData = 0;
}

// 0x4E9A10 (slot 0 scalar deleting destructor 0x4E9A20)
CharacterVisualChange::CObject::~CObject()
{
    // Reset the vptr to CObject (compiler-emitted) and release the owned data.
    ReleaseOwnedData();
}

// 0x4E87B0 (slot 1): ignores the game-time condition, returns 0.
int CharacterVisualChange::CObject::RejectRequest(const Condition* pGameTime)
{
    return 0;
}

// 0x4E8790 (slot 3): ignores the queried character, returns 1.
int CharacterVisualChange::CObject::AcceptRequest(const CCObjCharacter* pChar)
{
    return 1;
}

// 0x4E87A0 (slot 4): ignores the queried character, returns 0.
int CharacterVisualChange::CObject::RejectSecondaryRequest(const CCObjCharacter* pChar)
{
    return 0;
}

// 0x4E87C0: primary predicate of the owned condition (Condition vslot 4), 0 when there is none.
int CharacterVisualChange::CObject::ApplyVisualChange(CICharactor* pChar)
{
    if ( !m_pCondition )
        return 0;
    return m_pCondition->EvaluatePrimary(pChar);
}

// 0x4E87E0: secondary predicate of the owned condition (Condition vslot 5), 0 when there is none.
int CharacterVisualChange::CObject::RestoreVisualChange(CICharactor* pChar)
{
    if ( !m_pCondition )
        return 0;
    return m_pCondition->EvaluateSecondary(pChar);
}

// 0x4E8800
int CharacterVisualChange::CObject::MatchesCondition(const Condition* pQuery)
{
    if ( !pQuery || !m_pCondition )
        return 0;
    return m_pCondition->MatchesCondition(pQuery);
}

// ---- CharacterVisualChange::VisualOutput ----

// 0x4E8750
BOOL CharacterVisualChange::VisualOutput::ConflictsWith(const VisualOutput* pOther) const
{
    if ( !pOther )
        return FALSE;
    if ( !(nField04 & pOther->nField04) )
        return FALSE;
    return !dwID || (nField04 & ~nField08 & pOther->nField04) || dwID != pOther->dwID;
}

// 0x4E8F90
BOOL CharacterVisualChange::VisualOutput::CanOverride(const VisualOutput* pOther) const
{
    return !pOther || !ConflictsWith(pOther) || pOther->byFlag > byFlag;
}

// 0x4E9950: release the owned condition (via its virtual dtor) and the visual record; always returns 1.
int CharacterVisualChange::CObject::ReleaseOwnedData()
{
    if ( m_pCondition )
    {
        delete m_pCondition;          // Condition vslot 0, scalar deleting destructor
        m_pCondition = 0;
    }
    if ( m_pVisualData )
    {
        delete m_pVisualData;         // tears down the two embedded LWString members, then frees
        m_pVisualData = 0;
    }
    return 1;
}

// 0x4EA860 (vftable slot 2): fill pOut from the chosen visual string. The caller owns pOut.
int CharacterVisualChange::CObject::BuildVisualOutput(const CCObjCharacter* pChar, VisualOutput* pOut)
{
    pOut->byFlag      = 0;
    pOut->nField04    = 0;
    pOut->nField08    = -1;
    pOut->nField10    = 0;
    pOut->dwID        = 0;
    pOut->strVisual.erase();          // original assigns an empty range, i.e. clears the string

    if ( !m_pCondition || !pChar || !m_pVisualData )
        return 0;

    pOut->dwID = m_dwID;

    // The character's engine model (ICompoundObj slot 13, the info word of its resource) picks the
    // secondary visual when nonzero.
    const bool bSecondary = pChar->m_pAnim->GetResourceInfoFlags() != 0;
    pOut->strVisual = WideToLString(m_pVisualData->strVisual[bSecondary ? 1 : 0]);
    return 1;
}

// 0x4ED440: load id + condition + visual data from the token reader; 1 on success.
BOOL CharacterVisualChange::CObject::LoadFromTokens(int dwID, CStringProcessW* pStr,
                                                    STRING_SEPARATORS_W* pStrEnd)
{
    // Original source file/line: CharacterVisualChangeManager.cpp lines 645/646.
    BS_ASSERT( NULL != pStr );
    BS_ASSERT( NULL != pStrEnd );

    m_dwID = dwID;

    // A null-created sub-object is skipped and still counts as success ("xxx" is the empty-field sentinel).
    m_pCondition = CreateCondition();
    if ( m_pCondition && !m_pCondition->ParseArguments(pStr, pStrEnd) )
        return 0;

    m_pVisualData = CreateVisualData();
    if ( m_pVisualData && !m_pVisualData->Parse(pStr, pStrEnd) )
        return 0;

    return 1;
}

// 0x4ED040
BOOL CharacterVisualChange::Condition::ParseArguments(CStringProcessW* pStr, STRING_SEPARATORS_W* pStrEnd)
{
    // Original source file/line: CharacterVisualChangeManager.cpp lines 23/24.
    if ( !pStr && !BSAssertDialog(23, "D:\\vss-od\\Silkroad\\Client\\client\\CharacterVisualChangeManager.cpp",
                                  "NULL != pStr") )
        __debugbreak();
    if ( !pStrEnd && !BSAssertDialog(24, "D:\\vss-od\\Silkroad\\Client\\client\\CharacterVisualChangeManager.cpp",
                                     "NULL != pStrEnd") )
        __debugbreak();

    LWString strToken(L"");
    LVector<int>::Type vecInts;
    LVector<LWString>::Type vecTokens;
    m_field08 = pStr->ReadInt(NULL, true);
    for ( int i = 0; i < 4; ++i )
        vecInts.push_back(pStr->ReadInt(NULL, true));
    for ( int i = 0; i < 4; ++i )
    {
        pStr->ReadToken(&strToken, pStrEnd, true, false);
        if ( strToken == L"xxx" )      // the empty-field sentinel
            strToken.clear();
        vecTokens.push_back(strToken);
    }
    return LoadArguments(&vecInts, &vecTokens) == true;
}
