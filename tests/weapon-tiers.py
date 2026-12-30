"""Check the Steam weapon slots observed in the game's model table."""
import csv
import hashlib
from pathlib import Path
import sys
import zipfile

root = Path(__file__).resolve().parents[1] / 'mod/models'
with (root/'manifest.csv').open() as f:
    weapons = {r['Name']: r for r in csv.DictReader(f) if r['Group'].startswith('weapons')}

# Standard model = base + 5 * (modifier % styles) + clamp(rarity, 0, 4).
# Bracelets use six styles including the unnumbered style, other families eleven.
families = ['iron-'+kind for kind in 'axe dagger greatsword longsword sword fist greataxe greatmace mace shield'.split()]
families += ['wood-'+kind for kind in 'bow staff wand boomerang crossbow'.split()]
families += ['gold-bracelet', 'silver-bracelet']
tiers = {}
for family in families + ['obsidian-staff', 'wood-shield', 'wood-mace']:
    styles = (6 if 'bracelet' in family else 11) if family in families else 1
    for style in range(styles):
        for tier in range(1, 6):
            if family == 'wood-mace' and tier == 5:
                continue  # wood-mace05 is outside the mod's 911 slots.
            number = str(tier)
            if not style and family.endswith(('shield', 'wood-mace')):
                number = number.zfill(2)
            suffix = f'-random{style}' if style else ''
            name = f'{family}{number}{suffix}.cub'
            name = {'wood-bow1.cub':'bow.cub','wood-staff5.cub':'wood-staff6.cub'}.get(name,name)
            tiers[name] = tier

for special in 'bone-axe bone-greatmace bone-mace bone-sword druid-staff obsidian-longsword obsidian-sword pitchfork rock-fist saurian-greataxe steel-staff wood-greatmace02'.split():
    tiers[special+'.cub'] = 1
assert tiers.keys() == weapons.keys(), tiers.keys() ^ weapons.keys()
for pack in {r['Pack'] for r in weapons.values()}:
    with zipfile.ZipFile(root/pack) as archive:
        for name, row in weapons.items():
            if row['Pack'] != pack:
                continue
            b = archive.read(name)
            assert hashlib.sha256(b).hexdigest() == row['SHA256'].lower(), name
            if len(sys.argv) > 1:
                assert b == (Path(sys.argv[1])/name).read_bytes(), name
            if tiers[name] <= 2:
                for rgb in zip(b[12::3], b[13::3], b[14::3]):
                    assert max(rgb)-min(rgb) < 110 and max(rgb) <= 245, (name,rgb)
print('PASS 899 tier slots and 12 plain special slots')
