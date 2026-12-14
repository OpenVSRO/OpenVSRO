#include "Launcher/StdAfx.h"

#include "Launcher/Agreement.h"

#include <string.h>

#include "Launcher/BSClientApp.h"
#include "Launcher/DialogUtil.h"
#include "GFXFileManager/GFXFileManager.h"
#include "BSLib/PoolStl.h"

CAgreement::CAgreement(CWnd* pParent)
    : CDialog(CAgreement::IDD, pParent)
    , m_nDisagree(0)
    , m_nAgree(0)
    , m_strText(_T(""))
{
}

void CAgreement::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, IDOK, m_btnOK);
    DDX_Check(pDX, IDC_DISAGREE, m_nDisagree);
    DDX_Check(pDX, IDC_AGREE, m_nAgree);
    DDX_Text(pDX, IDC_AGREEMENT_TEXT, m_strText);
}

BEGIN_MESSAGE_MAP(CAgreement, CDialog)
    ON_BN_CLICKED(IDC_DISAGREE, &CAgreement::OnBnClickedDisagree)
    ON_BN_CLICKED(IDC_AGREE, &CAgreement::OnBnClickedAgree)
END_MESSAGE_MAP()

void CAgreement::OnBnClickedDisagree()
{
    m_nDisagree = 1;
    if (m_nAgree == 1)
        m_nAgree = 0;
    UpdateData(FALSE);
    m_btnOK.EnableWindow(TRUE);
}

void CAgreement::OnBnClickedAgree()
{
    m_nAgree = 1;
    if (m_nDisagree == 1)
        m_nDisagree = 0;
    UpdateData(FALSE);
    m_btnOK.EnableWindow(TRUE);
}

BOOL CAgreement::PreTranslateMessage(MSG* pMsg)
{
    return PreTranslateDialogMessage(this, pMsg);
}

BOOL CAgreement::OnInitDialog()
{
    CDialog::OnInitDialog();
    if (!LoadAgreement())
        return FALSE;
    m_nDisagree = 0;
    m_nAgree = 0;
    UpdateData(FALSE);
    return TRUE;
}

// The text is UTF-16; a leading byte order mark is skipped.
char* CAgreement::ConvertUnicodeText(const BYTE* pData, int nSize, int* pnLength)
{
    int nChars = nSize / 2;
    LPCWSTR pwszText = (LPCWSTR)pData;
    if (nChars > 0 && pwszText[0] == 0xFEFF)
    {
        ++pwszText;
        --nChars;
    }
    *pnLength = 0;
    if (nChars > 0)
        *pnLength = WideCharToMultiByte(CP_ACP, 0, pwszText, nChars, NULL, 0, NULL, NULL);
    char* pszText = (char*)operator new(*pnLength + 1);
    if (*pnLength > 0)
        WideCharToMultiByte(CP_ACP, 0, pwszText, nChars, pszText, *pnLength, NULL, NULL);
    pszText[*pnLength] = 0;
    return pszText;
}

BOOL CAgreement::LoadAgreement()
{
    if (!theApp.LoadMediaPk2())
        return FALSE;

    LString strPath("config\\agreement.txt", 20);
    HANDLE hFile = theApp.m_pMediaPk2->Open(strPath.c_str(), GENERIC_READ, 0);
    if (hFile != INVALID_HANDLE_VALUE)
    {
        DWORD dwSize = theApp.m_pMediaPk2->GetFileSize(hFile, NULL);
        BYTE* pData = (BYTE*)operator new(dwSize);
        DWORD dwRead;
        theApp.m_pMediaPk2->Read(hFile, pData, dwSize, &dwRead);
        theApp.m_pMediaPk2->Close(hFile);

        int nLength = 0;
        char* pszText = ConvertUnicodeText(pData, dwSize, &nLength);
        m_strText = pszText;
        operator delete(pData);
        operator delete(pszText);
    }

    theApp.ReleaseMediaPk2();
    return TRUE;
}
