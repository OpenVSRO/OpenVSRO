#pragma once

#include <winsock2.h>
#include <windows.h>

#include "QTUTORIAL2_CH_7.h"    // CQTutorial2Step7

class IGObj;

// QTUTORIAL2_EU_7_2.h: the quest QTUTORIAL2_EU_7, the European tutorial end (C137): the slots
// 22 and 70 of CQTutorial2Step7 (folded with QTUTORIAL2_CH_7), its own configuration (three
// NPCs NPC_EU_ADVICE / 2 / 3, the dialog mission at NPC_EU_ADVICE3 with the EU_1 texts, reward
// 0 exp) and the start test of CQTUTORIAL2_EU_1 with the third NPC as quest giver.
class CQTUTORIAL2_EU_7 : public CQTutorial2Step7
{
public:
    explicit CQTUTORIAL2_EU_7(const char* pszCodeName)
        : CQTutorial2Step7(pszCodeName)
    {
    }

    // 55 (vf55 0x888390): the configuration.
    virtual int SetupConfig();                                              // 55
    // 71 (vf71 0x888640): CBasicQuest::CanStartTutorial2 with the three NPCs.
    virtual int CanStart(IGObj* pPlayer, IGObj* pNPC, int bTimerFree);     // 71
};

// The global object (0xD2DAE0; dynamic initializer sub_888320, template Q001).
extern CQTUTORIAL2_EU_7 g_QTUTORIAL2_EU_7;
