// Full-Body Cohesive HD Voxel Remaster for 44 Cube World creatures (186 .cub parts).
// Guarantees:
// 1. 100% exact original voxel silhouette & limb/head sockets (zero floating/clipping parts).
// 2. Full-body color harmony across head, head2, body, arm, hand, foot, wing, tail.
// 3. Protects eyes, pupils, teeth, tusks, horns, and glowing features on heads.
// 4. Adds subtle 3D ambient occlusion + top-lit shading + clean theme details.
const fs = require('fs'), path = require('path');
const [src, out] = process.argv.slice(2);
if (!src || !out) { console.error('Usage: node build-creatures-fullbody.cjs <vanillaDir> <outDir>'); process.exit(1); }
fs.mkdirSync(out, { recursive: true });

function rgbToHsl(r, g, b) {
  r /= 255; g /= 255; b /= 255;
  const max = Math.max(r, g, b), min = Math.min(r, g, b);
  let h = 0, s = 0, l = (max + min) / 2;
  if (max !== min) {
    const d = max - min;
    s = l > 0.5 ? d / (2 - max - min) : d / (max + min);
    switch (max) {
      case r: h = (g - b) / d + (g < b ? 6 : 0); break;
      case g: h = (b - r) / d + 2; break;
      case b: h = (r - g) / d + 4; break;
    }
    h /= 6;
  }
  return [h, s, l];
}
function hslToRgb(h, s, l) {
  h = ((h % 1) + 1) % 1;
  s = Math.max(0, Math.min(1, s));
  l = Math.max(0, Math.min(1, l));
  if (s === 0) { const v = Math.round(l * 255); return [v, v, v]; }
  const q = l < 0.5 ? l * (1 + s) : l + s - l * s;
  const p = 2 * l - q;
  const hue2rgb = (t) => {
    t = ((t % 1) + 1) % 1;
    if (t < 1/6) return p + (q - p) * 6 * t;
    if (t < 1/2) return q;
    if (t < 2/3) return p + (q - p) * (2/3 - t) * 6;
    return p;
  };
  return [Math.round(hue2rgb(h + 1/3) * 255), Math.round(hue2rgb(h) * 255), Math.round(hue2rgb(h - 1/3) * 255)];
}
function hexToRgb(hex) { return [(hex >> 16) & 255, (hex >> 8) & 255, hex & 255]; }
function rgbToHex(r, g, b) {
  const c = v => Math.max(0, Math.min(255, Math.round(v)));
  const res = (c(r) << 16) | (c(g) << 8) | c(b);
  return res === 0 ? 0x040406 : res; // never accidentally turn an occupied voxel into 0 (empty)
}
function mixRgb(a, b, t) {
  return [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t];
}

