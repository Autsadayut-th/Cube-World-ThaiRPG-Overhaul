"""Rebuild all four weapon archives using only the slot names and CUB header sizes."""
import csv
import hashlib
import subprocess
import tempfile
import zipfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
models = root / 'mod/models'
manifest = models / 'manifest.csv'
data = manifest.read_bytes()
weapons = [r for r in csv.DictReader(data.decode().splitlines()) if r['Group'].startswith('weapons')]
assert len({r['Name'] for r in weapons}) == len(weapons) == 911
with tempfile.TemporaryDirectory(dir=root) as work:
    tmp = Path(work)
    slots = tmp / 'slots.csv'
    packs = sorted({r['Pack'] for r in weapons})
    with slots.open('w', newline='') as f:
        writer = csv.writer(f)
        writer.writerow(['name', 'w', 'h', 'd'])
        for pack in packs:
            with zipfile.ZipFile(models / pack) as src:
                for r in weapons:
                    if r['Pack'] != pack:
                        continue
                    b = src.read(r['Name'])
                    assert hashlib.sha256(b).hexdigest() == r['SHA256'].lower()
                    writer.writerow([r['Name'], *(int.from_bytes(b[i:i+4], 'little') for i in (0,4,8))])
    subprocess.run(['node', root/'scripts/build-weapons-extra.cjs', tmp, slots], check=True)
    for pack in packs:
        with zipfile.ZipFile(tmp / Path(pack).name, 'w') as out:
            for r in weapons:
                if r['Pack'] != pack:
                    continue
                b = (tmp/r['Name']).read_bytes()
                sha = hashlib.sha256(b).hexdigest()
                data = data.replace(r['SHA256'].encode(), sha.encode())
                out.writestr(zipfile.ZipInfo(r['Name'], (2020,1,1,0,0,0)), b, zipfile.ZIP_DEFLATED)
    for pack in packs:
        staged = (models / pack).with_suffix('.zip.new')
        with staged.open('xb') as f:
            f.write((tmp / Path(pack).name).read_bytes())
        staged.replace(models / pack)
    manifest.write_bytes(data)
