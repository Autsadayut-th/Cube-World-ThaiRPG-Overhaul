"""Verify the 112 five-grade armor families and 41 single-model slots."""
import csv
import hashlib
from pathlib import Path
import re
import sys
import zipfile

root = Path(__file__).resolve().parents[1] / 'mod/models'
with (root / 'manifest.csv').open() as f:
    rows = [r for r in csv.DictReader(f) if r['Group'] in ('armor','armor-extra')]

families = {}
special = set()
for pack in {r['Pack'] for r in rows}:
    with zipfile.ZipFile(root / pack) as archive:
        for row in rows:
            if row['Pack'] != pack:
                continue
            name = row['Name']
            data = archive.read(name)
            assert hashlib.sha256(data).hexdigest() == row['SHA256'].lower(), name
            if len(sys.argv) > 1:
                assert data == (Path(sys.argv[1]) / name).read_bytes(), name
            match = re.fullmatch(r'([a-z]+-(?:chest|shoulder|hand|foot))([1-5])(-random[1-4])?\.cub', name)
            if match:
                material_part, grade, style = match.groups()
                tier = int(grade)
                families.setdefault((material_part, style), set()).add(tier)
            else:
                assert not any(c.isdigit() for c in name), name
                special.add(name)
                tier = 1
            if tier <= 2:
                assert max(data[12:]) < 230, name
                assert all(max(rgb)-min(rgb) < 105 for rgb in zip(data[12::3],data[13::3],data[14::3])), name

assert len(rows) == 601 and len(families) == 112 and len(special) == 41
assert all(grades == {1,2,3,4,5} for grades in families.values())
print('PASS 560 graded armor models and 41 single-model slots')
