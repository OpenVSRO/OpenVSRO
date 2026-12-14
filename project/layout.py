"""Product folders shared by Ninja, the IDE and runtime configuration staging."""
from pathlib import Path
import shutil
from verify_pe import machine

ROOT = Path(__file__).resolve().parents[1]
GROUPS = ('ServerFiles', 'SMC', 'Certificate', 'Client')


def product_relative(path):
    path = Path(path)
    if 'smplugins' in [part.lower() for part in path.parts]:
        return Path('SMC/SMPlugins') / path.name
    name = path.name.lower()
    if name in ('smc.exe', 'smc_independent.exe', 'smcreplacer.exe', 'commonguicontrol.dll'):
        return Path('SMC') / path.name
    if name == 'certificationserver.exe':
        return Path('Certificate') / path.name
    if name in ('sro_client.exe', 'silkroad.exe', 'd3dx9_43.dll', 'd3dcompiler_43.dll'):
        return Path('Client') / path.name
    return Path('ServerFiles') / path.name


def redirect_binary(cache, path):
    prefix = str(cache) + '\\bin\\'
    if str(path).lower().startswith(prefix.lower()):
        relative = Path(str(path)[len(prefix):])
        return str(Path(cache).parent / product_relative(relative))
    return path


def prepare_layout(architecture):
    arch = ROOT / 'build' / architecture
    if architecture not in ('x64', 'x86') or arch.resolve() != ROOT.resolve() / 'build' / architecture:
        raise RuntimeError('Invalid or redirected product directory.')
    cache = arch / '_Build'
    if cache.resolve() != arch.resolve() / '_Build':
        raise RuntimeError('Redirected internal build directory.')
    cache.mkdir(parents=True, exist_ok=True)
    for group in GROUPS:
        if (arch / group).resolve() != arch.resolve() / group:
            raise RuntimeError(f'Redirected product directory: {group}')
        (arch / group).mkdir(exist_ok=True)
    for directory in ('symbols', 'imports'):
        (cache / directory).mkdir(exist_ok=True)
    old_bin = arch / 'bin'
    if old_bin.exists():
        if old_bin.resolve() != arch.resolve() / 'bin':
            raise RuntimeError('Refusing a redirected legacy bin directory.')
        wanted = {'x64': 0x8664, 'x86': 0x14C}[architecture]
        for source in old_bin.rglob('*'):
            if source.suffix.lower() not in ('.exe', '.dll'):
                continue
            if machine(source) != wanted:
                continue
            destination = arch / product_relative(source.relative_to(old_bin))
            destination.parent.mkdir(parents=True, exist_ok=True)
            if not destination.exists():
                shutil.copy2(source, destination)
    legacy_names = ('bin', 'obj', 'lib', 'cargo', 'logs', 'reports', 'requests', 'tests',
                    'build.ninja', 'compile_commands.json', '.ninja_log', '.ninja_deps', '.build.lock')
    for name in legacy_names:
        source = arch / name
        if not source.exists():
            continue
        if source.resolve() != arch.resolve() / name:
            raise RuntimeError(f'Refusing a redirected legacy path: {source}')
        destination = cache / 'legacy' / name
        if destination.resolve() != cache.resolve() / 'legacy' / name:
            raise RuntimeError(f'Redirected legacy destination: {destination}')
        destination.parent.mkdir(exist_ok=True)
        if destination.exists():
            raise RuntimeError(f'Legacy destination already exists; preserving both paths: {source}')
        source.rename(destination)
    return arch, cache


def stage_configuration(arch, private, source=None):
    # Seed runtime data without overwriting the user's source files or existing staged edits.
    original = Path(source) if source is not None else ROOT.parent / 'ServerFiles'
    target = arch / 'ServerFiles'
    for name in ('Data', 'Script', 'Crest', 'download_files', 'icon'):
        folder = original / name
        if folder.is_dir():
            for source in folder.rglob('*'):
                if not source.is_file() or source.suffix.lower() in ('.exe', '.dll'):
                    continue
                destination = target / source.relative_to(original)
                if not destination.exists():
                    destination.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copy2(source, destination)
    for name in ('AbuseFilter.txt', 'Map1.CS3', 'Map2.CS3', 'regioninfo.txt', 'schedule.cfg'):
        if (original / name).is_file() and not (target / name).exists():
            shutil.copy2(original / name, target / name)
    if (private / 'Server.cfg').exists():
        shutil.copy2(private / 'Server.cfg', arch / 'ServerFiles/Server.cfg')
    for config in (private / 'SMC').glob('*.cfg'):
        shutil.copy2(config, arch / 'SMC' / config.name)
    if (private / 'Config/Certification.xml').exists():
        destination = arch / 'Certificate/Config'
        destination.mkdir(exist_ok=True)
        shutil.copy2(private / 'Config/Certification.xml', destination / 'Certification.xml')


def stage_shared_library(arch):
    source = arch / 'ServerFiles/GFXFileManager.dll'
    copies = []
    if source.exists():
        if machine(source) != {'x64': 0x8664, 'x86': 0x14C}[arch.name]:
            raise RuntimeError('GFXFileManager.dll has the wrong architecture for this package.')
        for group in ('SMC', 'Client'):
            destination = arch / group / source.name
            shutil.copy2(source, destination)
            copies.append(str(destination.relative_to(ROOT)))
    return copies
