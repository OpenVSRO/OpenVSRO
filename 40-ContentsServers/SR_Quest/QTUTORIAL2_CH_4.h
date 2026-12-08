#pragma once

#include <winsock2.h>
#include <windows.h>

#include "QTutorial2Step4.h"

class IGObj;

// QTUTORIAL2_CH_4.h: the quest QTUTORIAL2_CH_4, a CBasicQuest with the overrides 22, 55, 66 and 67 (no
// members of its own). The Chinese tutorial step 4: 20 MOB_CH_MANGNYANG for NPC_CH_SOLDIER_SO1 (kill mission), reward 800 exp, 20 HP / MP potions and the
// shoulder piece of the gender and armour type; the paid talk leads to QTUTORIAL2_CH_5.
//
// C134: the slots are the template CQTutorial2Step4 (QTutorial2Step4.h), shared with the other
// step 4 quest. The addresses of this class: 22 vf22 0x880EC0, 55 0x880900, 66 sub_87F2C0 (folded),
// 67 0x880BF0 (QTutorial2::GiveReward); GiveShoulder sub_880E00.
class CQTUTORIAL2_CH_4 : public CQTutorial2Step4<CQTUTORIAL2_CH_4>
{
public:
    explicit CQTUTORIAL2_CH_4(const char* pszCodeName)
        : CQTutorial2Step4<CQTUTORIAL2_CH_4>(pszCodeName)
    {
    }

    // sub_880E00 (player in esi, result in edi; template Q035): the shoulder piece
    // ITEM_CH_<M|W>_<CLOTHES|LIGHT|HEAVY>_01_SA_B of the gender and armour type. TRUE when the
    // WORD result is 1.
    static BOOL GiveShoulder(DWORD* pdwResult, IGObj* pPlayer);

    // The texts of the quest (QTUTORIAL2_CH_4.cpp).
    static const sQTutorial2Step4Text s_Text;
};

// The global object (0xD2AF20; dynamic initializer sub_880890, template Q001).
extern CQTUTORIAL2_CH_4 g_QTUTORIAL2_CH_4;
