r"""Extract the publisher key of the _CertifyUser call from GatewayServer.exe.

The certification handlers of GatewayServer (30-CommonServers/Certification/CertifyDB.cpp) call
the stored procedure _CertifyUser with the account name, the password hash and a fixed key as
third argument. The key is not part of this repository and not compiled in: the rewrite reads it
at run time from the CertifyUserKey line of the GatewayServer block of Server.cfg. This script
reads the key from your own copy of GatewayServer.exe and writes that line:

    py 50-Tools\gen_certify_constants.py <path to GatewayServer.exe> [path to Server.cfg]

Without a Server.cfg path it uses the Server.cfg next to the exe. Any build of GatewayServer.exe
that has the format string is accepted.

Where the value is: the SQL format string of _CertifyUser in .rdata (one string, used by three
handlers; 0x4DA0EC in the vSRO build), "exec _CertifyUser '%s','%s','<key>'". The key is the text
between the third pair of quotes; the script searches .rdata for the string. The script never
prints the key.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from exe_scan import PeImage, one_value
from server_cfg import set_block_value

PREFIX = b"exec _CertifyUser '%s','%s','"
SUFFIX = b"'"


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    image = PeImage(sys.argv[1])

    name, sva, vsize, raddr, rsize = image.section('.rdata')
    keys = []
    pos = image.data.find(PREFIX, raddr, raddr + rsize)
    while pos >= 0:
        sql = image.c_string(image.va(pos))
        if sql and sql.endswith(SUFFIX):
            key = sql[len(PREFIX):-len(SUFFIX)]
            if re.match(br'^[0-9A-Za-z]+$', key):
                keys.append(key)
        pos = image.data.find(PREFIX, pos + 1, raddr + rsize)
    key = one_value(keys, "the _CertifyUser key (\"exec _CertifyUser '%s','%s','<key>'\")")

    cfg = sys.argv[2] if len(sys.argv) == 3 else os.path.join(
        os.path.dirname(os.path.abspath(sys.argv[1])), 'Server.cfg')
    result = set_block_value(cfg, 'GatewayServer', 'CertifyUserKey', key.decode('ascii'))
    print('%s CertifyUserKey in the GatewayServer block of %s (%d characters)'
          % (result, os.path.normpath(cfg), len(key)))


if __name__ == '__main__':
    main()
