#pragma once

#include "Tools/ServiceManager/Plugins/Common/TabWindow2010.h"
#include "CharPositionWindow.h"
#include "CharNameChangeWindow.h"
#include "CharAttrWindow.h"
#include "CharPKWindow.h"
#include "CharItemWindow.h"
#include "CharTimedJobWindow.h"
#include "CharTrijobWindow.h"
#include "TrijobNickWindow.h"
#include "GuildWindow.h"
#include "GuildItemWindow.h"
#include "GuildMemberNickWindow.h"
#include "TrainingCampWindow.h"
#include "TrainingCampMemberWindow.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

class __single_inheritance CMainWindow;

// Manejador de un mensaje del gestor por opcode (tabla de CMainWindow, +112). Recibe el CMsg o,
// para un mensaje masivo, NULL y el CMassiveMsg.
typedef void (CMainWindow::*PFN_USEREDIT_MSG_HANDLER)(CMsg* message,
                                                       ServerFramework::CMassiveMsg* massive);

class CMainWindow : public ServerFramework::CWindowBase
{
public:
    CMainWindow();
    virtual ~CMainWindow();

    bool Create(HINSTANCE instance, HWND parent);
    void Destroy();
    bool OnMsg(CMsg* message, ServerFramework::CMassiveMsg* massive);

private:
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnEraseBackground(WPARAM, LPARAM);
    void OnAccountReply(CMsg* message, ServerFramework::CMassiveMsg* massive);
    void OnRelayAck(CMsg* message, ServerFramework::CMassiveMsg* massive);
    void OnEditReply(CMsg* message, ServerFramework::CMassiveMsg* massive);

    // Como en el original: sitio para los opcodes 0..0xFFFE (OnMsg no comprueba el 0xFFFF).
    PFN_USEREDIT_MSG_HANDLER m_msgHandlers[0xFFFF]; // +112
    CTabWindow m_tabs;                              // +262252
    CCharPositionWindow m_charPosition;
    CCharNameChangeWindow m_charNameChange;
    CCharAttrWindow m_charAttr;
    CCharPKWindow m_charPK;
    CCharItemWindow m_charItem;
    CGuildWindow m_guild;
    CCharTimedJobWindow m_charTimedJob;
    CCharTrijobWindow m_charTrijob;
    CTrijobNickWindow m_trijobNick;
    CGuildItemWindow m_guildItem;
    CGuildMemberNickWindow m_guildMemberNick;
    CTrainingCampWindow m_trainingCamp;
    CTrainingCampMemberWindow m_trainingCampMember;
};
