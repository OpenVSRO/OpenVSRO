"""Prepare private configuration and audit runtime DLL architecture without launching servers."""
import argparse
import json
import ipaddress
from pathlib import Path
import re
import shutil
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))
from verify_pe import machine

BUILDABLE = {'gfxfilemanager.dll','commonguicontrol.dll','serverframeworkres.dll'}
BUILDABLE.update({'gatewayserver.exe','downloadserver.exe','machinemanager.exe','farmmanager.exe',
                  'agentserver.exe','globalmanager.exe','sr_shardmanager.exe','sr_gameserver.exe',
                  'smc.exe','smc_independent.exe','smcreplacer.exe',
                  'sro_client.exe','silkroad.exe','certificationserver.exe'})
PLUGINS = {'servercontrol.dll','notice.dll','sr_notice.dll','ipblock.dll','userstatistics.dll',
           'usercontrol.dll','sr_userpunishment.dll','security.dll','cas.dll','concurrentuserlog.dll',
           'sr_scheduler.dll','modulepatch.dll','sr_userlog.dll','sr_statistics.dll','sr_useredit.dll','sr_userdata.dll'}
EXTERNAL = {'xtrap4server.dll':'AgentServer loads this in-process; a native AMD64 implementation is required.',
            'dbghelp.dll':'Use an architecture-matched Windows debugging library.',
            'ggauth.dll':'Legacy binary; no implementation source or build target was found.',
            'imagetrans.dll':'Legacy binary; GatewayServer now renders compatible captcha images in native source.',
            'mailsender.dll':'Legacy binary; no implementation source or build target was found.',
            'verdata.dll':'Legacy binary; no implementation source or build target was found.'}


def prepare_configs(destination, server, smc, server_address=None):
    destination.mkdir(parents=True, exist_ok=True)
    cfg = destination/'Server.cfg'
    created = not cfg.exists()
    if created:
        source = server/'server.cfg'
        shutil.copy2(source if source.exists() else ROOT/'config/Server.cfg.example', cfg)
        print(f'Created private configuration: {cfg}')
    else:
        print(f'Preserved existing private configuration: {cfg}')
    text = cfg.read_bytes().decode('latin-1')
    # HTTP billing has been replaced by the account procedure over the certified SQL connection.
    updated = re.sub(r'(?mi)^\s*BILLING_SERVER_URL\s+"[^"\r\n]*"[^\r\n]*', '', text)
    if server_address:
        address = str(ipaddress.IPv4Address(server_address))
        updated = re.sub(r'(?mi)^(\s*Certification\s+")[^"]+("\s*,\s*\d+)',
                         lambda match: match[1] + address + match[2], updated)
        updated = re.sub(r'(?mi)^\s*PublicIP\s+"[^"\r\n]*"', '', updated)
        updated, count = re.subn(r'(?i)(\bCommon\s*\{)',
                                lambda match: match[1] + '\n    PublicIP "' + address + '"',
                                updated, count=1)
        if count != 1: raise ValueError('Server.cfg requires a Common block for --server-address.')
    if updated != text:
        backup = cfg.with_suffix('.cfg.before-internal-billing')
        if not backup.exists(): shutil.copy2(cfg, backup)
        cfg.write_bytes(updated.encode('latin-1'))
        print('Updated private startup configuration; previous configuration was backed up.')
    for script, executable, key in [('gen_certify_constants.py','GatewayServer.exe','CertifyUserKey')]:
        text = cfg.read_bytes().decode('latin-1')
        if re.search(r'(?m)^\s*'+key+r'\s+"(?!REPLACE_)[^"]+"',text): continue
        original = server/executable
        if original.exists():
            result = subprocess.run([sys.executable,str(ROOT/'tools'/script),str(original),str(cfg)],capture_output=True)
            print(f'{script}: {"private key configured" if not result.returncode else "key extraction failed; manual configuration required"}')
    smc_out = destination/'SMC'
    smc_out.mkdir(exist_ok=True)
    for source in smc.glob('*.cfg'):
        target = smc_out/source.name
        if not target.exists(): shutil.copy2(source,target)
    if not (smc_out/'ServiceManager.cfg').exists():
        shutil.copy2(ROOT/'config/ServiceManager.cfg.example',smc_out/'ServiceManager.cfg')
    cert_dir=destination/'Config'
    cert_dir.mkdir(exist_ok=True)
    cert=cert_dir/'Certification.xml'
    if not cert.exists():
        choices=[server/'Config/Certification.xml',server/'Certification.xml',
                 ROOT/'tools/CertificationServer/Config/Certification.example.xml']
        source=next((path for path in choices if path.exists()),None)
        if source: shutil.copy2(source,cert)
    return cfg


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--architecture', choices=['x64','x86'], default='x64')
    parser.add_argument('--source',type=Path,default=ROOT.parent/'ServerFiles')
    parser.add_argument('--smc-source',type=Path,default=ROOT.parent/'SMC')
    parser.add_argument('--server-address', help='IPv4 address matching ServerMachine in certification SQL; preserves certifier ports.')
    args = parser.parse_args()
    private = ROOT/'runtime'/args.architecture
    prepare_configs(private,args.source,args.smc_source,args.server_address)
    findings=[]
    wanted={'x64':0x8664,'x86':0x14C}[args.architecture]
    for label,folder in [('ServerFiles',args.source),('SMC',args.smc_source)]:
        for binary in sorted(folder.rglob('*')):
            if binary.suffix.lower() not in ('.exe','.dll'): continue
            actual=machine(binary)
            name=binary.name.lower()
            note=EXTERNAL.get(name,'')
            buildable=name in BUILDABLE or ('smplugins' in str(binary).lower() and name in PLUGINS)
            findings.append({'group':label,'file':str(binary.relative_to(folder)),
                             'machine':f'0x{actual:04X}','matches_requested_architecture':actual==wanted,
                             'source_build_available':buildable,'note':note})
    report=ROOT/'build'/args.architecture/'_Build/reports/runtime-dependencies.json'
    report.parent.mkdir(parents=True,exist_ok=True)
    report.write_text(json.dumps({'architecture':args.architecture,'binaries':findings},indent=2),encoding='utf-8')
    incompatible=[item for item in findings if not item['matches_requested_architecture']]
    print(f'Runtime audit: {len(findings)} inputs; {len(incompatible)} differ from {args.architecture}.')
    print(f'Dependency report: {report}')
    print('No legacy EXE/DLL was copied, no original configuration was overwritten, and no process was started.')


if __name__ == '__main__': main()