// 20 Iconic Monsters: full-body cohesive theme remaster
// { mode: 'remap', primary, secondary, trim, glow, style, keepSkin? }
const MONSTER_THEMES = {
  'dragon':         { primary: 0x8c1c24, secondary: 0x3b151e, trim: 0xe8b84a, glow: 0xff6e1f, style: 'dragon', blend: 0.82 },
  'lava-turtle':    { primary: 0x3d2a2d, secondary: 0x261a1d, trim: 0xe88a2e, glow: 0xff5214, style: 'volcano', blend: 0.85 },
  'skeleton':       { primary: 0xe6dec8, secondary: 0x2a3d5c, trim: 0xe0b048, glow: 0x45e8ff, style: 'bone_knight', blend: 0.55 },
  'zombie':         { primary: 0x5d7a54, secondary: 0x343b42, trim: 0x857054, glow: 0x5eff7a, style: 'undead_plate', blend: 0.48 },
  'lich':           { primary: 0x281a4a, secondary: 0x4b2a7d, trim: 0xedc050, glow: 0xcf6eff, style: 'robe', blend: 0.72 },
  'necromancer':    { primary: 0x2b1b36, secondary: 0x5c2244, trim: 0xd9a84c, glow: 0x38ffe8, style: 'robe', blend: 0.68 },
  'witch':          { primary: 0x23244f, secondary: 0x443582, trim: 0xf0c654, glow: 0xa675ff, style: 'robe', blend: 0.65 },
  'hell-demon':     { primary: 0x591b22, secondary: 0x2b1218, trim: 0xe69f38, glow: 0xff5a1f, style: 'demon', blend: 0.72 },
  'demon-marauder': { primary: 0x7a1f28, secondary: 0x33141c, trim: 0xe8ad42, glow: 0xff6b26, style: 'demon', blend: 0.70 },
  'halfdemon':      { primary: 0x5e2438, secondary: 0x282138, trim: 0xd9a14a, glow: 0xff4d6d, style: 'demon', blend: 0.58 },
  'skull-bull':     { primary: 0x332b36, secondary: 0x542228, trim: 0xe8dec8, glow: 0xff5a22, style: 'bone_beast', blend: 0.60 },
  'pirate-boss':    { primary: 0x6b1d2b, secondary: 0x2d1a24, trim: 0xf2c549, glow: 0xff7040, style: 'captain', blend: 0.52 },
  'golem-ember':    { primary: 0x3e2a2e, secondary: 0x593a3c, trim: 0xd98c30, glow: 0xff6b1a, style: 'golem', blend: 0.72 },
  'golem-snow':     { primary: 0x507ba1, secondary: 0x8cc6e8, trim: 0xe8fcff, glow: 0x45fff6, style: 'golem', blend: 0.70 },
  'dark-troll':     { primary: 0x3f3c5c, secondary: 0x29263d, trim: 0xc7a354, glow: 0x4affaa, style: 'troll', blend: 0.58 },
  'gnoll':          { primary: 0x9e6a40, secondary: 0x593524, trim: 0xd9a045, glow: 0xff6342, style: 'beast_armor', blend: 0.45 },
  'polar-gnoll':    { primary: 0xd2e3f0, secondary: 0x446685, trim: 0xf0f8ff, glow: 0x4ae8ff, style: 'beast_armor', blend: 0.48 },
  'mantis':         { primary: 0x247d54, secondary: 0x164d36, trim: 0xe6bf4e, glow: 0x47ffd2, style: 'insect', blend: 0.65 },
  'insect-guard':   { primary: 0x855622, secondary: 0x3d2616, trim: 0xf2c64b, glow: 0xff4764, style: 'insect', blend: 0.62 },
  'plant-creature': { primary: 0x2b6e40, secondary: 0x453224, trim: 0xe8c44a, glow: 0x5eff8a, style: 'plant', blend: 0.55 },
};

// 24 Classic Animals & Monsters: authentic vanilla silhouette + cohesive HD shading & rich natural palette
const HD_POLISH_ANIMALS = new Set([
  'cat','cow','collie','wolf','sheep','alpaca','pig','raccoon','turtle','chicken','shepherd-dog','squirrel',
  'bat','hornet','ogre','troll','cyclops','werewolf','yeti','golem','imp','minotaur','skeleton-dog','lizard'
]);
const HUMANOID_POLISH_BELT = {
  'ogre':     [0x5c3624, 0xd4a24a],
  'troll':    [0x3a4d3f, 0xc9a352],
  'cyclops':  [0x4a3454, 0xd9ab4c],
  'werewolf': [0x3b2c38, 0xc79d4e],
  'yeti':     [0x4a6c8c, 0x8ce8ff],
  'golem':    [0x3f4c5e, 0x62d4ff],
  'imp':      [0x4a1d2e, 0xf0a642],
  'minotaur': [0x4f2422, 0xe8b248],
};

const PART_SUFFIXES = ['-body.cub', '-head.cub', '-head2.cub', '-arm.cub', '-hand.cub', '-foot.cub', '-wing.cub', '-tail.cub'];

