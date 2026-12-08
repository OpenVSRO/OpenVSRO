#pragma once

#include <winsock2.h>
#include <windows.h>

#include "QTutorial2Step4.h"

class IGObj;

// QTUTORIAL2_EU_4.h: the quest QTUTORIAL2_EU_4, a CBasicQuest with the overrides 22, 55, 66 and 67 (no
// members of its own). The European tutorial step 4: 20 MOB_EU_MOVOI_CLON for NPC_EU_ADVICE3 (kill mission), reward 800 exp, 20 HP / MP potions and the
// shoulder piece of the gender and armour type; the paid talk leads to QTUTORIAL2_EU_5.
//
// C134: the slots are the template CQTutorial2Step4 (QTutorial2Step4.h), shared with the other
// step 4 quest. The addresses of this class: 22 vf22 0x8871D0, 55 0x886C10, 66 sub_87F2C0 (folded),
// 67 0x886F00 (QTutorial2::GiveReward); GiveShoulder sub_887110.
class CQTUTORIAL2_EU_4 : public CQTutorial2Step4<CQTUTORIAL2_EU_4>
{
public:
    explicit CQTUTORIAL2_EU_4(const char* pszCodeName)
        : CQTutorial2Step4<CQTUTORIAL2_EU_4>(pszCodeName)
    {
    }

    // sub_887110 (player in esi, result in edi; template Q035): the shoulder piece
    // ITEM_EU_<M|W>_<CLOTHES|LIGHT|HEAVY>_01_SA_B of the gender and armour type. TRUE when the
    // WORD result is 1.
    static BOOL GiveShoulder(DWORD* pdwResult, IGObj* pPlayer);

    // The texts of the quest (QTUTORIAL2_EU_4.cpp).
    static const sQTutorial2Step4Text s_Text;
};

// The global object (0xD2CFF0; dynamic initializer sub_886BA0, template Q001).
extern CQTUTORIAL2_EU_4 g_QTUTORIAL2_EU_4;
