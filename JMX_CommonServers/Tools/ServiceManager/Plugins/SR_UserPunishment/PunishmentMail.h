#pragma once

#include <windows.h>
#include <list>
#include <string>

// A mail template of SMC_Punishment.cfg (0x54 bytes, operator new).
struct UP_MAIL_TEMPLATE
{
    std::string strName;        // +0
    std::string strSubject;     // +1C
    std::string strText;        // +38 the contents of the "text" file
};

typedef std::list<std::string>          UPStringList;
typedef std::list<UP_MAIL_TEMPLATE*>    UPMailTemplateList;

// MailSender.dll's export SendMail (cdecl): sender, recipient, blind copies (";" between them),
// subject and text.
typedef void (__cdecl* PFN_SEND_MAIL)(const char* pszOriginator, const char* pszRecipient,
                                      const char* pszBlindCopy, const char* pszSubject,
                                      const char* pszText);

// The mail of the punishment page (0x40 bytes, the page's member +400B8): MailSender.dll and the
// sender, blind copies and templates of SMC_Punishment.cfg in the console's folder:
//
//   Email_Originator "<address>"
//   Email_Recipient_BlindCopy { "<address>" ... }
//   Email_Template { <name> { subject "<subject>" text "<file in the console's folder>" } ... }
//
// The text of a template may hold <!USERID>, <!BLOCK_START_TIME> and <!BLOCK_END_TIME>.
class CPunishmentMail
{
public:
    // 0x10006D10
    CPunishmentMail();
    // 0x10006D90
    ~CPunishmentMail();

    // 0x10006FB0: loads MailSender.dll and reads SMC_Punishment.cfg; on a parsing error the
    // templates read so far are dropped and the library is freed.
    void Load(HWND hOwner);
    // 0x10006E30: frees the templates and MailSender.dll (the blind copies stay).
    void Release();
    // 0x10007930: empties the blind copies.
    void ClearBlindCopies();
    // 0x10007690: the template's text with the fields replaced (in a 50 KB buffer), to the
    // recipient with the sender and the blind copies of the file.
    void Send(UP_MAIL_TEMPLATE* pTemplate, const char* pszUserID, const char* pszBlockStart,
              const char* pszRecipient, const char* pszBlockEnd);

    // 0x100075C0: replaces every pszFind in the text (in place, the text must have room).
    static void ReplaceAll(char* pszText, const char* pszFind, const char* pszReplace);

public:
    UPStringList        m_listBlindCopy;    // +0
    UPMailTemplateList  m_listTemplate;     // +C
    std::string         m_strOriginator;    // +18
    HWND                m_hOwner;           // +34  never read
    HMODULE             m_hMailSender;      // +38
    PFN_SEND_MAIL       m_pfnSendMail;      // +3C
};
