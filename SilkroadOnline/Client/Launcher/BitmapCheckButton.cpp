#include "Launcher/StdAfx.h"

#include "Launcher/BitmapCheckButton.h"

#include "Launcher/ImageResource.h"

CBitmapCheckButton::CBitmapCheckButton()
{
    m_bLoaded = 0;
    m_bChecked = 0;
    m_dwD0 = 0;
    m_nHeight = 0;
    m_nHalfWidth = 0;
}

BEGIN_MESSAGE_MAP(CBitmapCheckButton, CButton)
    ON_CONTROL_REFLECT(BN_CLICKED, &CBitmapCheckButton::OnBnClicked)
END_MESSAGE_MAP()

void CBitmapCheckButton::DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct)
{
    CDC* pDC = CDC::FromHandle(lpDrawItemStruct->hDC);
    if (m_bLoaded == 0)
    {
        LoadStateImage();
        return;
    }
    if (m_bLoaded != 1)
    {
        // Without the image: a plain radio button.
        DrawFrameControl(pDC->m_hDC, &lpDrawItemStruct->rcItem, DFC_BUTTON,
                         DFCS_BUTTONRADIO | (m_bChecked == 1 ? DFCS_CHECKED : 0));
        return;
    }
    int nSrcX = m_bChecked == 1 ? m_nHalfWidth : 0;
    StretchBlt(pDC->m_hDC, 0, 0, m_rcClient.right, m_rcClient.bottom, m_dcMem.GetSafeHdc(),
               nSrcX, 0, m_nHalfWidth, m_nHeight, SRCCOPY);
}

// A missing image sets m_bLoaded to 2: the load is not tried again.
BOOL CBitmapCheckButton::LoadStateImage()
{
    m_bLoaded = (BYTE)GetImageBitmap(m_pszImage, &m_bmpSize);
    if (m_bLoaded != 1)
    {
        m_bLoaded = 2;
        return ::InvalidateRect(m_hWnd, NULL, TRUE);
    }
    GetObjectA(m_bmpSize.m_hObject, sizeof(BITMAP), &m_bm);
    m_nHalfWidth = m_bm.bmWidth / 2;
    m_nHeight = m_bm.bmHeight;
    ::GetClientRect(m_hWnd, &m_rcClient);

    CDC* pDC = CDC::FromHandle(::GetDC(m_hWnd));
    m_dcMem.Attach(CreateCompatibleDC(pDC->GetSafeHdc()));
    m_bmpMem.Attach(CreateCompatibleBitmap(pDC->m_hDC, 2 * m_rcClient.right,
                                           m_rcClient.bottom));
    m_pOldBitmapMem = m_dcMem.SelectObject(&m_bmpMem);
    m_dcMem.SetBkMode(TRANSPARENT);
    m_dcMem.SetTextColor(RGB(0, 0, 0));

    m_dcImage.Attach(CreateCompatibleDC(pDC->m_hDC));
    GetImageBitmap(m_pszImage, &m_bmpImage);
    m_pOldBitmapImage = m_dcImage.SelectObject(&m_bmpImage);

    PatBlt(m_dcMem.m_hDC, 0, 0, 2 * m_rcClient.right, m_rcClient.bottom, WHITENESS);
    BitBlt(m_dcMem.m_hDC, 0, 0, 2 * m_rcClient.right, m_rcClient.bottom,
           m_dcImage.GetSafeHdc(), 0, 0, SRCCOPY);
    ::ReleaseDC(m_hWnd, pDC->m_hDC);
    return ::InvalidateRect(m_hWnd, NULL, TRUE);
}

void CBitmapCheckButton::UncheckGroup()
{
    for (CheckButtonGroup::iterator it = m_vecGroup.begin(); it != m_vecGroup.end(); ++it)
    {
        (*it)->SetChecked(0);
        ::InvalidateRect((*it)->m_hWnd, NULL, TRUE);
    }
}

void CBitmapCheckButton::Check()
{
    m_bChecked = 1;
    UncheckGroup();
}

void CBitmapCheckButton::AddToGroup(CBitmapCheckButton* pButton)
{
    m_vecGroup.push_back(pButton);
}

void CBitmapCheckButton::OnBnClicked()
{
    m_bChecked = 1;
    UncheckGroup();
    ::InvalidateRect(m_hWnd, NULL, TRUE);
}
