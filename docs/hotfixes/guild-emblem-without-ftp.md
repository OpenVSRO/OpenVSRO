# Guild and union emblems without an FTP server

Not in the originals.

## Before

`SR_ShardManager` writes a new emblem to `.\Crest\<name>.crb` and uploads it to the FTP server of `CREST_FTP_URL`. Every client downloads it from there. With an empty `CREST_FTP_URL` the emblem is registered and the item is used up, but no client ever gets the picture: nothing is shown over the names.

## Now

With an empty `CREST_FTP_URL` the client asks the game server for the picture, on the connection it already has:

| Opcode | From, to | Body |
| --- | --- | --- |
| `0x7582` | client, SR_GameServer | `BYTE` 1 guild or 2 union, `DWORD` ID, `DWORD` revision |
| `0x7582` | SR_GameServer, SR_ShardManager | `DWORD` JID, `DWORD` object ID, then the same |
| `0xB582` | SR_ShardManager, SR_GameServer | `DWORD` JID, `DWORD` object ID, then the answer |
| `0xB582` | SR_GameServer, client | `BYTE` 1, the three values of the question, 256 palette indices; or `BYTE` 2 and the three values when there is no such picture |

- `SR_ShardManager` reads the file that the crest uploader wrote. Only the current revision of a loaded guild or union is looked for, and the file name is built from numbers only.
- `SR_GameServer` only passes both messages on.
- The client puts the picture into the same cache files as a downloaded one (`.crb` and `.rd`), so it asks once for each revision. No picture: it asks again after a minute, as with the FTP. A file that cannot be written: after five seconds.

With an address in `CREST_FTP_URL` everything is as before. An old client never sends `0x7582`: update the servers first, then the client.

The folder `Crest` next to `SR_ShardManager.exe` is now the only copy of the emblems: it belongs into the backup.
