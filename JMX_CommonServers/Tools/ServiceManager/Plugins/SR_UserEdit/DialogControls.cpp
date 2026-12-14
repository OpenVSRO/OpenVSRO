#include "DialogControls.h"

#include "SR_UserEdit.h"
#include "ServerFramework/GdiUtil.h"

// 0x1004D800 (formatted variant).
void AddUserEditComboItem(HWND combo, const char* name, LPARAM data)
{
    ServerFramework::ComboBox_AddStringFmtWithData(combo, data, "%s", name);
}

// 0x1004D920 (marco del plugin; lo llaman Occupation y 0x10029E50): selecciona el primer
// elemento que empieza por el texto (CB_FINDSTRING).
LRESULT SelectUserEditComboString(HWND combo, const char* text)
{
    LRESULT item = SendMessageA(combo, CB_FINDSTRING, static_cast<WPARAM>(-1),
                                reinterpret_cast<LPARAM>(text));
    if (item != CB_ERR)
        return SendMessageA(combo, CB_SETCURSEL, item, 0);
    return item;
}

// En línea en el Create de cada página (p. ej. 0x10016550): recorre los shards de
// ISMServerArchitecture (ranura 16), añade cada nombre con su ID (0x1004D800) y selecciona
// `selection` (0x1004D8F0).
void FillUserEditShards(HWND combo, int selection)
{
    const CertShardList& shards = *g_pSMArch->GetShardList();
    for (CertShardList::const_iterator it = shards.begin(); it != shards.end(); ++it)
    {
        const CERT_SHARD* shard = *it;
        const char* name = shard->szName;
        // El nombre del shard pasa por "%s" (el binario lo pasa como cadena de formato).
        ServerFramework::ComboBox_AddStringFmtWithData(combo, shard->wID, "%s", name);
    }
    SendMessageA(combo, CB_SETCURSEL, selection, 0);
}

// 0x1004D2B0 (one column).
void AddUserEditColumns(HWND list, const UserEditColumn* columns, size_t count)
{
    for (size_t index = 0; index < count; ++index)
    {
        const UserEditColumn& column = columns[index];
        ServerFramework::ListView_InsertColumnA_2(list, static_cast<int>(index), column.name,
                                                  column.width, column.alignment);
    }
}
