"""Execute, inventory and verify the selected complete build graph."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time
import re

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))
from build_graph import generate, binary_outputs, backend
from verify_pe import machine
from layout import prepare_layout, stage_configuration, stage_shared_library
from cluster_layout import stage_cluster_outputs


def run_native(command, report):
    process = subprocess.Popen(command, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                               text=True, encoding='utf-8', errors='replace')
    errors = []
    for line in process.stdout:
        print(line, end='', flush=True)
        if re.search(r'(?:fatal )?error (?:C\d+|LNK\d+)|CreateProcess failed', line) and len(errors) < 8:
            errors.append(line.strip())
    result = process.wait()
    report['compiler_errors'] = errors
    report.setdefault('components', []).append({'name': 'native', 'exit_code': result})
    return result


def build(request, report):
    architecture, configuration = request['architecture'], request['configuration']
    if architecture not in ('x64','x86') or configuration not in ('Fast','Release'):
        raise ValueError('Invalid build configuration.')
    if architecture == 'x64' and os.environ.get('VSCMD_ARG_TGT_ARCH','').lower() != 'x64':
        raise RuntimeError('AMD64 compiler environment was not initialized.')
    arch, out = prepare_layout(architecture)
    stage_configuration(arch, ROOT / 'runtime' / architecture)
    options = [item.split('=',1) for item in request.get('options',[])]
    if any(name in ('OUT','FAST') for name, _ in options):
        raise ValueError('Output and configuration cannot be overridden by build options.')
    if architecture == 'x64' and not any(name == 'DXSDK_LIB' for name,_ in options):
        options.append(('DXSDK_LIB',r'toolchain\dx9\x64'))
    graph = generate(architecture, configuration, options)
    targets = request['targets']
    for target in targets:
        if target not in graph.aliases:
            raise ValueError(f'Unknown target: {target}. Available: {", ".join(sorted(graph.aliases))}')
    expected = binary_outputs(graph, targets)
    if request['rebuild']:
        status = subprocess.call([str(ROOT/backend.NINJA),'-f',str(out/'build.ninja'),'-t','clean']+targets,cwd=ROOT)
        if status: return status, expected, []
    command = [str(ROOT / backend.NINJA), '-f', str(out/'build.ninja'), '-j', str(request['jobs'])]
    if request.get('keep_going', False):
        command += ['-k', '0']
    command += targets
    status = run_native(command, report)
    if not status and any(target in targets for target in ('complete', 'server_suite', 'server_manager')):
        dotnet = shutil.which('dotnet')
        if not dotnet:
            raise RuntimeError('VSRO188 Server Manager requires the .NET 10 SDK.')
        rid = 'win-x64' if architecture == 'x64' else 'win-x86'
        publish = [dotnet, 'publish', 'ServerManager.csproj', '-c', 'Release', '-r', rid,
                   '-p:PlatformTarget=' + architecture,
                   '-p:BaseOutputPath=' + str(out/'manager-bin') + os.sep,
                   '-p:BaseIntermediateOutputPath=' + str(out/'manager-obj') + os.sep,
                   '-p:MSBuildProjectExtensionsPath=' + str(out/'manager-obj') + os.sep,
                   '-o', str(arch/'ServerFiles')]
        managed_status = subprocess.call(publish, cwd=ROOT/'tools'/'ServerManager')
        report.setdefault('components', []).append({'name': 'server_manager', 'exit_code': managed_status})
        status = status or managed_status
        if not managed_status:
            expected.append(str((arch/'ServerFiles/ServerManager.VSRO188.exe').relative_to(ROOT)))
    if any(target in targets for target in ('complete','certification','certification_tests')):
        cargo = shutil.which('cargo')
        if not cargo:
            raise RuntimeError('CertificationServer requires Rust/cargo; no cargo executable was found.')
        triple = {'x64':'x86_64-pc-windows-msvc','x86':'i686-pc-windows-msvc'}[architecture]
        cargo_out = out / 'cargo'
        operations = []
        if any(target in targets for target in ('complete','certification')):
            operations.append('build')
        if 'certification_tests' in targets:
            operations.append('test')
        for operation in operations:
            command = [cargo,operation,'--locked','--manifest-path', str(ROOT/'tools/CertificationServer/Cargo.toml'),
                       '--target',triple,'--target-dir',str(cargo_out),'--jobs',str(request['jobs'])]
            if configuration == 'Release': command.append('--release')
            rust_status = subprocess.call(command, cwd=ROOT)
            report.setdefault('components', []).append({'name': 'certification_' + operation, 'exit_code': rust_status})
            status = status or rust_status
            if operation == 'build' and not rust_status:
                profile = 'release' if configuration == 'Release' else 'debug'
                destination = arch / 'Certificate/CertificationServer.exe'
                destination.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(cargo_out/triple/profile/'CertificationServer.exe', destination)
                expected.append(str(destination.relative_to(ROOT)))
    if not status and architecture == 'x64' and any(target in targets for target in ('complete','client_suite','client','launcher')):
        for name in ('D3DX9_43.dll','D3DCompiler_43.dll'):
            destination=arch/'Client'/name
            shutil.copy2(ROOT/'toolchain/d3dx/build/native/release/bin/x64'/name,destination)
            expected.append(str(destination.relative_to(ROOT)))
    if not status:
        expected += stage_shared_library(arch)
        if any(target in targets for target in ('complete','server_suite','servers','gameserver','agent','machine')):
            expected += stage_cluster_outputs(arch)
    expected_machine = {'x64':0x8664,'x86':0x14C}[architecture]
    verified = []
    missing = []
    for relative in expected:
        path = ROOT / relative
        if not path.is_file():
            missing.append(relative)
            continue
        actual = machine(path)
        print(f'{"OK" if actual == expected_machine else "FAIL"} {relative}: machine=0x{actual:04X}', flush=True)
        if actual != expected_machine: raise RuntimeError(f'Wrong architecture: {relative}')
        verified.append({'path':relative,'machine':f'0x{actual:04X}'})
    if 'native_tests' in targets:
        if (out/'tests/native_threads.exe').exists():
            status = status or subprocess.call([str(out/'tests/native_threads.exe')], cwd=ROOT)
    if 'gfx_tests' in targets and not status:
        fixture = out / 'tests' / ('gfx-' + str(time.time_ns()))
        fixture.mkdir(parents=True)
        status = subprocess.call([str(out/'tests/native_gfx.exe'),
                                  str(arch/'ServerFiles/GFXFileManager.dll'), str(fixture)], cwd=ROOT)
    if 'smc_tests' in targets and not status:
        status = subprocess.call([str(out/'tests/native_smc.exe'), str(arch/'SMC')], cwd=ROOT)
    if 'client_allocator_tests' in targets and not status:
        status = subprocess.call([str(out/'tests/native_client_alloc.exe')], cwd=ROOT)
    for test_name in ('engine_pool_tests', 'client_engine_pool_tests', 'spot_tests', 'client_record_tests'):
        if test_name in targets and not status:
            status = subprocess.call([str(out/'tests'/(test_name + '.exe'))], cwd=ROOT)
    report['missing_outputs'] = missing
    if missing:
        status = status or 1
        print(f'{len(missing)} required output(s) are missing; this is not a complete build.', flush=True)
    if status and report.get('compiler_errors'):
        print('First compiler error: ' + report['compiler_errors'][0], flush=True)
    return status, expected, verified


def main():
    request = json.loads(Path(sys.argv[1]).read_text(encoding='utf-8-sig'))
    report = dict(request, started=time.time(), success=False, outputs=[], error=None,
                  compiler=shutil.which('cl'), msvc_version=os.environ.get('VCToolsVersion'),
                  windows_sdk=os.environ.get('WindowsSDKVersion'))
    status = 1
    try:
        status, expected, verified = build(request, report)
        report.update(success=status == 0, expected_outputs=expected, outputs=verified, exit_code=status)
    except Exception as error:
        report['error'] = str(error)
        print(f'Build error: {error}', file=sys.stderr)
    finally:
        report['finished'] = time.time()
        directory = ROOT/'build'/request['architecture']/'_Build/reports'
        directory.mkdir(parents=True, exist_ok=True)
        label = '-'.join(request['targets'])
        path = directory/f"{request['configuration']}-{label}.json"
        path.write_text(json.dumps(report,indent=2),encoding='utf-8')
        print(f'Build report: {path}',flush=True)
    return status


if __name__ == '__main__':
    raise SystemExit(main())
