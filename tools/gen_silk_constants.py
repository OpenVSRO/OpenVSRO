r"""Extract the silk data hash key of the billing calls from SR_GameServer.exe.

CCgiCallForMuiltiFarmMgr::GetSilkData (SilkroadOnline/Server/ServerCommon/CgiCallForMuiltiFarmMgr.cpp)
checks the answer of billing_silkdatacall.asp with an MD5 over "<JID>.<silk>.<gift>.<point>.<key>".
The key is not part of this repository and not compiled in: the rewrite reads it at run time from
the SilkDataHashKey line of the SR_GameServer block of Server.cfg. This script reads the key from
your own copy of SR_GameServer.exe and writes that line:

    py tools\gen_silk_constants.py <path to SR_GameServer.exe> [path to Server.cfg]

Without a Server.cfg path it uses the Server.cfg next to the exe. Any build of SR_GameServer.exe
whose GetSilkData has the same shape is accepted. The billing side (CertificationServer,
SilkDataHashKey of its Certification block) must use the same key.

Where the value is: GetSilkData formats "%d.%d.%d.%d.%s" with the key as the last argument, so the
key string is pushed (push imm32) a few instructions before the format string (0x6A19CE and
0xB08F5C in the vSRO build). The script finds the format string, every push of it and the nearest
preceding push of a key-like .rdata string. The script never prints the key.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from exe_scan import PeImage, is_key_text, one_value
from server_cfg import set_block_value

FORMAT = b'%d.%d.%d.%d.%s'
# How far before the push of the format string the key push may be (five pushes in between).
PUSH_WINDOW = 0x30


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    image = PeImage(sys.argv[1])

    keys = []
    for fmt_va in image.find_strings(FORMAT):
        for push_va in image.pushes_of(fmt_va):
            for back in range(5, PUSH_WINDOW):
                va = push_va - back
                if image.data[image.offset(va)] != 0x68:
                    continue
                target = image.dword(va + 1)
                if not image.in_section(target, '.rdata'):
                    continue
                text = image.c_string(target)
                if text and len(text) >= 8 and is_key_text(text):
                    keys.append(text)
                    break
    key = one_value(keys, 'the silk data key (the push before "%d.%d.%d.%d.%s")')

    cfg = sys.argv[2] if len(sys.argv) == 3 else os.path.join(
        os.path.dirname(os.path.abspath(sys.argv[1])), 'Server.cfg')
    result = set_block_value(cfg, 'SR_GameServer', 'SilkDataHashKey', key.decode('ascii'))
    print('%s SilkDataHashKey in the SR_GameServer block of %s (%d characters)'
          % (result, os.path.normpath(cfg), len(key)))


if __name__ == '__main__':
    main()