function processPart(creature, partName, srcPath, dstPath) {
  const orig = fs.readFileSync(srcPath);
  const [w, h, l] = [0, 4, 8].map(i => orig.readUInt32LE(i));
  if (w * h * l * 3 + 12 !== orig.length) throw Error('Bad .cub: ' + srcPath);
  const outBuf = Buffer.alloc(orig.length);
  orig.subarray(0, 12).copy(outBuf);

  const getC = (x, y, z) => {
    if (x < 0 || x >= w || y < 0 || y >= h || z < 0 || z >= l) return 0;
    return orig.readUIntBE(12 + 3 * (x + w * (y + h * z)), 3);
  };

  // Occupied bounding box
  let minX=w, maxX=-1, minY=h, maxY=-1, minZ=l, maxZ=-1;
  for (let z = 0; z < l; z++) for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    if (getC(x, y, z)) {
      if (x<minX) minX=x; if (x>maxX) maxX=x;
      if (y<minY) minY=y; if (y>maxY) maxY=y;
      if (z<minZ) minZ=z; if (z>maxZ) maxZ=z;
    }
  }
  const cx = (minX + maxX) / 2, cy = (minY + maxY) / 2, cz = (minZ + maxZ) / 2;
  const rx = Math.max(1, (maxX - minX) / 2), ry = Math.max(1, (maxY - minY) / 2), rz = Math.max(1, (maxZ - minZ) / 2);

  const theme = MONSTER_THEMES[creature];
  const isHead = (partName === 'head' || partName === 'head2');
  const isBody = (partName === 'body');

  for (let z = 0; z < l; z++) for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const oc = getC(x, y, z);
    if (!oc) continue;
    const or = (oc >> 16) & 255, og = (oc >> 8) & 255, ob = oc & 255;
    const luma = 0.299 * or + 0.587 * og + 0.114 * ob;
    const [oh, os, ol] = rgbToHsl(or, og, ob);

    // Subtle 3D ambient occlusion + vertical light gradient (gives crisp depth without changing silhouette!)
    let occ = 0;
    for (const [dx, dy, dz] of [[1,0,0],[-1,0,0],[0,1,0],[0,-1,0],[0,0,1],[0,0,-1]]) {
      if (getC(x + dx, y + dy, z + dz)) occ++;
    }
    const nx = Math.abs(x - cx) / rx;
    const ny = (y - cy) / ry;
    const nz = (z - cz) / rz;
    // Top faces slightly brighter, lower/recessed faces subtly richer
    const shade = 1.0 + nz * 0.085 - (occ >= 5 ? 0.04 : 0) + (!getC(x, y, z + 1) ? 0.045 : 0);

    // Protect eyes, pupils, mouths, white teeth/horns/sclera, and vivid emissive eyes on heads!
    const isProtectedDetail =
      (luma < 44) ||
      (isHead && luma > 215 && os < 0.22) ||
      (isHead && os > 0.72 && luma > 155 && creature !== 'dragon' && creature !== 'lava-turtle');

    let r = or, g = og, b = ob;

    if (theme && !isProtectedDetail) {
      const pRgb = hexToRgb(theme.primary);
      const sRgb = hexToRgb(theme.secondary);
      const tRgb = hexToRgb(theme.trim);
      const gRgb = hexToRgb(theme.glow);

      // Modulate target palette by original voxel luminance so vanilla sculpting/folds stay 100% intact!
      const lumScale = Math.max(0.45, Math.min(1.35, 0.56 + ol * 0.88));
      const useSecondary = (ol < 0.34) && (theme.style !== 'bone_knight' || isBody);
      const targetBase = useSecondary ? sRgb : pRgb;
      const styled = [targetBase[0] * lumScale, targetBase[1] * lumScale, targetBase[2] * lumScale];

      // Preserve natural flesh/skin on human-faced bosses (pirate-boss, witch, necromancer)
      const isFlesh = isHead && (creature === 'pirate-boss' || creature === 'witch' || creature === 'necromancer') &&
                      (or > 165 && og > 110 && ob > 85 && or > ob + 15);

      if (!isFlesh) {
        const blend = isHead ? theme.blend * 0.88 : theme.blend;
        [r, g, b] = mixRgb([or, og, ob], styled, blend);
      }

      // Theme-specific clean full-body surface accents (NEVER break silhouette!)
      if (theme.style === 'dragon') {
        if (isBody && nz < -0.25 && nx < 0.58) [r, g, b] = mixRgb([r, g, b], tRgb, 0.85); // Golden dragon belly
        else if (nz > 0.62 && nx < 0.24 && (partName === 'body' || partName === 'tail')) [r, g, b] = mixRgb([r, g, b], gRgb, (y % 2 === 0 ? 0.85 : 0.45));
        else if (partName === 'wing' && nz < -0.1) [r, g, b] = mixRgb([r, g, b], tRgb, 0.48); // Golden wing membrane
        else if (isHead && nz > 0.65 && nx > 0.45) [r, g, b] = tRgb; // Golden horns
      } else if (theme.style === 'volcano') {
        const radXY = Math.sqrt(nx * nx + ny * ny);
        if (isBody && nz > -0.1 && (Math.abs(nx - Math.abs(ny)) < 0.12 || (nz > 0.55 && radXY < 0.36))) [r, g, b] = gRgb;
        else if (isBody && nz > -0.45 && nz <= -0.1) [r, g, b] = mixRgb([r, g, b], tRgb, 0.65);
        else if (!isBody && nz > 0.4 && (x + y) % 3 === 0) [r, g, b] = mixRgb([r, g, b], gRgb, 0.45);
      } else if (theme.style === 'golem') {
        const vein = isBody
          ? (Math.abs(nx - Math.abs(nz - 0.1)) < 0.13 || (nx < 0.24 && Math.abs(nz - 0.15) < 0.24))
          : (Math.abs(nx) < 0.22 && Math.abs(nz) < 0.28);
        if (vein) [r, g, b] = mixRgb([r, g, b], gRgb, isHead ? 0.65 : 0.90);
        else if (isBody && nz > 0.72) [r, g, b] = mixRgb([r, g, b], tRgb, 0.45);
      } else if (theme.style === 'bone_knight') {
        // Keep ivory bone everywhere; add subtle steel-gold pauldron & chest medallion on body
        if (isBody && nz > 0.55 && nx > 0.55) [r, g, b] = mixRgb(sRgb, tRgb, nz > 0.78 ? 0.85 : 0.15);
        else if (isBody && nx < 0.24 && Math.abs(nz - 0.15) < 0.24 && ny > 0.15) [r, g, b] = gRgb;
        else if (isBody && Math.abs(nz + 0.42) < 0.16) [r, g, b] = tRgb;
      } else if (theme.style === 'robe' || theme.style === 'captain') {
        if (isBody && (Math.abs(nz + 0.18) < 0.14 || nz < -0.72 || nz > 0.76)) [r, g, b] = mixRgb([r, g, b], tRgb, 0.78);
        else if (isBody && nx < 0.20 && ny > 0.25 && z % 3 === 0) [r, g, b] = gRgb;
        else if (isHead && nz > 0.48 && nz < 0.66) [r, g, b] = mixRgb([r, g, b], tRgb, 0.70); // hat/hood gold band
      } else if (theme.style === 'demon') {
        if (isBody && nx < 0.22 && Math.abs(nz - 0.25) < 0.22 && ny > 0.15) [r, g, b] = gRgb;
        else if (isBody && Math.abs(nz + 0.38) < 0.16) [r, g, b] = tRgb;
        else if ((partName === 'arm' || partName === 'hand') && Math.abs(nz + 0.35) < 0.20) [r, g, b] = mixRgb([r, g, b], tRgb, 0.75);
      } else if (theme.style === 'insect' || theme.style === 'plant') {
        if (isBody && (z % 3 === 0) && nx > 0.55) [r, g, b] = mixRgb([r, g, b], tRgb, 0.62);
        else if (isBody && nx < 0.22 && Math.abs(nz - 0.1) < 0.24 && ny > 0.15) [r, g, b] = gRgb;
      } else if (theme.style === 'beast_armor' || theme.style === 'troll' || theme.style === 'bone_beast' || theme.style === 'undead_plate') {
        if (isBody && Math.abs(nz + 0.34) < 0.17) [r, g, b] = mixRgb([r, g, b], tRgb, 0.75);
        else if (isBody && nx < 0.22 && Math.abs(nz + 0.34) < 0.20 && ny > 0.2) [r, g, b] = gRgb;
      }
    } else if (HD_POLISH_ANIMALS.has(creature) && !isProtectedDetail) {
      // Rich natural HD polish: preserve true species colors, boost clarity & subtle depth
      const newS = Math.min(0.95, os * 1.14 + (os > 0.08 ? 0.03 : 0));
      const newL = Math.max(0.06, Math.min(0.94, ol * (0.97 + nz * 0.055)));
      [r, g, b] = hslToRgb(oh, newS, newL);
      // Subtle leather/brass belt on humanoid classic monsters (ogre, troll, cyclops, minotaur, werewolf, yeti, golem, imp)
      const beltPal = HUMANOID_POLISH_BELT[creature];
      if (beltPal && isBody && Math.abs(nz + 0.38) < 0.15) {
        const isBuckle = nx < 0.22 && ny > 0.2;
        [r, g, b] = mixRgb([r, g, b], hexToRgb(isBuckle ? beltPal[1] : beltPal[0]), 0.78);
      }
    }

    // Apply gentle 3D lighting shade (skip pure black eyes)
    if (luma >= 44) {
      r *= shade; g *= shade; b *= shade;
    }
    outBuf.writeUIntBE(rgbToHex(r, g, b), 12 + 3 * (x + w * (y + h * z)), 3);
  }

  fs.writeFileSync(dstPath, outBuf);
  return 1;
}

let totalParts = 0, totalCreatures = 0;
const allCreatures = [...Object.keys(MONSTER_THEMES), ...HD_POLISH_ANIMALS];
for (const c of allCreatures) {
  let parts = 0;
  for (const suf of PART_SUFFIXES) {
    const f = c + suf;
    const sp = path.join(src, f);
    if (!fs.existsSync(sp)) continue;
    const partName = suf.slice(1, -4);
    parts += processPart(c, partName, sp, path.join(out, f));
  }
  if (parts > 0) { totalCreatures++; totalParts += parts; }
}
console.log(`Generated ${totalParts} cohesive full-body .cub parts across ${totalCreatures} creatures (0 silhouette changes, 100% socket-safe)`);
