#include "TrainingCampWindow.h"

#include <commctrl.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "DialogControls.h"
#include "SR_UserEdit.h"
#include "resource.h"

using ServerFramework::CMassiveMsg;

enum
{
    OP_RELAY_TO_BODY = 0x7203,
    OP_EDIT_CHARACTER = 0x4007,
    EDIT_TRAINING_CAMP = 15,
    EDIT_TRAINING_CAMP_DELETE = 16,
    IDC_SHARDS = IDC_1000,
    IDC_QUERY = IDC_1002,
    IDC_CLEAR = IDC_1003,
    IDC_UPDATE = IDC_1004,
    IDC_DELETE = IDC_1005,
    IDC_CHAR_NAME = IDC_1023,
    IDC_CAMP_ID = IDC_1100,
    IDC_RANK = IDC_1093,
    IDC_GRADUATE_COUNT = IDC_1094,
    IDC_EVALUATION_POINT = IDC_1095,
    IDC_NEW_RANK = IDC_1096,
    IDC_NEW_GRADUATE_COUNT = IDC_1097,
    IDC_NEW_EVALUATION_POINT = IDC_1098,
    // No existe en la plantilla de esta página (EnableItem no hace nada).
    IDC_ABSENT_1079 = IDC_1079,
    CHARACTER_NAME_MAX = 32
};

#pragma pack(push, 1)
// Fila de la respuesta de consulta (selector 15 de CCharDataSelector: 13 bytes).
struct TrainingCampRow
{
    DWORD campId;
    BYTE rank;
    DWORD graduateCount;
    DWORD evaluationPoint;
};
#pragma pack(pop)
C_ASSERT(sizeof(TrainingCampRow) == 13);

// 0x1002F990
CTrainingCampWindow::CTrainingCampWindow()
{
}

// 0x1002FA20
CTrainingCampWindow::~CTrainingCampWindow()
{
}

// 0x1002FAB0
bool CTrainingCampWindow::Create(HINSTANCE instance, HWND parent)
{
    if (!CWin32Dialog::Create(instance, IDD_TRAINING_CAMP_WINDOW, parent))
        return false;
    InsertMsgHandler(WM_SIZE, &CTrainingCampWindow::OnSize);
    InsertCommandHandler(IDC_QUERY, &CTrainingCampWindow::OnQuery);
    InsertCommandHandler(IDC_UPDATE, &CTrainingCampWindow::OnUpdate);
    InsertCommandHandler(IDC_DELETE, &CTrainingCampWindow::OnDelete);
    InsertCommandHandler(IDC_CLEAR, &CTrainingCampWindow::OnClear);
    m_shards = GetItem(IDC_SHARDS);
    FillUserEditShards(m_shards, 0);
    return true;
}

// 0x1002FBA0
void CTrainingCampWindow::Destroy()
{
    m_shard = 0;
    m_character.clear();
}

// 0x1002FBC0
void CTrainingCampWindow::ResetControls()
{
    EnableItem(IDC_SHARDS, true);
    EnableItem(IDC_CHAR_NAME, true);
    EnableItem(IDC_QUERY, true);
    SetFocus(GetItem(IDC_CHAR_NAME));
}

// 0x1002FC10
void CTrainingCampWindow::OnQueryReply(CMassiveMsg& message)
{
    BYTE hasRow = 0;
    message >> hasRow;
    if (!hasRow)
    {
        // El texto nombra el campo de entrenamiento (el original habla de un gremio).
        SMLog(SM_LOG_FATAL, "Failed To Get TrainingCamp Information.");
        return;
    }
    TrainingCampRow camp;
    BYTE end = 0;
    message >> camp >> end;
    SetItemInt(IDC_CAMP_ID, camp.campId, true);
    SetItemInt(IDC_RANK, camp.rank, true);
    SetItemInt(IDC_GRADUATE_COUNT, camp.graduateCount, true);
    SetItemInt(IDC_EVALUATION_POINT, camp.evaluationPoint, true);
    SetItemInt(IDC_NEW_RANK, camp.rank, true);
    SetItemInt(IDC_NEW_GRADUATE_COUNT, camp.graduateCount, true);
    SetItemInt(IDC_NEW_EVALUATION_POINT, camp.evaluationPoint, true);
    EnableItem(IDC_NEW_RANK, true);
    EnableItem(IDC_NEW_EVALUATION_POINT, true);
    EnableItem(IDC_NEW_GRADUATE_COUNT, true);
    EnableItem(IDC_UPDATE, true);
    EnableItem(IDC_DELETE, true);
    EnableItem(IDC_ABSENT_1079, true);
    SetFocus(GetItem(IDC_NEW_RANK));
}

