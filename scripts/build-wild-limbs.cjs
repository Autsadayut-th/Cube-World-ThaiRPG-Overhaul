// Generate 14 matching custom leg/hand/tail .cub sprites for the 6 Wild Breeds.
// Paths are 14-char SSO names (sprites/0h.cub .. sprites/5f.cub) loaded dynamically into SpriteManager.
// Preserves 100% exact vanilla limb geometry & sockets for each base species.
const fs = require('fs'), path = require('path');
const [vanillaDir, outDir] = process.argv.slice(2);
if (!vanillaDir || !outDir) { console.error('Usage: node build-wild-limbs.cjs <vanillaDir> <outDir>'); process.exit(1); }
fs.mkdirSync(outDir, { recursive: true });

// Same 6 palettes as build-wild-models.cjs: [ink, base, mid, ivory, eye, gold]
const PAL = [
  [0x284870, 0x538eb7, 0xbef2fb, 0xfff8da, 0x41e5eb, 0xf2af51], // 0: NW.Collie (icy sky-blue & snow)
  [0x341c30, 0x693040, 0xa7452a, 0xffeba5, 0xff5e19, 0xffb629], // 1: Ember.Shell (volcanic crimson & magma)
  [0x201937, 0x422966, 0x8252ac, 0xffe3b8, 0x44ffc3, 0xe7a6ff], // 2: Moon.Shade (obsidian violet & mint)
  [0x211b2b, 0x3b3042, 0x6e5b68, 0xffefd0, 0xff3650, 0xb3293d], // 3: Skull.Wolf (obsidian & ivory bone claws)
  [0x3b2531, 0x793d35, 0xb85a3a, 0xffe1a3, 0xff981e, 0xe0ab46], // 4: Amber.Eye (russet & amber gold)
  [0x1c3659, 0x336698, 0x77bceb, 0xe2feff, 0x39fff8, 0x91eefa], // 5: Frost.Core (glacial blue & frost crystal)
];

// [breedId, partCode, vanillaFile]
const JOBS = [
  [0, 'h', 'collie-hand.cub'],
  [0, 'f', 'collie-foot.cub'],
  [0, 't', 'collie-tail.cub'],
  [1, 'f', 'turtle-foot.cub'],
  [2, 'h', 'cat-hand.cub'],
  [2, 'f', 'cat-foot.cub'],
  [2, 't', 'cat-tail.cub'],
  [3, 'h', 'wolf-hand.cub'],
  [3, 'f', 'wolf-foot.cub'],
  [3, 't', 'wolf-tail.cub'],
  [4, 'h', 'cyclops-hand.cub'],
  [4, 'f', 'cyclops-foot.cub'],
  [5, 'h', 'golem-hand.cub'],
  [5, 'f', 'golem-foot.cub'],
];

let count = 0;
for (const [id, code, vFile] of JOBS) {
  const srcPath = path.join(vanillaDir, vFile);
  const orig = fs.readFileSync(srcPath);
  const [w, h, l] = [0, 4, 8].map(i => orig.readUInt32LE(i));
  const out = Buffer.alloc(orig.length);
  orig.subarray(0, 12).copy(out);
  const [ink, base, mid, ivory, eye, gold] = PAL[id];

  let minZ = l, maxZ = -1, minY = h, maxY = -1;
  for (let z = 0; z < l; z++) for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    if (orig.readUIntBE(12 + 3 * (x + w * (y + h * z)), 3)) {
      if (z < minZ) minZ = z; if (z > maxZ) maxZ = z;
      if (y < minY) minY = y; if (y > maxY) maxY = y;
    }
  }
  const spanZ = Math.max(1, maxZ - minZ);
  const spanY = Math.max(1, maxY - minY);

  for (let z = 0; z < l; z++) for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const off = 12 + 3 * (x + w * (y + h * z));
    const oc = orig.readUIntBE(off, 3);
    if (!oc) continue;
    const tz = (z - minZ) / spanZ; // 0 = paw/sole, 1 = hip/shoulder top
    const ty = (y - minY) / spanY; // 0 = back, 1 = front toes
    let col = base;

    if (code === 't') {
      // Tail: sleek base -> glowing/ivory tip
      col = tz > 0.72 ? (id === 0 ? eye : id === 2 ? gold : ivory) : tz > 0.4 ? mid : (id === 3 ? ink : base);
    } else if (id === 0) {
      // NW.Collie: snow-ivory paws -> bright ice-cyan ankles -> sky-blue upper legs
      col = tz < 0.25 ? ivory : tz < 0.48 ? mid : tz > 0.78 ? ink : base;
      if (tz >= 0.25 && tz < 0.36 && ty > 0.65) col = eye;
    } else if (id === 1) {
      // Ember.Shell turtle legs: obsidian-crimson legs + blazing amber-gold front claws
      col = (tz < 0.28 && ty > 0.62) ? gold : tz < 0.32 ? mid : tz > 0.72 ? ink : base;
      if (tz >= 0.32 && tz < 0.44 && ty > 0.75) col = eye;
    } else if (id === 2) {
      // Moon.Shade cat legs: midnight-violet upper -> royal purple -> moonlit paws
      col = tz < 0.22 ? ivory : tz < 0.45 ? base : ink;
      if (tz < 0.22 && ty > 0.75) col = eye;
    } else if (id === 3) {
      // Skull.Wolf legs: seamless obsidian upper thigh -> dark charcoal -> crimson ankle band -> ivory bone paws
      col = tz < 0.20 ? ivory : (tz >= 0.20 && tz < 0.34) ? gold : tz > 0.52 ? ink : base;
    } else if (id === 4) {
      // Amber.Eye cyclops hands/feet: bronze-russet + golden bracer/ankle band
      col = (tz >= 0.55 && tz <= 0.75) ? gold : tz < 0.25 ? ink : base;
      if (tz >= 0.60 && tz <= 0.68 && ty > 0.7) col = eye;
    } else {
      // Frost.Core golem hands/feet: glacial blue + glowing cyan crystal knuckles/toes
      col = tz < 0.26 ? eye : tz < 0.50 ? mid : tz > 0.78 ? ink : base;
      if (tz >= 0.26 && tz < 0.40 && ty > 0.68) col = ivory;
    }

    out.writeUIntBE(col, off, 3);
  }

  const outFile = `${id}${code}.cub`;
  fs.writeFileSync(path.join(outDir, outFile), out);
  count++;
}
console.log(`Generated ${count} custom Wild Breed limb/tail .cub sprites (0h..5f)`);
