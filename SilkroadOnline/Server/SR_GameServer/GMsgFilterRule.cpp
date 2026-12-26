#include "SR_GameServer/GMsgFilterRule.h"

#include "BSNet/Msg.h"
#include "SR_GameServer/CmdSrcNet.h"
#include "SR_GameServer/GObjExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"

CGMsgFilter g_GMsgFilter;

// ---------------------------------------------------------------------------------------------
// CGMsgFilterRule

// sub_427870
CGMsgFilterRule::CGMsgFilterRule(int nMode, int nIndex)
{
    m_nMode = nMode;
    m_nIndex = nIndex;
    if (nMode == 1)
        m_pfnCheck = &CGMsgFilterRule::IsNotListed;
    else
        m_pfnCheck = &CGMsgFilterRule::IsListed;
}

// sub_4278E0
void CGMsgFilterRule::AddOpcode(WORD wOpcode)
{
    for (size_t i = 0; i < m_vecOpcodes.size(); ++i)
    {
        if (m_vecOpcodes[i] == wOpcode)
            BSAssertFail();
    }
    m_vecOpcodes.push_back(wOpcode);
}

// sub_427940
// Not in the original (fix): the opcodes are compared without the top four bits, as DispatchMsg
// finds the handler. The original compares the whole opcode, so a refused request passed in
// another form: 0x5150 reaches the handler of 0x7150.
BOOL CGMsgFilterRule::IsNotListed(WORD wOpcode)
{
    for (size_t i = 0; i < m_vecOpcodes.size(); ++i)
    {
        if ((m_vecOpcodes[i] & 0xFFF) == (DWORD)(wOpcode & 0xFFF))
            return FALSE;
    }
    return TRUE;
}

// sub_4279A0
BOOL CGMsgFilterRule::IsListed(WORD wOpcode)
{
    for (size_t i = 0; i < m_vecOpcodes.size(); ++i)
    {
        if (m_vecOpcodes[i] == wOpcode)
            return TRUE;
    }
    return FALSE;
}

// ---------------------------------------------------------------------------------------------
// CGMsgFilterEntry

// sub_427A00
CGMsgFilterEntry::CGMsgFilterEntry()
{
    m_dw00 = 0xFFFFFFFF;
    m_dw08 = 0xFFFFFFFF;
    m_dw04 = 0xFFFFFFFF;
}

// sub_427A60
CGMsgFilterEntry::~CGMsgFilterEntry()
{
    for (size_t i = 0; i < m_vecRules.size(); ++i)
    {
        CGMsgFilterRule* pRule = m_vecRules[i];
        if (pRule)
            delete pRule;
    }
}

// sub_427B80
void CGMsgFilterEntry::AddRule(CGMsgFilterRule* pRule)
{
    if (pRule->m_nIndex < 0 || (size_t)pRule->m_nIndex >= m_vecRules.size())
        BSAssertFail();
    if (m_vecRules[pRule->m_nIndex])
        BSAssertFail();
    m_vecRules[pRule->m_nIndex] = pRule;
}

// sub_427B20
BOOL CGMsgFilterEntry::Check(WORD wOpcode, BYTE byValue)
{
    if (byValue >= m_vecRules.size())
        BSAssertFail();
    CGMsgFilterRule* pRule = m_vecRules[byValue];
    if (!pRule)
        return TRUE;
    return pRule->Check(wOpcode);
}

// ---------------------------------------------------------------------------------------------
// The table of sub_427D90: per entry the size of its rule table, then the rules (mode 1: the
// opcodes are refused, mode 0: only they pass) in the order they are made.

