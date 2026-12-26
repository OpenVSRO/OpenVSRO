#pragma once

#include <windows.h>

// Fila de objeto que devuelve el editor de personaje (editores 9, 10, 11 y 19 de 0x4007/0x8007):
// 0x143 bytes empaquetados, leídos de golpe por las páginas Char Item (0x10011D60) y Guild Item
// (0x1001CFD0). CItemEditDlg guarda una copia en +124 (0x100110E0) y la página la reenvía entera
// al actualizar (0x100130C0). Una fila con Slot 0xFF es el oro: su ID es la cantidad.
#pragma pack(push, 1)
struct UserEditMagicOption
{
    DWORD id;
    LONG value;
};

struct UserEditItemRecord
{
    char                owner[128];     // +0    personaje o gremio dueño
    BYTE                slot;           // +128  0xFF: fila del oro
    unsigned __int64    id;             // +129  ID64 del objeto (oro: cantidad)
    DWORD               refItemID;      // +137  ID en ItemData
    BYTE                enhancement;    // +141
    __int64             variance;       // +142
    DWORD               countOrDurability; // +150 "Cnt / Dur"
    char                creator[64];    // +154
    BYTE                magicCount;     // +218
    UserEditMagicOption magic[12];      // +219
    unsigned __int64    serial;         // +315
};
#pragma pack(pop)