// 0x1002FD60
LRESULT CTrainingCampWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x1002FD70
LRESULT CTrainingCampWindow::OnQuery(WPARAM, LPARAM)
{
    m_shard = static_cast<WORD>(ComboBox_GetCurSelData(m_shards));
    m_character = GetItemText(IDC_CHAR_NAME);
    if (m_character.empty() || !m_shard)
    {
        SMLog(SM_LOG_WARNING, "please type char name or select shard");
        return 0;
    }
    if (m_character.size() > CHARACTER_NAME_MAX)
    {
        SMLog(SM_LOG_WARNING, "character name is under %d bytes", CHARACTER_NAME_MAX);
        return 0;
    }
    // Un shard desconocido se rechaza (el binario usa el NULL).
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    if (!shard)
    {
        SMLog(SM_LOG_WARNING, "please select shard");
        return 0;
    }
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(0) << BYTE(EDIT_TRAINING_CAMP) << m_character;
    g_pSMNet->SendMsg(message);
    EnableItem(IDC_SHARDS, false);
    EnableItem(IDC_CHAR_NAME, false);
    EnableItem(IDC_QUERY, false);
    EnableItem(IDC_NEW_RANK, false);
    EnableItem(IDC_NEW_GRADUATE_COUNT, false);
    EnableItem(IDC_NEW_EVALUATION_POINT, false);
    return 0;
}

// 0x1002FF60
LRESULT CTrainingCampWindow::OnDelete(WPARAM, LPARAM)
{
    if (!ConfirmEdit())
        return 0;
    int campId = 0;
    if (!ReadUserEditNumber(GetItemText(IDC_CAMP_ID), campId))
    {
        MessageBoxA(NULL, "Invalid Values!!", "Training Camp Deletion Warning", MB_ICONWARNING);
        return 0;
    }
    // Un shard desconocido se rechaza (el binario usa el NULL).
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    if (!shard)
    {
        SMLog(SM_LOG_WARNING, "please select shard");
        return 0;
    }
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(1) << BYTE(EDIT_TRAINING_CAMP_DELETE) << campId;
    g_pSMNet->SendMsg(message);
    return 0;
}

// 0x100300C0
LRESULT CTrainingCampWindow::OnUpdate(WPARAM, LPARAM)
{
    if (!ConfirmEdit())
        return 0;
    int campId = 0;
    BYTE rank = 0;
    int graduateCount = 0;
    DWORD evaluationPoint = 0;
    if (ReadUserEditNumber(GetItemText(IDC_CAMP_ID), campId) &&
        ReadUserEditNumber(GetItemText(IDC_NEW_RANK), rank))
    {
        if (static_cast<BYTE>(rank - 1) > 4)
        {
            SMLog(SM_LOG_WARNING, "Invalid Rank Range! [1~5]");
            return 0;
        }
        if (ReadUserEditNumber(GetItemText(IDC_NEW_GRADUATE_COUNT), graduateCount) &&
            ReadUserEditNumber(GetItemText(IDC_NEW_EVALUATION_POINT), evaluationPoint))
        {
            // Un shard desconocido se rechaza (el binario usa el NULL).
            const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
            if (!shard)
            {
                SMLog(SM_LOG_WARNING, "please select shard");
                return 0;
            }
            CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
            *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
                     << BYTE(1) << BYTE(EDIT_TRAINING_CAMP)
                     << campId << rank << graduateCount << evaluationPoint;
            g_pSMNet->SendMsg(message);
            return 0;
        }
    }
    MessageBoxA(NULL, "Invalid Values!!", "Training Camp Update Warning", MB_ICONWARNING);
    return 0;
}