namespace
{

struct GMSG_FILTER_RULE_DEF
{
    int         nEntry;
    int         nMode;
    int         nIndex;
    const WORD* pOpcodes;
    int         nOpcodes;
};

struct GMSG_FILTER_SIZE_DEF
{
    int     nEntry;
    int     nSize;
    int     nFirstRule;     // index into s_aRules
    int     nRules;
};

#define GMSG_OPCODES(name) static const WORD name[]
GMSG_OPCODES(s_aOp0_2) = { 0x3053, 0x7025, 0x3080, 0x7061, 0x7062, 0x7063, 0x7067, 0x7034,
                           0x7005, 0x7006, 0x704C, 0x7309, 0x7308, 0x730A, 0x715F, 0x34BF,
                           0x7121 };
GMSG_OPCODES(s_aOp1_1) = { 0x7021, 0x7023, 0x7024 };
GMSG_OPCODES(s_aOp1_4) = { 0x7021, 0x7023, 0x7024, 0x7070, 0x7046, 0x703E, 0x703F, 0x7074,
                           0x3091 };
GMSG_OPCODES(s_aOp1_8) = { 0x7021, 0x7070, 0x704F, 0x7023 };
GMSG_OPCODES(s_aOp1_9) = { 0x704C, 0x7025, 0x3053, 0x7005, 0x7006, 0x7045, 0x706A, 0x706B,
                           0x706C, 0x706D, 0x306E, 0x7069, 0x7074, 0x7070 };
GMSG_OPCODES(s_aOp1_10) = { 0x7045, 0x704C, 0x7025, 0x3053, 0x7005, 0x7006, 0x706A, 0x706B,
                            0x706C, 0x706D, 0x306E, 0x7069, 0x7074, 0x7070 };
GMSG_OPCODES(s_aOp1_11) = { 0x7021, 0x7070 };
GMSG_OPCODES(s_aOp1_14) = { 0x7021, 0x7023, 0x7024, 0x7070 };
GMSG_OPCODES(s_aOp1_15) = { 0x7021, 0x7023, 0x7024, 0x7070, 0x70CB };
GMSG_OPCODES(s_aOp1_16) = { 0x7021, 0x7023, 0x7024, 0x7070, 0x7074, 0x704F };
GMSG_OPCODES(s_aOp1_17) = { 0x7021, 0x7023, 0x7024, 0x704F, 0x70CB };
GMSG_OPCODES(s_aOp2_1) = { 0x7060, 0x7046, 0x7059, 0x704F, 0x7150, 0x7151, 0x7155, 0x7157 };
GMSG_OPCODES(s_aOp2_2) = { 0x7021, 0x7023, 0x7024, 0x7070, 0x7046, 0x7045, 0x704C, 0x703E,
                           0x703F, 0x7074, 0x7059, 0x7081, 0x70B1, 0x70B3, 0x7060, 0x7062,
                           0x704F, 0x7150, 0x7151, 0x7155, 0x7157 };
GMSG_OPCODES(s_aOp2_6) = { 0x7021, 0x7023, 0x7024, 0x7070, 0x7046, 0x7074, 0x7081, 0x70B1,
                           0x70B3, 0x7060, 0x704F };
GMSG_OPCODES(s_aOp2_5) = { 0x3053, 0x7025, 0x704B, 0x30D4, 0x704F, 0x7202, 0x7203, 0x70EA,
                           0x70D9, 0x7515 };
GMSG_OPCODES(s_aOp2_4) = { 0x7021, 0x7023, 0x7024, 0x7070, 0x7046, 0x7045, 0x704C, 0x703E,
                           0x703F, 0x7074, 0x7059, 0x7081, 0x70B1, 0x70B3, 0x7060, 0x7062,
                           0x704F, 0x70B5, 0x7150, 0x7151, 0x7155, 0x7157 };
GMSG_OPCODES(s_aOp3_0) = { 0x7061, 0x7062, 0x7063 };
GMSG_OPCODES(s_aOp3_1) = { 0x7060, 0x7061, 0x7062, 0x7063 };
GMSG_OPCODES(s_aOp3_2) = { 0x7060 };
GMSG_OPCODES(s_aOp9_1) = { 0x7021, 0x7023, 0x7024, 0x7070 };
GMSG_OPCODES(s_aOp4_2) = { 0x7070, 0x7074 };
GMSG_OPCODES(s_aOp11_1) = { 0x7025, 0x704C, 0x705B, 0x7005, 0x34BF };
GMSG_OPCODES(s_aOp12_4) = { 0x7006, 0x7025, 0x704C };
GMSG_OPCODES(s_aOp13_1) = { 0x7010 };
GMSG_OPCODES(s_aOp15_1) = { 0x7155, 0x7025, 0x706A, 0x706B, 0x706C, 0x706D, 0x306E, 0x7069 };
GMSG_OPCODES(s_aOp15_2) = { 0x7150, 0x7151, 0x34A7, 0x7025, 0x706A, 0x706B, 0x706C, 0x706D,
                            0x306E, 0x7069, 0x716A };
#undef GMSG_OPCODES

#define GMSG_RULE(entry, mode, index, ops)  { entry, mode, index, ops, (int)_countof(ops) }
#define GMSG_RULE_EMPTY(entry, mode, index) { entry, mode, index, NULL, 0 }

const GMSG_FILTER_RULE_DEF s_aRules[] =
{
    // entry 0: 4 values
    GMSG_RULE_EMPTY(0, 0, 0),
    GMSG_RULE_EMPTY(0, 1, 1),
    GMSG_RULE(0, 0, 2, s_aOp0_2),
    GMSG_RULE_EMPTY(0, 0, 3),
    // entry 1: 21 values
    GMSG_RULE_EMPTY(1, 1, 0),
    GMSG_RULE(1, 1, 1, s_aOp1_1),
    GMSG_RULE_EMPTY(1, 1, 2),
    GMSG_RULE_EMPTY(1, 1, 3),
    GMSG_RULE(1, 1, 4, s_aOp1_4),
    GMSG_RULE(1, 1, 8, s_aOp1_8),
    GMSG_RULE(1, 0, 9, s_aOp1_9),
    GMSG_RULE(1, 0, 10, s_aOp1_10),
    GMSG_RULE(1, 1, 11, s_aOp1_11),
    GMSG_RULE_EMPTY(1, 1, 12),
    GMSG_RULE_EMPTY(1, 0, 13),
    GMSG_RULE(1, 1, 14, s_aOp1_14),
    GMSG_RULE(1, 1, 15, s_aOp1_15),
    GMSG_RULE(1, 0, 19, s_aOp1_10),
    GMSG_RULE(1, 1, 16, s_aOp1_16),
    GMSG_RULE(1, 1, 17, s_aOp1_17),
    GMSG_RULE(1, 1, 18, s_aOp1_4),
    // entry 2: 10 values
    GMSG_RULE_EMPTY(2, 1, 0),
    GMSG_RULE(2, 1, 1, s_aOp2_1),
    GMSG_RULE(2, 1, 2, s_aOp2_2),
    GMSG_RULE(2, 1, 6, s_aOp2_6),
    GMSG_RULE(2, 0, 5, s_aOp2_5),
    GMSG_RULE(2, 1, 4, s_aOp2_4),
    GMSG_RULE(2, 1, 7, s_aOp2_2),
    GMSG_RULE(2, 1, 9, s_aOp2_2),
    // entry 3: 5 values
    GMSG_RULE(3, 1, 0, s_aOp3_0),
    GMSG_RULE(3, 1, 1, s_aOp3_1),
    GMSG_RULE(3, 1, 2, s_aOp3_2),
    // entry 9: 2 values
    GMSG_RULE(9, 1, 1, s_aOp9_1),
    // entry 4: 8 values
    GMSG_RULE(4, 1, 2, s_aOp4_2),
    // entry 11: 4 values
    GMSG_RULE(11, 0, 1, s_aOp11_1),
    // entry 12: 7 values
    GMSG_RULE(12, 0, 4, s_aOp12_4),
    GMSG_RULE_EMPTY(12, 0, 2),
    GMSG_RULE_EMPTY(12, 0, 3),
    GMSG_RULE_EMPTY(12, 0, 5),
    // entry 13: 2 values
    GMSG_RULE(13, 0, 1, s_aOp13_1),
    // entry 15: 3 values
    GMSG_RULE(15, 0, 1, s_aOp15_1),
    GMSG_RULE(15, 0, 2, s_aOp15_2),
};

#undef GMSG_RULE
#undef GMSG_RULE_EMPTY

// The entries in the order sub_427D90 sizes them; the rules of each follow in s_aRules.
const GMSG_FILTER_SIZE_DEF s_aSizes[] =
{
    { 0, 4, 0, 4 },
    { 1, 21, 4, 17 },
    { 2, 10, 21, 8 },
    { 3, 5, 29, 3 },
    { 9, 2, 32, 1 },
    { 4, 8, 33, 1 },
    { 11, 4, 34, 1 },
    { 12, 7, 35, 4 },
    { 13, 2, 39, 1 },
    { 15, 3, 40, 2 },
};

static_assert(_countof(s_aRules) == 42, "entries of the original table");

} // namespace

