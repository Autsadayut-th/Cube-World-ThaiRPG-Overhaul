// Generate 20 upgraded fantasy monster body models (-body.cub) for Cube World Steam.
// Sculpted harmoniously on top of each monster's exact socket silhouette so heads/limbs/weapons
// stay 100% aligned with zero floating parts, and verified single 6-connected voxel component.
const fs = require('fs'), path = require('path');
const [src, out] = process.argv.slice(2);
if (!src || !out) { console.error('Usage: node build-monsters-v2.cjs <srcSprites> <outDir>'); process.exit(1); }
fs.mkdirSync(out, { recursive: true });

// [name, theme, base, plate, trim, glow, ridge]
// theme: 'undead', 'robe', 'demon', 'golem', 'beast', 'insect', 'dragon', 'volcano'
const MONSTERS = [
  ['skeleton',       'undead',  0xe8e0cc, 0x263854, 0xe8b64a, 0x38f2ff, 0xf7f2e4],
  ['zombie',         'undead',  0x5a7352, 0x2f363d, 0x7c6850, 0x5eff7a, 0x8ea882],
  ['lich',           'robe',    0x1d1633, 0x3b2366, 0xf0be4d, 0xd46bff, 0x623b9e],
  ['necromancer',    'robe',    0x21182b, 0x4f1e3a, 0xd8a84a, 0x33ffe6, 0x782c58],
  ['hell-demon',     'demon',   0x2e161d, 0x6b1d24, 0xf2a638, 0xff5a1f, 0xffd266],
  ['demon-marauder', 'demon',   0x3b1822, 0x8a222b, 0xe6a844, 0xff6e2b, 0xffdf78],
  ['halfdemon',      'demon',   0x282138, 0x632036, 0xd49c48, 0xff4769, 0x9e3554],
  ['dark-troll',     'beast',   0x3a3752, 0x252236, 0xc7a354, 0x45ffa8, 0x5c587a],
  ['golem-ember',    'golem',   0x38282b, 0x54383b, 0xd98e32, 0xff6b1a, 0xffe478],
  ['golem-snow',     'golem',   0x45698c, 0x7ab4d9, 0xe6fbff, 0x47fff8, 0xbef6ff],
  ['gnoll',          'beast',   0x8c5a38, 0x543222, 0xd99e42, 0xff5238, 0xb87a4b],
  ['polar-gnoll',    'beast',   0xcfe0eb, 0x3d5c78, 0xf0f8ff, 0x4ae8ff, 0x7fa9c9],
  ['witch',          'robe',    0x1b1d3d, 0x372d6e, 0xf2c852, 0x9b6eff, 0x56489c],
  ['pirate-boss',    'robe',    0x5e1824, 0x2b1721, 0xf7c948, 0xff6138, 0x962535],
  ['skull-bull',     'demon',   0x262430, 0x47212a, 0xebe1cc, 0xff5522, 0xd9a84e],
  ['mantis',         'insect',  0x1f6e49, 0x144530, 0xeac24e, 0x42ffd0, 0x47b87a],
  ['insect-guard',   'insect',  0x6b451c, 0x382314, 0xf5c84c, 0xff3b5c, 0xb87b2d],
  ['plant-creature', 'insect',  0x3b2c20, 0x215c36, 0xe8c448, 0x5cff88, 0x499e56],
  ['dragon',         'dragon',  0x6e1922, 0x2b151e, 0xf0b844, 0xff681f, 0xffdf7a],
  ['lava-turtle',    'volcano', 0x30262b, 0x4a3335, 0xf29f38, 0xff4d14, 0xffe875],
];

function keepConnected(b, w, h, l, file) {
  const vox = new Set();
  for (let i = 12; i < b.length; i += 3) if (b.readUIntBE(i, 3)) vox.add((i - 12) / 3);
  const groups = [];
  while (vox.size) {
    const first = vox.values().next().value;
    const q = [first]; vox.delete(first);
    for (let idx = 0; idx < q.length; idx++) {
      const k = q[idx];
      const kx = k % w, ky = Math.floor(k / w) % h, kz = Math.floor(k / (w * h));
      for (const [dx, dy, dz] of [[1,0,0],[-1,0,0],[0,1,0],[0,-1,0],[0,0,1],[0,0,-1]]) {
        const nx = kx + dx, ny = ky + dy, nz = kz + dz;
        if (nx < 0 || nx >= w || ny < 0 || ny >= h || nz < 0 || nz >= l) continue;
        const n = nx + w * (ny + h * nz);
        if (vox.has(n)) { vox.delete(n); q.push(n); }
      }
    }
    groups.push(q);
  }
  groups.sort((a, b) => b.length - a.length);
  for (const g of groups.slice(1)) for (const n of g) b.writeUIntBE(0, 12 + 3 * n, 3);
  return groups[0].length;
}

