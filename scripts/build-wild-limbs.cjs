// Use the native accessory slots after the original twelve head/body entries.
const slots=require('./wild-slots.json')
const fs = require('fs'), path = require('path');
const [vanillaDir, outDir] = process.argv.slice(2);
if (!vanillaDir || !outDir) { console.error('Usage: node build-wild-limbs.cjs <vanillaDir> <outDir>'); process.exit(1); }
fs.mkdirSync(outDir, { recursive: true });

// Same 6 palettes as build-wild-models.cjs: [ink, base, mid, ivory, eye, gold]
const PAL = [
  [0x182e53, 0x366696, 0x83caef, 0xf3fbff, 0x43e4ef, 0xffb54b], // 0: NW.Collie (icy sky-blue & snow)
 [0x291c32,0x62263a,0xbd4226,0xffefaa,0xff6518,0xffc035],
 [0x181631,0x392862,0x9259d1,0xe6ceff,0x5dffd9,0xffcd65],
 [0x17182a,0x35354c,0x777692,0xffefd2,0xff3148,0xb72845],
 [0x301e32,0x813c38,0xd06e42,0xffebbd,0xffaf12,0xf5be52],
 [0x122748,0x23508a,0x5caeef,0xe0ffff,0x21fff5,0x95eaff]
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
  [4, 's', 'cyclops-arm.cub'],
  [5, 's', 'golem-arm.cub'],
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
      col = tz > 0.72 ? (id === 0 ? ivory : id === 2 ? gold : ivory) : tz > 0.4 ? mid : (id === 3 ? ink : base);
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

  const outFile = slots[id+code]+'.cub';
  fs.writeFileSync(path.join(outDir, outFile), out);
  count++;
}
console.log(`Generated ${count} custom Wild Breed limb/tail .cub sprites`);