// ---------------------------------------------------------------------------------------------
// CGMsgFilter

// sub_427C60 (the dynamic initializer of 0xCC3FE0): the singleton step, the entries, the table.
CGMsgFilter::CGMsgFilter()
{
    Initialize();
}

// sub_427D20
CGMsgFilter::~CGMsgFilter()
{
}

// sub_427D90
void CGMsgFilter::Initialize()
{
    for (int i = 0; i < ENTRY_COUNT; ++i)
        m_aEntry[i].m_dw00 = 0;
    for (int i = 0; i < (int)_countof(s_aSizes); ++i)
    {
        const GMSG_FILTER_SIZE_DEF& size = s_aSizes[i];
        m_aEntry[size.nEntry].m_vecRules.resize(size.nSize);
        for (int j = 0; j < size.nRules; ++j)
        {
            const GMSG_FILTER_RULE_DEF& def = s_aRules[size.nFirstRule + j];
            CGMsgFilterRule* pRule = new CGMsgFilterRule(def.nMode, def.nIndex);
            for (int k = 0; k < def.nOpcodes; ++k)
                pRule->AddOpcode(def.pOpcodes[k]);
            m_aEntry[def.nEntry].AddRule(pRule);
        }
    }
}

// sub_4296A0: the opcode is read before each value.
BOOL CGMsgFilter::Filter(CMsg* pMsg, CGObjChar* pChar)
{
    WORD wOpcode = pMsg->GetOpcode();
    BOOL bPass = m_aEntry[0].Check(wOpcode, GObj_Cast(pChar)->GetLifeState());
    if (bPass && pChar->GetRestrictState() != 21)
    {
        if ((BYTE)pChar->IsFrozenState() && !m_aEntry[1].Check(pMsg->GetOpcode(), 10))
            bPass = FALSE;
        else if ((BYTE)pChar->IsStatus14State() && !m_aEntry[1].Check(pMsg->GetOpcode(), 9))
            bPass = FALSE;
        else if ((BYTE)pChar->IsStatus6State() && !m_aEntry[1].Check(pMsg->GetOpcode(), 19))
            bPass = FALSE;
    }
    if (bPass)
    {
        wOpcode = pMsg->GetOpcode();
        bPass = m_aEntry[1].Check(wOpcode, GObj_Cast(pChar)->GetMotionState());
    }
    if (bPass)
    {
        if (GObj_Cast(pChar)->IsPC() != 1)
            return TRUE;
        CGObjPC* pPC = (CGObjPC*)pChar;
        const BYTE* pState = pChar->m_pLifeState;
        if (m_aEntry[2].Check(pMsg->GetOpcode(), pState[6])
            && m_aEntry[3].Check(pMsg->GetOpcode(), pChar->m_pLifeState[7]))
        {
            wOpcode = pMsg->GetOpcode();
            if (m_aEntry[4].Check(wOpcode, GObj_Cast(pChar)->GetBodyMode()))
            {
                wOpcode = pMsg->GetOpcode();
                if (m_aEntry[11].Check(wOpcode, GObj_Cast(pPC)->GetTeleportState())
                    && m_aEntry[12].Check(pMsg->GetOpcode(), pChar->m_pLifeState[0x11])
                    && m_aEntry[13].Check(pMsg->GetOpcode(), pChar->m_pLifeState[0x12])
                    && m_aEntry[15].Check(pMsg->GetOpcode(), pChar->m_pLifeState[0x14]))
                    return TRUE;
            }
        }
    }
    pChar->OnCmd(pMsg);
    return FALSE;
}
