# Client language from type.txt

## Symptom and root cause

With the stock vSRO `Media.pk2`, whose `type.txt` says `Language = "Vietnam"`, dialogs, messages
and item descriptions break lines inside words instead of between them.

`CGame::LoadStartupOptions` (0x8469C0) compares the `Language` value with a fixed list of names.
A matched name sets `SClientSettings::dwLanguage` (+0x160) and clears some of the flag bytes
+0x12C, +0x12E and +0x129, which the settings constructor (0x503360) sets to 1. The "Vietnam"
branch of that list is patched dead in the shipped 1.188 client:

```
0x847D2B f3 a6                          repe cmpsb ("Vietnam")
0x847D2D eb 29                          jmp short 0x847D58   ; was jnz, the block never runs
0x847D2F c7 85 58 08 00 00 05 00 00 00  mov [ebp+858h], 5    ; dwLanguage = 5
0x847D39 88 9d 24 08 00 00              mov [ebp+824h], bl   ; +0x12C = 0
0x847D44 ...                            mov [eax+129h], bl   ; +0x129 = 0
```

`WinMain` (0x8328C0) took over only the first of those stores. After `CGame::Startup` (0x849110)
and `CGame::Initialize` (0x841A60) it writes 5 unconditionally, and the guarded block that
followed is NOPed:

```
0x832A63 e8 38 72 cc ff                 call 0x4F9CA0 (the settings)
0x832A68 c7 80 60 01 00 00 05 00 00 00  mov dword ptr [eax+160h], 5
0x832A72..0x832A90                      31 x nop
```

So a type.txt with "Vietnam", with no `Language` line, or with any unknown name keeps the flag
bytes at 1. +0x12C is the line-break mode that `CIFTextBox` (0x64E930) and `CPMLLayer`
(0x9AF330) pass to `CGFontTexture` 0x8B3EF0: 0 wraps at the last space, anything else breaks at
the overflowing character (the Korean / CJK mode). That character wrap is the symptom.

Some community clients patch the "English" comparison instead (`jnz` at 0x847CF9 turned into
NOPs), so the English assignments run for every name. The reference client
(`sro_client.exe`, MD5 `27528cb7f1e498c9a1e380efa5bac913`) does not have that patch: the bytes
at 0x847CF9 are `75 16`.

## What the language value reaches

Everything below was checked in the reference client (absolute address of `dwLanguage`
0xEED6D8, `this+0x858` inside `CGame`).

Read before the `WinMain` store, so it sees the type.txt value:

| Reader | Use |
| --- | --- |
| `CGame::Startup` 0x849110 | The text column of the six text tables (`CTextStringManager::LoadTextStrings` 0x8CAC30). The port replaces it with `CLIENT_UI_LANGUAGE` (English by default). |
| The crash filter 0x832110 | A number on the crash reporter's command line (`dmp.sro.joymax.com`). |

Read after the store, so it always sees 5: `CStringCheck` and `CNInterfaceResource` (from
`CGame::LoadGameData` 0x844CD0, called by `CPSVersionCheck` inside the message loop), the
`CPSLogo` pre-logo, `CPSTitle` (server list, ping request, server-full strings, the
login-option rewrite, which runs only for 0), the IME (`CIFEdit`), the item mall windows,
`AutoPotion` (case 5, the Vietnamese overtime messages), the font path and the GAME_READY opcode.

Network: the value is never written into a packet. The gateway packets 0x6100 / 0x6102 do not
read the settings. Its only effect on traffic is the opcode `CPSMission` (0x84C060) sends when the
world is loaded: 0x3014 for 4, 0x3012 for any other value. With 5 at that point the client
always sends 0x3012, the only one `SR_GameServer` handles (`GS_MSG_READY_TO_PLAY`). The
type.txt value cannot change this.

The flags the language clears:

| Flag | Set to 0 by | Used by |
| --- | --- | --- |
| +0x12C | English, Thailand, Russia, Turkey, Spain, Arabic (and the dead Vietnam block) | Word wrap (0) or character wrap (1) of text boxes and PML text |
| +0x129 | Every language except Korean (and the dead Vietnam block); also the console command 0x54C110 | The list mode of character creation (`CPSCharacterCreateChina` / `Europe`) and the item path of `CCObjCharacter` 0xA5E010 |
| +0x12E | Chinese only | The damage effect field of `CIDecoDamageEffect` and an effect draw in `CICharactorStates` |

## The change

`targets.py` option `CLIENT_DEFAULT_LANGUAGE`, 4 (English) by default. When type.txt has no
`Language` line or a name the table does not know, `LoadStartupOptions` applies the table entry
of that language number, exactly as if type.txt had named it. For "Vietnam" and English this
clears +0x12C and +0x129, the same two flags the dead Vietnam block cleared, so text wraps at
spaces again.

- A known name in type.txt still wins, and its flags are applied as in the original. The
  default is applied only when nothing matched, so a "Korean" type.txt keeps its flags at 1.
- `dwLanguage` is still overwritten with 5 in `WinMain`, so every reader after startup, the
  GAME_READY opcode and the server see the same value as with the original client.
- During `Startup` the value is 4 instead of 0. With the default `CLIENT_UI_LANGUAGE` the text
  column is already English, so nothing changes there; with `CLIENT_UI_LANGUAGE=` (empty) the
  texts now come from the English column instead of the Korean one.
- `CLIENT_DEFAULT_LANGUAGE=` (empty) builds the original behaviour.
- Another value picks another table entry: 0 Korean, 1 Chinese, 2 Taiwan, 3 Japan, 4 English,
  7 Turkey, 8 Thailand, 9 Russia, 10 Spain, 11 Arabic. A number not in the table applies
  nothing.

```bat
build.cmd FAST=1 client                          :: English for unknown names (default)
build.cmd FAST=1 CLIENT_DEFAULT_LANGUAGE=7 client :: Turkish flags instead
build.cmd FAST=1 CLIENT_DEFAULT_LANGUAGE= client  :: as the original
```

The alternative is data, not code: changing `Language = "Vietnam"` to `"English"` in the
`type.txt` of `Media.pk2` gives the same flags with the original client too.

## Not covered

- With the start process `CPSQuickStart` (a developer option), `LoadGameData` runs inside
  `Initialize`, before the `WinMain` store, so `CStringCheck` and `CNInterfaceResource` get the
  type.txt value (now 4 instead of 0 for an unknown name). The normal start goes through
  `CPSVersionCheck` and is not affected.
- Calls through vtables were not followed when checking for readers before the store.
- PR #60 proposed making the English entry match every name (the community "English" patch).
  That is not what the reference client does, and it would also apply the English flags over a
  matched "Korean" or "Chinese".
