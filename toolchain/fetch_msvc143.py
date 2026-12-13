r"""Downloads the portable Visual C++ 14.43 (VS 2022 17.13, cl 19.43.34810) toolchain and the
Windows 10.0.26100.3323 SDK into toolchain\msvc143 (nothing is installed).

    python -I toolchain\fetch_msvc143.py

This toolchain is not the build compiler of the repository (that stays VC++ 2005 SP1). It is the
toolchain of the 2026 sro_client.exe, so a client built with it diffs against that binary
without compiler noise (build.cmd DIFF=1). That exe's Rich header names:
- Utc1900 / Linker1400 build 34810 for its own objects: cl 19.43.34810, MSVC 14.43.34808;
- build 34321 for the VC runtime (libcmt, libcpmt, libvcruntime of 14.43);
- build 33140 for the UCRT and the import libraries: a Windows 10.0.26100 SDK from .2454 to
  .4948 (their libucrt.lib objects carry @comp.id build 33140; .1742 has 33138, .6584 33145).
  10.0.26100.3323 is the SDK of the VS 17.13 time.

The MSVC packages come from Microsoft's VisualStudio.vsman of the 17.14 release channel, pinned
by its SHA-256; every package is checked against the SHA-256 the manifest gives for it (the
VSIX packages are zip files). The SDK comes from the official NuGet packages
Microsoft.Windows.SDK.CPP / .CPP.x86, pinned by version and SHA-256.
"""
import hashlib
import io
import json
import os
import shutil
import subprocess
import sys
import urllib.request
import zipfile

VSMAN_URL = ('https://download.visualstudio.microsoft.com/download/pr/'
             'b56fea77-2133-4e37-9404-fb00a1e401b8/'
             '9dd1e539adfb60e19ec4c2f259efdd42ce0f3e6314a607d5d6fe9b1ca0f460d2/VisualStudio.vsman')
VSMAN_SHA = 'dc30f7245f09744e1feaa15f122a6971280e9b72dd1090ce829213510bea0372'

MSVC = '14.43.17.13'
VSIX = ['Microsoft.VC.%s.Tools.HostX64.TargetX86.base' % MSVC,
        'Microsoft.VC.%s.Tools.HostX64.TargetX86.Res.base' % MSVC,
        'Microsoft.VC.%s.Tools.HostX64.TargetX64.base' % MSVC,   # the x64 host DLLs cl loads
        'Microsoft.VC.%s.CRT.Headers.base' % MSVC,
        'Microsoft.VC.%s.CRT.x86.Desktop.base' % MSVC,
        'Microsoft.VC.%s.CRT.x86.Store.base' % MSVC]   # oldnames.lib, legacy_stdio_definitions.lib

SDK_VERSION = '10.0.26100.3323'
SDK_DIR = '10.0.26100.0'
NUGET = 'https://api.nuget.org/v3-flatcontainer/%s/%s/%s.%s.nupkg'
# package: (SHA-256, {folder in the package: folder below "Windows Kits\10"})
SDK_NUPKG = {
    'microsoft.windows.sdk.cpp': (
        'cdabf218db25a5db214fa7c4826dae6b00aee6efb61bc1630d8f7e9151edc791',
        {'c/Include/%s/' % SDK_DIR: 'Include/%s/' % SDK_DIR,
         'c/bin/%s/x64/' % SDK_DIR: 'bin/%s/x64/' % SDK_DIR}),   # rc.exe, mt.exe
    'microsoft.windows.sdk.cpp.x86': (
        '26853a27726e5bb300da9172fff95dded0a2251fba21d8522a409ac59029755f',
        {'c/ucrt/x86/': 'Lib/%s/ucrt/x86/' % SDK_DIR,
         'c/um/x86/': 'Lib/%s/um/x86/' % SDK_DIR}),
}

HERE = os.path.dirname(os.path.abspath(__file__))
DST = os.path.join(HERE, 'msvc143')
DL = os.path.join(HERE, '_dl143')


def fetch(url, sha):
    """The bytes of url, cached in DL by their SHA-256; a wrong hash stops the script."""
    path = os.path.join(DL, sha.lower())
    if not os.path.exists(path):
        data = urllib.request.urlopen(url).read()
        with open(path, 'wb') as f:
            f.write(data)
    data = open(path, 'rb').read()
    got = hashlib.sha256(data).hexdigest()
    if got != sha.lower():
        sys.exit('fetch_msvc143: SHA-256 mismatch for %s: %s' % (url, got))
    return data


def unzip(data, folders):
    """Writes the members of the zip below each folder of folders to its folder below DST."""
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        for name in z.namelist():
            if name.endswith('/'):
                continue
            for src, dst in folders.items():
                if name.startswith(src):
                    out = os.path.join(DST, *(dst + name[len(src):]).split('/'))
                    os.makedirs(os.path.dirname(out), exist_ok=True)
                    with open(out, 'wb') as f:
                        f.write(z.read(name))
                    break


def main():
    os.makedirs(DL, exist_ok=True)
    os.makedirs(DST, exist_ok=True)
    packages = {}
    for p in json.loads(fetch(VSMAN_URL, VSMAN_SHA))['packages']:
        if p.get('language') in (None, 'neutral', 'en-US'):
            packages.setdefault(p['id'], p)

    for pid in VSIX:
        for pay in packages[pid]['payloads']:
            unzip(fetch(pay['url'], pay['sha256']), {'Contents/': ''})
        print('vsix ', pid)

    for pkg, (sha, folders) in SDK_NUPKG.items():
        data = fetch(NUGET % (pkg, SDK_VERSION, pkg, SDK_VERSION), sha)
        unzip(data, {src: 'Windows Kits/10/' + dst for src, dst in folders.items()})
        print('nuget', pkg, SDK_VERSION)

    # vctip.exe is the telemetry tool cl starts in the background; the build does not need it
    for root, _, names in os.walk(DST):
        for n in names:
            if n.lower() == 'vctip.exe':
                os.remove(os.path.join(root, n))

    cl = os.path.join(DST, 'VC', 'Tools', 'MSVC', '14.43.34808', 'bin', 'Hostx64', 'x86', 'cl.exe')
    print(subprocess.run([cl], capture_output=True, text=True).stderr.splitlines()[0])
    shutil.rmtree(DL)
    print('OK: toolchain in', DST)


if __name__ == '__main__':
    main()