let count = 0;
for (const [name, theme, base, plate, trim, glow, ridge] of MONSTERS) {
  const file = `${name}-body.cub`;
  const srcPath = path.join(src, file);
  if (!fs.existsSync(srcPath)) throw Error('Missing source: ' + srcPath);
  const orig = fs.readFileSync(srcPath);
  const [w, h, l] = [0, 4, 8].map(i => orig.readUInt32LE(i));
  if (w * h * l * 3 + 12 !== orig.length) throw Error('Bad .cub: ' + file);

  const b = Buffer.alloc(orig.length);
  orig.subarray(0, 12).copy(b);

  const hasOrig = (x, y, z) => {
    if (x < 0 || x >= w || y < 0 || y >= h || z < 0 || z >= l) return false;
    return orig.readUIntBE(12 + 3 * (x + w * (y + h * z)), 3) !== 0;
  };
  const set = (x, y, z, c) => {
    if (x >= 0 && x < w && y >= 0 && y < h && z >= 0 && z < l)
      b.writeUIntBE(c, 12 + 3 * (x + w * (y + h * z)), 3);
  };

  // Compute occupied bounds so all armor/belt/crest proportions fit each creature accurately
  let minX=w, maxX=-1, minY=h, maxY=-1, minZ=l, maxZ=-1;
  for (let z = 0; z < l; z++) for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    if (hasOrig(x, y, z)) {
      if (x < minX) minX = x; if (x > maxX) maxX = x;
      if (y < minY) minY = y; if (y > maxY) maxY = y;
      if (z < minZ) minZ = z; if (z > maxZ) maxZ = z;
    }
  }
  const cx = (minX + maxX) / 2, cy = (minY + maxY) / 2, cz = (minZ + maxZ) / 2;
  const rx = Math.max(1, (maxX - minX) / 2);
  const ry = Math.max(1, (maxY - minY) / 2);
  const rz = Math.max(1, (maxZ - minZ) / 2);

  // Pass 1: Restyle occupied silhouette with rich theme-specific fantasy armor/scales/runes
  for (let z = 0; z < l; z++) for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    if (!hasOrig(x, y, z)) continue;
    const nx = Math.abs(x - cx) / rx;   // 0=center, 1=sides
    const ny = (y - cy) / ry;           // -1=back, +1=front
    const nz = (z - cz) / rz;           // -1=bottom, +1=top
    const isSurface = !hasOrig(x-1,y,z) || !hasOrig(x+1,y,z) || !hasOrig(x,y-1,z) || !hasOrig(x,y+1,z) || !hasOrig(x,y,z-1) || !hasOrig(x,y,z+1);

    let col = base;
    if (!isSurface) {
      col = plate;
    } else if (theme === 'undead') {
      const isRib = (z % 2 === 0) && nx < 0.78 && nz > -0.35 && nz < 0.65;
      const isPauldron = nz > 0.48 && nx > 0.55;
      const isBelt = Math.abs(nz + 0.42) < 0.18;
      const isCore = nx < 0.25 && Math.abs(nz - 0.15) < 0.25 && ny > 0.2;
      col = isCore ? glow : isPauldron ? (nz > 0.72 ? trim : plate) : isBelt ? trim : isRib ? ridge : plate;
    } else if (theme === 'robe') {
      const isSash = nx < 0.22 && ny > 0.25;
      const isCollar = nz > 0.65;
      const isHem = nz < -0.68;
      const isRune = isSash && (z % 3 === 0);
      const isTrim = (Math.abs(nx - 0.28) < 0.14 && ny > 0.25) || Math.abs(nz + 0.15) < 0.14 || isHem;
      col = isRune ? glow : isTrim ? trim : isCollar ? ridge : (nx > 0.62 ? plate : base);
    } else if (theme === 'demon') {
      const crack = ((Math.round(Math.abs(x - cx) + z * 0.7) % 4 === 0) && nz > -0.45 && nz < 0.65);
      const isChestPlate = nz > 0.05 && nz < 0.75 && nx < 0.85;
      const isHeart = nx < 0.24 && Math.abs(nz - 0.3) < 0.22 && ny > 0.15;
      const isBelt = Math.abs(nz + 0.38) < 0.16;
      col = isHeart ? glow : isBelt ? trim : (crack && ny > 0 ? glow : isChestPlate ? (nx > 0.68 ? trim : plate) : base);
    } else if (theme === 'golem') {
      const vein = (Math.abs(nx - Math.abs(nz - 0.1)) < 0.14) || (nx < 0.22 && Math.abs(nz - 0.15) < 0.28);
      const isRim = nz > 0.72 || Math.abs(nz + 0.35) < 0.15;
      const isCore = nx < 0.28 && Math.abs(nz - 0.18) < 0.24 && ny > 0.1;
      col = isCore ? ridge : vein ? glow : isRim ? trim : ((x + y + z) % 3 === 0 ? plate : base);
    } else if (theme === 'beast') {
      const isHarness = Math.abs(nx - Math.abs(nz)) < 0.22 && ny > -0.2;
      const isBelt = Math.abs(nz + 0.32) < 0.18;
      const isBuckle = nx < 0.24 && Math.abs(nz + 0.32) < 0.22 && ny > 0.25;
      const isShoulder = nz > 0.45 && nx > 0.52;
      col = isBuckle ? glow : isBelt ? trim : isShoulder ? plate : isHarness ? ridge : base;
    } else if (theme === 'insect') {
      const seg = Math.floor((nz + 1) * 3.5);
      const isCore = nx < 0.24 && Math.abs(nz - 0.1) < 0.26 && ny > 0.15;
      const isEdge = nx > 0.78 || (z % 3 === 0 && nz > -0.5);
      col = isCore ? glow : isEdge ? trim : (seg % 2 === 0 ? base : plate);
    } else if (theme === 'dragon') {
      // Dragon body: elongated along Y, glowing golden belly + layered crimson/obsidian dorsal scales
      const isBelly = nz < -0.28 && nx < 0.62;
      const isSpine = nz > 0.55 && nx < 0.24;
      const scale = ((x + y + z) % 2 === 0);
      col = isSpine ? (y % 2 === 0 ? glow : ridge) : isBelly ? (y % 2 === 0 ? trim : ridge) : (scale ? base : plate);
    } else if (theme === 'volcano') {
      // Lava turtle dome: hexagonal magma veins + glowing crater core on top
      const radXY = Math.sqrt(nx * nx + ny * ny);
      const isRim = nz < -0.15 && nz > -0.55;
      const isCrater = nz > 0.55 && radXY < 0.38;
      const magmaLine = nz > -0.15 && (Math.abs(nx - Math.abs(ny)) < 0.13 || Math.abs(radXY - 0.62) < 0.11);
      col = isCrater ? ridge : magmaLine ? glow : isRim ? trim : (nz < -0.55 ? plate : base);
    }
    set(x, y, z, col);
  }

  // Pass 2: Sculpt subtle raised 1-voxel relief accents ONLY within free grid cells adjacent to body
  // (shoulder armor fins / dorsal spines / chest crystal) — keeps head/limb sockets clear!
  for (let z = minZ; z <= maxZ; z++) {
    const nz = (z - cz) / rz;
    if (theme === 'demon' || theme === 'golem' || theme === 'undead') {
      // Raised twin shoulder armor fins on upper sides if grid has room
      if (nz > 0.45 && nz < 0.85) {
        const yMid = Math.round(cy);
        if (minX > 0 && hasOrig(minX, yMid, z)) set(minX - 1, yMid, z, nz > 0.7 ? glow : trim);
        if (maxX < w - 1 && hasOrig(maxX, yMid, z)) set(maxX + 1, yMid, z, nz > 0.7 ? glow : trim);
      }
    }
    if (theme === 'dragon' && maxZ < l - 1) {
      // Raised dorsal crest spikes along dragon's back (+Z)
      const xMid = Math.round(cx);
      for (let y = minY + 2; y <= maxY - 2; y += 2) {
        if (hasOrig(xMid, y, maxZ)) set(xMid, y, maxZ + 1, y % 4 === 0 ? glow : ridge);
      }
    }
    if (theme === 'volcano' && maxZ < l - 1) {
      // Glowing volcanic mini-spire on top center of shell
      const xMid = Math.round(cx), yMid = Math.round(cy);
      if (hasOrig(xMid, yMid, maxZ)) set(xMid, yMid, maxZ + 1, glow);
    }
  }

  const kept = keepConnected(b, w, h, l, file);
  if (kept < 80) throw Error('Too few voxels kept for ' + file + ': ' + kept);
  fs.writeFileSync(path.join(out, file), b);
  count++;
}
console.log(`${count} upgraded monster models generated & verified`);
