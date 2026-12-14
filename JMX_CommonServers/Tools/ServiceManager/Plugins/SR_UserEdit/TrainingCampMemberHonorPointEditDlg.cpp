#include "TrainingCampMemberHonorPointEditDlg.h"

#include "DialogControls.h"
#include "resource.h"

using namespace ServerFramework;

enum
{
    IDD_HONOR_POINT_EDIT = 121,
    IDC_MEMBER_NAME = IDC_1099,
    IDC_NEW_HONOR_POINT = IDC_1100,
    IDC_HONOR_POINT = IDC_1101,
    HONOR_POINT_MAX = 2000000000
};

// 0x1002CCD0
CTrainingCampMemberHonorPointEditDlg::CTrainingCampMemberHonorPointEditDlg()
    : m_honorPoint(0), m_newHonorPoint(0)
{
    m_dwParam = IDD_HONOR_POINT_EDIT;
}

// 0x1002CDB0
CTrainingCampMemberHonorPointEditDlg::~CTrainingCampMemberHonorPointEditDlg()
{
}

// 0x1002CB90: el campo de los puntos nuevos empieza con los actuales.
LRESULT CTrainingCampMemberHonorPointEditDlg::OnInitDialog(WPARAM wParam, LPARAM lParam)
{
    CWin32Dialog::OnInitDialog(wParam, lParam);
    SetItemText(IDC_MEMBER_NAME, m_memberName.c_str());
    SetItemInt(IDC_HONOR_POINT, m_honorPoint, true);
    SetItemInt(IDC_NEW_HONOR_POINT, m_honorPoint, true);
    return 0;
}

// 0x1002CC00
LRESULT CTrainingCampMemberHonorPointEditDlg::OnOK(WPARAM wParam, LPARAM lParam)
{
    if (!ReadUserEditNumber(GetItemText(IDC_NEW_HONOR_POINT), m_newHonorPoint)
        || m_newHonorPoint > static_cast<DWORD>(HONOR_POINT_MAX))
    {
        MessageBoxA(NULL, "Invalid Honor Point Value! 0 ~ 2000000000", "HonorPoint Check!",
                    MB_ICONWARNING);
        return 0;
    }
    return CWin32Dialog::OnOK(wParam, lParam);
}

// 0x1002CD80
DWORD CTrainingCampMemberHonorPointEditDlg::GetNewHonorPoint() const
{
    return m_newHonorPoint;
}
