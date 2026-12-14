"""Stage configured ASGS instances inside the architecture's ServerFiles package."""
from pathlib import Path
import json
import shutil
import stat

ROOT = Path(__file__).resolve().parents[1]


def stage_cluster_outputs(arch):
    snapshot = ROOT / 'runtime' / arch.name / 'cluster'
    manifest = snapshot / 'layout.json'
    if not manifest.is_file():
        return []
    copies = []
    for instance in json.loads(manifest.read_text(encoding='utf-8-sig')):
        relative = Path(instance['directory'])
        if relative.is_absolute() or '..' in relative.parts or relative.parts[0] != 'ASGS':
            raise ValueError('Invalid cluster package directory.')
        destination = arch / 'ServerFiles' / relative
        destination.mkdir(parents=True, exist_ok=True)
        for name in (instance['executable'], 'GFXFileManager.dll', 'ServerFrameworkRes.dll', 'AbuseFilter.txt', 'regioninfo.txt'):
            source = arch / 'ServerFiles' / name
            if source.is_file():
                target = destination / name
                if target.is_file():
                    target.chmod(stat.S_IREAD | stat.S_IWRITE)
                shutil.copy2(source, target)
                if source.suffix.lower() in ('.exe', '.dll'):
                    copies.append(str((destination / name).relative_to(ROOT)))
        shutil.copy2(snapshot / relative / 'Server.cfg', destination / 'Server.cfg')
    return copies