// 0x10030370
void CTrainingCampWindow::OnDeleteReply(CMassiveMsg& message)
{
    BYTE executed = 0;
    message >> executed;
    if (!executed)
    {
        SMLog(SM_LOG_FATAL, "Failed To Execute Query");
        return;
    }
    LONG status = 0;
    BYTE end = 0;
    message >> status >> end;
    if (status == 1)
    {
        // El borrado se anuncia como borrado (el original, como actualización).
        SMLog(SM_LOG_NOTIFY, "Succeeded To Delete TrainingCamp");
        EnableItem(IDC_NEW_RANK, false);
        EnableItem(IDC_NEW_GRADUATE_COUNT, false);
        EnableItem(IDC_NEW_EVALUATION_POINT, false);
        OnClear(0, 0);
        ResetControls();
        return;
    }
    std::string error;
    switch (status)
    {
    case -1000: error = "Cannot Find TrainingCamp"; break;
    case -2000: error = "Cannot Find TrainingCamp Member"; break;
    case -5000: error = "Cannot Find Character"; break;
    case -2005:
    case -2:
    case -1: error = "DB Update Failed"; break;
    default: error = "Unknown Error!"; break;
    }
    SMLog(SM_LOG_FATAL, "Failed To Delete TrainingCamp: %s", error.c_str());
}

// 0x10030540
void CTrainingCampWindow::OnUpdateReply(CMassiveMsg& message)
{
    BYTE executed = 0;
    message >> executed;
    if (!executed)
    {
        SMLog(SM_LOG_FATAL, "Failed To Execute Query");
        return;
    }
    LONG status = 0;
    BYTE end = 0;
    message >> status >> end;
    if (status != 1)
    {
        std::string error;
        if (status == -1)
            error = "DB Update Failed";
        else
            error = "Unknown Error!";
        SMLog(SM_LOG_FATAL, "Failed To Update TrainingCamp: %s", error.c_str());
        return;
    }
    SMLog(SM_LOG_NOTIFY, "Succeeded To Update TrainingCamp");
    EnableItem(IDC_NEW_RANK, false);
    EnableItem(IDC_NEW_GRADUATE_COUNT, false);
    EnableItem(IDC_NEW_EVALUATION_POINT, false);
    SetItemText(IDC_RANK, GetItemText(IDC_NEW_RANK).c_str());
    SetItemText(IDC_GRADUATE_COUNT, GetItemText(IDC_NEW_GRADUATE_COUNT).c_str());
    SetItemText(IDC_EVALUATION_POINT, GetItemText(IDC_NEW_EVALUATION_POINT).c_str());
    ResetControls();
}

// 0x100307D0
LRESULT CTrainingCampWindow::OnClear(WPARAM, LPARAM)
{
    EnableItem(IDC_UPDATE, false);
    EnableItem(IDC_DELETE, false);
    EnableItem(IDC_NEW_RANK, false);
    EnableItem(IDC_NEW_GRADUATE_COUNT, false);
    EnableItem(IDC_NEW_EVALUATION_POINT, false);
    EnableItem(IDC_QUERY, true);
    EnableItem(IDC_CHAR_NAME, true);
    EnableItem(IDC_SHARDS, true);
    SetItemText(IDC_CAMP_ID, "");
    SetItemText(IDC_NEW_RANK, "");
    SetItemText(IDC_NEW_GRADUATE_COUNT, "");
    SetItemText(IDC_NEW_EVALUATION_POINT, "");
    SetItemText(IDC_RANK, "");
    SetItemText(IDC_GRADUATE_COUNT, "");
    SetItemText(IDC_EVALUATION_POINT, "");
    return 0;
}

// 0x100308E0
bool CTrainingCampWindow::ConfirmEdit()
{
    return MessageBoxA(NULL, "Don't Edit Training Camp Information In Service Time. Proceed ?",
                       "Training Camp Edit Warning", MB_YESNO | MB_ICONWARNING) == IDYES;
}
