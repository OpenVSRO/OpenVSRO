#pragma once

#include <windows.h>
#include <string>
#include <vector>

// Units of a punishment template's duration.
enum
{
    UP_DURATION_MINUTE  = 1,    // "MM"
    UP_DURATION_HOUR    = 2,    // "HH"
    UP_DURATION_DAY     = 3,    // "DD"
    UP_DURATION_MONTH   = 4,    // "MO"
    UP_DURATION_YEAR    = 5,    // "YY"
};

// A punishment template, a CSV line "name, type, count, unit, guide" (0x5C bytes, operator new;
// the item data of the punishment page's hidden template combo box).
struct UP_PUNISH_TEMPLATE
{
    UP_PUNISH_TEMPLATE();
    ~UP_PUNISH_TEMPLATE();

    std::string strName;        // +0
    std::string strType;        // +1C  "login1", "login2", "trade" or "chat"
    DWORD       dwCount;        // +38
    DWORD       dwUnit;         // +3C  UP_DURATION_*
    std::string strGuide;       // +40
};

typedef std::vector<UP_PUNISH_TEMPLATE*> UPPunishTemplateVector;

// The punishment templates of a CSV file (0x1C bytes, the punishment page's member +400FC). The
// page constructs and destroys it, but nothing loads the file or fills the combo box: Load
// (0x10001610) and FillComboBox (0x10001A10) are not referenced, and the combo box (1052) is
// hidden and its handle never set.
class CPunishmentTemplateList
{
public:
    // 0x100013B0
    CPunishmentTemplateList();
    // 0x10001420
    ~CPunishmentTemplateList();

    // 0x10001610: the file of the current directory, one template per line (CR LF). True when
    // the file was read.
    BOOL Load(const char* pszFileName);
    // 0x10001A10: a "name ( type, count unit, guide )" item per template (the template is the
    // item data).
    void FillComboBox(HWND hCombo);

private:
    // 0x10001C70: the line at m_dwPos into pszLine; m_dwPos goes past its CR LF.
    BOOL ReadLine(const char* pBuffer, DWORD dwSize, char* pszLine);
    // 0x10001CE0: the comma-separated field at m_dwField of the line (quotes kept together,
    // blanks dropped) into pszField; m_dwField goes past its comma.
    BOOL ReadField(const char* pszLine, DWORD dwLen, char* pszField);

public:
    char*                   m_pBuffer;      // +0  the file
    DWORD                   m_dwPos;        // +4  the next line
    DWORD                   m_dwField;      // +8  the next field of the line
    UPPunishTemplateVector  m_vecTemplate;  // +C
};
