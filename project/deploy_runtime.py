"""Deploy the requested server package with a complete rollback backup; preview by default."""
import argparse
from datetime import datetime
import hashlib
import ipaddress
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import uuid

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'project'))
sys.path.insert(0, str(ROOT / 'tools'))
from verify_pe import machine
from server_cfg import set_block_value

NAMES = ['AgentServer', 'DownloadServer', 'FarmManager', 'GatewayServer', 'GlobalManager',
         'MachineManager', 'SR_GameServer', 'SR_ShardManager']

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--destination', type=Path, required=True)
    parser.add_argument('--architecture', choices=['x64', 'x86'], default='x64')
    parser.add_argument('--apply', action='store_true')
    args = parser.parse_args()
    destination = args.destination.resolve(strict=True)
    cluster_manifest = destination / 'cluster/cluster.json'
    if cluster_manifest.is_file() and json.loads(cluster_manifest.read_text(encoding='utf-8-sig')).get('Applied'):
        raise RuntimeError('An ASGS cluster is active here. Use Deploy-Cluster.cmd to update every configured instance.')
    source = ROOT / 'build' / args.architecture / 'ServerFiles'
    if not destination.is_dir() or destination == ROOT or ROOT in destination.parents:
        raise ValueError('Destination must be the explicitly selected external server directory.')
    binaries = [name + '.exe' for name in NAMES] + ['GFXFileManager.dll', 'ServerFrameworkRes.dll']
    expected = {'x64': 0x8664, 'x86': 0x14C}[args.architecture]
    for name in binaries:
        if machine(source / name) != expected:
            raise ValueError('Missing or mismatched package binary: ' + name)
    entries = binaries + ['Server.cfg', 'Capture-Report.cmd']
    for name in entries:
        if (destination / name).resolve().parent != destination:
            raise ValueError('Redirected destination file: ' + name)
    plan = {'destination': str(destination), 'architecture': args.architecture, 'files': entries}
    if not args.apply:
        print(json.dumps(plan, indent=2)); return

    # Refuse active server images; never stop the user's processes during deployment.
    script = 'Get-Process -Name ' + ','.join(NAMES) + ' -ErrorAction SilentlyContinue | ForEach-Object { $_.Path }'
    running = subprocess.run(['powershell.exe', '-NoProfile', '-Command', script], capture_output=True, text=True)
    for line in running.stdout.splitlines():
        if line.strip() and Path(line.strip()).parent.resolve() == destination:
            raise RuntimeError('Close server processes in the selected directory before deployment.')

    backup = destination / '_Backup' / ('BeforeDiagnostics-' + datetime.now().strftime('%Y%m%d-%H%M%S-%f'))
    if not backup.resolve().is_relative_to(destination):
        raise ValueError('Backup path escaped destination.')
    backup.mkdir(parents=True)
    for name in entries:
        if (destination / name).exists(): shutil.copy2(destination / name, backup / name)
    changed, temporary = [], []
    try:
        prepared = {}
        for name in entries:
            path = destination / ('.openvsro-' + uuid.uuid4().hex + '.tmp')
            temporary.append(path)
            if name in binaries:
                shutil.copy2(source / name, path)
            elif name == 'Server.cfg':
                original = destination / name
                shutil.copy2(original if original.exists() else ROOT / 'runtime' / args.architecture / name, path)
                text = path.read_bytes().decode('latin-1')
                text = re.sub(r'(?mi)^\s*BILLING_SERVER_URL\s+"[^"\r\n]*"[^\r\n]*', '', text)
                path.write_bytes(text.encode('latin-1'))
                match = re.search(r'(?mi)^\s*Certification\s+"([^"]+)"', text)
                if match:
                    set_block_value(str(path), 'Common', 'PublicIP', str(ipaddress.IPv4Address(match[1])))
                set_block_value(str(path), 'Common', 'ReportPackets', '1')
                set_block_value(str(path), 'Common', 'BillingAccountDatabase', 'SRO_VT_ACCOUNT')
                # Replace the old fixed-answer placeholder, retaining custom character sets.
                if re.search(r'(?mi)^\s*IBUVCharacterSet\s+"?0"?(?:\s|$)', text):
                    set_block_value(str(path), 'GatewayServer', 'IBUVCharacterSet', 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789')
                    set_block_value(str(path), 'GatewayServer', 'IBUVStringSize', '6')
            else:
                command = ('@echo off\r\npowershell.exe -NoProfile -ExecutionPolicy Bypass -File "' +
                           str(ROOT / 'project' / 'capture_server_report.ps1') +
                           '" -ServerDirectory "%~dp0." %*\r\nexit /b %ERRORLEVEL%\r\n')
                path.write_bytes(command.encode('ascii'))
            prepared[name] = path
        for name, path in prepared.items():
            path.replace(destination / name)
            changed.append(name)
        for name in binaries:
            if digest(source / name) != digest(destination / name):
                raise RuntimeError('Post-deployment hash verification failed: ' + name)
        symbols = backup / 'InstalledSymbols'
        symbols.mkdir()
        symbol_files = []
        for name in binaries:
            pdb = ROOT / 'build' / args.architecture / '_Build/symbols' / (Path(name).stem + '.pdb')
            if pdb.exists():
                shutil.copy2(pdb, symbols / pdb.name)
                symbol_files.append(str(symbols / pdb.name))
        plan.update(backup=str(backup), verified=True,
                    symbol_files=symbol_files,
                    hashes={name: digest(destination / name) for name in binaries})
        (backup / 'deployment.json').write_text(json.dumps(plan, indent=2), encoding='utf-8')
        report = ROOT / 'build' / args.architecture / '_Build/reports/deployment.json'
        report.write_text(json.dumps(plan, indent=2), encoding='utf-8')
        print('Verified server deployment: ' + str(destination))
        print('Original files preserved: ' + str(backup))
    except BaseException:
        for name in reversed(changed):
            target = destination / name
            if (backup / name).exists():
                restore = destination / ('.restore-' + uuid.uuid4().hex + '.tmp')
                shutil.copy2(backup / name, restore); restore.replace(target)
            else:
                target.unlink()
        raise
    finally:
        for path in temporary:
            if path.exists(): path.unlink()

if __name__ == '__main__': main()
