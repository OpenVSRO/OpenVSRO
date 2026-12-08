#pragma once

// Configuration the launcher reads from Media.pk2 at start-up (CBSClientApp::InitInstance).
// Declared here for the application; defined by the configuration code (type.txt 0x444de0,
// launcher\refresources.txt 0x446cb0, launcher\reflinkurl.txt 0x4470f0).

#include "BSLib/PoolStl.h"

class IFileManager;

// Service of the client: the Country value of type.txt ("Korea", "Chinese", "Taiwan", "Japan",
// "Global", "Vietnam").
enum LAUNCHER_SERVICE
{
    SERVICE_KOREA       = 0,
    SERVICE_CHINESE     = 1,
    SERVICE_TAIWAN      = 2,    // shows CAgreement before the launcher starts
    SERVICE_JAPAN       = 3,
    SERVICE_GLOBAL      = 4,
    SERVICE_VIETNAM     = 5,
};

// 0x4b8f90
extern int g_nServiceType;

// 0x444de0: reads type.txt from pMedia (lines Key = "Value") and sets g_nLanguage (Language),
// g_strServiceName (GameType) and g_nServiceType (Country). FALSE when type.txt does not open.
BOOL LoadServiceType(IFileManager* pMedia);
// 0x446cb0: reads launcher\refresources.txt from pMedia.
bool LoadRefResources(IFileManager* pMedia);
// 0x4470f0: reads launcher\reflinkurl.txt from pMedia.
bool LoadRefLinkUrl(IFileManager* pMedia);

// 0x4b8f8c: language column of the text tables, from type.txt ("Korean" 0, "Chinese" 1,
// "Taiwan" 2, "Japan" 3, "English" 4, "Vietnam" 5). CBSClientDlg hands it to
// CTextStringManager::Load.
extern int g_nLanguage;

// 0x4b43c8: name of the client installation: "Silkroad" (static initialiser 0x490c50), or
// "Silkroad_TestIn" / "Silkroad_TestExt" from type.txt. The launcher's registry key is
// HKEY_LOCAL_MACHINE\SOFTWARE\Joymax\<name> (GetJoymaxRegistryKey).
extern LString g_strServiceName;

// Position and size of a launcher element (launcher\refresources.txt).
struct REF_RECT
{
    int nX;
    int nY;
    int nWidth;
    int nHeight;
};

C_ASSERT(sizeof(REF_RECT) == 16);

// 0x446600: element nID of launcher\refresources.txt (map 0x4b8f94).
REF_RECT GetRefRect(int nID);
// 0x446680: URL nIndex of launcher\reflinkurl.txt (map 0x4b8fa0); empty when there is none.
LString GetRefLinkUrl(int nIndex);
