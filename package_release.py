"""Build the offline release from a clean, tagged checkout."""
from hashlib import sha256
from pathlib import Path
import re
import shutil
import subprocess
import sys
import zipfile

root = Path(__file__).resolve().parent

def git(*args):
    return subprocess.check_output(['git', *args], cwd=root)

tag = git('describe', '--tags', '--exact-match', 'HEAD').decode().strip()
if not re.fullmatch(r'v\d+\.\d+\.\d+', tag) or git('status', '--porcelain'):
    sys.exit('Use a clean checkout at a version tag.')

subprocess.run([sys.executable, 'build.py'], cwd=root, check=True)
name = f'Sim-Life-Redux-{tag}'
release = root / 'release'
release.mkdir(exist_ok=True)
archive = release / f'{name}.zip'
standalone = release / 'Gallerie.html'
shutil.copyfile(root / 'dist' / standalone.name, standalone)
pages = re.findall(r"out / '([^']+\.html)'", (root / 'build.py').read_text(encoding='utf-8'))
assert len(set(pages)) == len(pages) and 'Gallerie.html' in pages
files = [p.decode() for p in git('ls-files', '-z').split(b'\0') if p]
with zipfile.ZipFile(archive, 'w') as bundle:
    for path in sorted(files + ['dist/' + p for p in pages]):
        info = zipfile.ZipInfo(f'{name}/{path}')
        info.external_attr = 0o100644 << 16
        bundle.writestr(info, (root / path).read_bytes(), zipfile.ZIP_DEFLATED, compresslevel=9)
with zipfile.ZipFile(archive) as check:
    assert check.testzip() is None
(release / 'SHA256SUMS.txt').write_text(''.join(
    f'{sha256(p.read_bytes()).hexdigest()}  {p.name}\n' for p in (standalone, archive)
), encoding='ascii')
print(f'{archive.name} · {len(pages)} scenari')
