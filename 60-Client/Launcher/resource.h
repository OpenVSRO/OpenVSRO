#pragma once

// Resource IDs the launcher's code uses. The resources themselves (dialog templates, bitmaps)
// are in the original exe and are not part of the sources.

// Icon
#define IDR_MAINFRAME                   128     // the launcher's icon (CBSClientDlg)

// Dialogs
#define IDD_SILKROAD_DIALOG             102     // CBSClientDlg (modeless main window)
#define IDD_AGREEMENT                   197     // CAgreement
#define IDD_CONFIG_WINDOW               156     // CConfigWindow (panel of CBSClientDlg)
#define IDD_ARTICLE_WINDOW              172     // CArticleWindow (panel of CBSClientDlg)
#define IDD_DOWNLOAD_WINDOW             176     // CDownloadWindow
#define IDD_SELECT_HOMEPAGE             198     // CDlgSelectHomePage
#define IDD_DIVISION_WINDOW             194     // CDivisionWindow (division list)

// CAgreement controls
#define IDC_AGREEMENT_TEXT              1024    // the text of config\agreement.txt (DDX_Text)
#define IDC_AGREE                       1027    // must be checked for the launcher to start
#define IDC_DISAGREE                    1028

// CBSClientDlg controls (image buttons) and commands
#define IDC_BTN_START                   1000    // starts sro_client.exe
#define IDC_BTN_HOMEPAGE                1001
#define IDC_BTN_EXIT                    1002
#define IDC_BTN_MOVIE                   1003
#define IDC_BTN_DIVISION                1004    // command only: shows the division window
#define IDC_BTN_OPTION                  1006
#define IDC_BTN_GUIDE                   1012

// CConfigWindow controls
#define IDC_CONFIG_OK                   1009

// CDlgSelectHomePage controls
#define IDC_HOMEPAGE_CHANNEL_1          1024    // link 1 of launcher\reflinkurl.txt
#define IDC_HOMEPAGE_CHANNEL_2          1025    // link 7

// CArticleWindow controls
#define IDC_ARTICLE_SCROLLBAR           1005    // CImgScrollBar created by the code

// CDivisionWindow controls
#define IDC_DIVISION_SCROLLBAR          1018    // CImgScrollBar created by the code (hidden)
