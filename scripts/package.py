"""Build the two GitHub release assets from a clean checkout after running build and tests."""
from pathlib import Path
import hashlib, io, os, subprocess, zipfile

root = Path(__file__).resolve().parents[1]
os.chdir(root)
if subprocess.check_output(['git', 'status', '--porcelain', '--untracked-files=normal']).strip():
    raise SystemExit('Commit your intended changes and remove stray files before packaging.')
version = '1.1-rc.1'
base = f'VodkaPlayers-{version}'
setup = f'VodkaPlayers-Setup-{version}.exe'
dist = root / 'dist'
dist.mkdir(exist_ok=True)
source = dist / (base + '-source.zip')
windows = dist / (base + '-win64.zip')
archive = subprocess.check_output(['git','archive','--format=zip','--prefix='+base+'/', 'HEAD'])
with zipfile.ZipFile(io.BytesIO(archive)) as z:
    names = {p.split('/',1)[1] for p in z.namelist()}
    for required in ['LICENSE','THIRD_PARTY.md','src/players.c','src/vise.h','src/pause.c','src/bundle.py','scripts/build.sh','scripts/test.sh','README.md','README.ru.md']:
        if required not in names:
            raise SystemExit(f'Source asset missing {required}')
    if any(p.lower().endswith(('.exe','.dll','.asi','.log','.dat','.res','.lib','.webp','.bak')) for p in names):
        raise SystemExit('Unexpected local file in release tree')
source.write_bytes(archive)
with zipfile.ZipFile(windows,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
    z.write(setup)
    for name in ['README.md','README.ru.md','THIRD_PARTY.md','LICENSE','CHANGELOG.md','SECURITY.md','CONTRIBUTING.md']:
        z.write(name)
    for p in sorted(names):
        if p.startswith(('docs/','licenses/')) and not p.endswith('/'):
            z.write(p)
    z.write(source,source.name)
with zipfile.ZipFile(windows) as z:
    if z.testzip() or z.read(source.name)!=archive or z.read(setup)!=Path(setup).read_bytes():
        raise SystemExit('Release archive integrity check failed')
checksums = ''.join(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+p.name+'\n' for p in (windows,source))
(dist/'SHA256SUMS.txt').write_text(checksums)
print(checksums, end='')
