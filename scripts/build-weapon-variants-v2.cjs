// Generate 215 custom voxel weapon models for Cube World Steam.
// - 7 untouched weapon families (greataxe, greatmace, mace, fist, shield, crossbow, boomerang) x 5 tiers x 3 styles = 105
// - 2 mage bracelet families (gold-bracelet, silver-bracelet) x 5 tiers x 3 styles = 30
// - 8 core weapon families x 5 tiers x 2 NEW styles on slots random4 (Jade Dragon) & random6 (Solar Phoenix) = 80
// Strictly preserves original .cub header dimensions (w, h, l) and validates single connected geometry.
const fs = require('fs'), path = require('path');
const [src, out] = process.argv.slice(2);
if (!src || !out) { console.error('Usage: node build-weapon-variants-v2.cjs <srcSprites> <outDir>'); process.exit(1); }
fs.mkdirSync(out, { recursive: true });

// Palettes: [dark, edge, gem, gold, grip]
const PAL = [
  [0x1e3554, 0xc8fafa, 0x18e0d0, 0xe8b24c, 0x5c3a32], // 0: Frost Aegis
  [0x4d1f2b, 0xffd68a, 0xff5226, 0xf0a838, 0x512e2a], // 1: Ember Forge
  [0x2b204d, 0xe8dcff, 0xb86bff, 0xd9c2ff, 0x45324e], // 2: Astral Void
  [0x154238, 0xbefae0, 0x26e888, 0xeac156, 0x4a3b2c], // 3: Jade Dragon
  [0x592618, 0xfff0b3, 0xffaa1d, 0xffd24d, 0x4c2820], // 4: Solar Phoenix
];

function makeCanvas(filePath) {
  const raw = fs.readFileSync(filePath);
  const header = raw.subarray(0, 12);
  const [w, h, l] = [0, 4, 8].map(i => header.readUInt32LE(i));
  if (w * h * l * 3 + 12 !== raw.length) throw Error('Bad .cub size: ' + filePath);
  const b = Buffer.alloc(raw.length);
  header.copy(b);
  const set = (x, y, z, c) => {
    x = Math.round(x); y = Math.round(y); z = Math.round(z);
    if (x >= 0 && x < w && y >= 0 && y < h && z >= 0 && z < l)
      b.writeUIntBE(c, 12 + 3 * (x + w * (y + h * z)), 3);
  };
  const box = (x0, x1, y0, y1, z0, z1, c) => {
    for (let z = Math.round(z0); z <= Math.round(z1); z++)
      for (let y = Math.round(y0); y <= Math.round(y1); y++)
        for (let x = Math.round(x0); x <= Math.round(x1); x++) set(x, y, z, c);
  };
  return { b, w, h, l, set, box };
}

function keepMainConnected(b, w, h, l, file) {
  const vox = new Set();
  for (let i = 12; i < b.length; i += 3) if (b.readUIntBE(i, 3)) vox.add((i - 12) / 3);
  if (!vox.size) throw Error('Empty model: ' + file);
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
  if (groups[0].length < 18) throw Error('Too sparse: ' + file + ' (' + groups[0].length + ')');
}

let count = 0;
const hashes = new Set();

// === PART 1: 7 NEW WEAPON FAMILIES (slots 2, 8, 10 -> styles 0, 1, 2) ===
const newWeapons = ['iron-greataxe', 'iron-greatmace', 'iron-mace', 'iron-fist', 'iron-shield', 'wood-crossbow', 'wood-boomerang'];
for (const type of newWeapons) {
  for (let lv = 1; lv <= 5; lv++) {
    for (const [style, slot] of [2, 8, 10].entries()) {
      const file = `${type}${lv}-random${slot}.cub`;
      const srcPath = path.join(src, file);
      if (!fs.existsSync(srcPath)) continue;
      const { b, w, h, l, set, box } = makeCanvas(srcPath);
      const [dark, edge, gem, gold, grip] = PAL[style];
      const cx = Math.floor(w / 2), cy = Math.floor(h / 2), cz = Math.floor(l / 2);

      if (type === 'iron-greataxe') {
        // Long ornate shaft + massive double-bit / halberd / winged reaper head
        for (let z = 0; z < l; z++) {
          const isWrap = z < 9 ? (z % 2 === 0 ? grip : dark) : (z % 6 === 0 ? gold : grip);
          box(cx - 1, cx + 1, cy, cy, z, z, !z ? gem : isWrap);
        }
        // Pommel & collar
        box(cx - 1, cx + 1, cy - 1, cy + 1, 0, 1, gold);
        set(cx, cy, 0, gem);
        const headCenter = l - 8;
        const maxY = Math.min(cy, h - 1 - cy);
        for (let z = headCenter - 7; z < l; z++) {
          const dz = Math.abs(z - headCenter);
          for (let j = -maxY; j <= maxY; j++) {
            const aj = Math.abs(j);
            let span;
            if (style === 0) span = 2 + Math.floor(aj * 0.65); // Double-crescent bearded cleaver
            else if (style === 1) span = j >= 0 ? 2 + Math.floor(aj * 0.72) : (aj <= 4 ? 1 : 0); // Halberd + rear spike
            else span = 5 - Math.floor(aj * 0.32) + (aj >= maxY - 1 ? 1 : 0); // Winged reaper
            if (dz <= span) {
              const isEdge = aj >= maxY - 1 || (style === 1 && j < 0 && aj >= 3);
              const isTrim = dz === span;
              const isCore = aj <= 2 && dz <= 2;
              const col = isEdge ? edge : isCore ? gem : isTrim ? gold : dark;
              const th = aj <= 2 ? 1 : 0;
              box(cx - th, cx + th, cy + j, cy + j, z, z, col);
            }
          }
        }
        // Top spear tip + tier runes along shaft
        for (let z = l - 4; z < l; z++) {
          const r = l - 1 - z;
          box(cx, cx, cy - Math.min(r, 1), cy + Math.min(r, 1), z, z, z === l - 1 ? edge : gold);
        }
        for (let n = 0; n < lv; n++) set(cx, cy, 2 + n * 2, n % 2 ? gem : gold);
      } else if (type === 'iron-greatmace' || type === 'iron-mace') {
        const isGreat = type === 'iron-greatmace';
        const headBot = isGreat ? l - 11 : l - 9;
        const headMid = Math.floor((headBot + l - 2) / 2);
        const rad = Math.min(cx, cy, isGreat ? 5 : 4);
        // Shaft + pommel
        for (let z = 0; z < l - 1; z++) {
          const c = z === 0 ? gem : (z < 6 ? (z % 2 ? grip : gold) : (z % 5 === 0 ? gold : grip));
          box(cx, cx, cy, cy, z, z, c);
          if (z < headBot && (z === 1 || z === headBot - 1)) box(cx - 1, cx + 1, cy - 1, cy + 1, z, z, gold);
        }
        // 3D sculpted mace head
        for (let z = headBot; z < l; z++) {
          const dz = Math.abs(z - headMid);
          for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
            const dx = Math.abs(x - cx), dy = Math.abs(y - cy);
            let hit = false, col = dark;
            if (style === 0) {
              // Paladin 4-way flanged mace
              const flange = (dx <= 1 && dy <= rad) || (dy <= 1 && dx <= rad);
              const core = dx <= 2 && dy <= 2;
              if ((flange && dz <= 4 - Math.floor(Math.max(dx, dy) * 0.4)) || (core && dz <= 4)) {
                hit = true;
                col = (dx === rad || dy === rad) ? edge : (dz <= 1 && (dx <= 1 || dy <= 1)) ? gem : (dz >= 3 ? gold : dark);
              }
            } else if (style === 1) {
              // Heavy Anvil Warhammer (wide along X or Y)
              const wideY = h >= w;
              const u = wideY ? dy : dx, v = wideY ? dx : dy;
              if (u <= rad && v <= Math.min(2, rad - 1) && dz <= 3) {
                hit = true;
                col = (u >= rad - 1) ? (dz === 0 ? edge : gold) : (u <= 1 && dz <= 1 ? gem : dark);
              }
            } else {
              // Astral Spiked Star-Maul
              const dist = Math.sqrt(dx * dx + dy * dy + dz * dz);
              const spike = (dx === 0 && dy === 0 && dz <= 5) || (dy === 0 && dz === 0 && dx <= rad) || (dx === 0 && dz === 0 && dy <= rad);
              if (dist <= rad * 0.78 || spike) {
                hit = true;
                col = spike && Math.max(dx, dy, dz) >= rad - 1 ? edge : dist <= rad * 0.45 ? gem : (Math.abs(dz) === 2 ? gold : dark);
              }
            }
            if (hit) set(x, y, z, col);
          }
        }
        // Top finial spike & tier gems
        set(cx, cy, l - 1, edge);
        for (let n = 0; n < lv; n++) set(cx, cy, 2 + n * 2, n % 2 ? gold : gem);
      } else if (type === 'iron-fist') {
        // Grip at X=6..7, knuckles Y=2..8, thickness Z=1..5; blades extend to X=w-1
        const xBase = Math.min(6, w - 3);
        const y0 = 2, y1 = Math.min(h - 2, 8);
        const z0 = 1, z1 = Math.min(l - 2, 5);
        const zMid = Math.floor((z0 + z1) / 2);
        // Knuckle guard bridge
        box(xBase, xBase + 1, y0, y1, z0, z1, dark);
        box(xBase, xBase, y0, y1, z0, z0, gold);
        box(xBase, xBase, y0, y1, z1, z1, gold);
        set(xBase + 1, Math.floor((y0 + y1) / 2), zMid, gem);
        if (style === 0) {
          // Twin Cryo-Talon claws
          for (const y of [y0 + 1, y1 - 1]) {
            box(xBase + 1, w - 1, y, y, zMid, zMid, edge);
            set(xBase + 1, y, zMid, gem);
          }
          if (lv >= 3) box(xBase + 1, w - 1, Math.floor((y0 + y1) / 2), Math.floor((y0 + y1) / 2), zMid, zMid, edge);
        } else if (style === 1) {
          // Ember Katar-Fist (broad tapered central blade + brass guards)
          const ym = Math.floor((y0 + y1) / 2);
          box(xBase + 1, w - 2, ym - 1, ym + 1, zMid - 1, zMid + 1, dark);
          box(xBase + 1, w - 1, ym, ym, zMid, zMid, edge);
          set(xBase + 1, ym, zMid, gem);
          for (const y of [y0, y1]) set(xBase + 1, y, zMid, gold);
        } else {
          // Astral 3-Fang Claw Gauntlet
          for (const y of [y0, Math.floor((y0 + y1) / 2), y1]) {
            box(xBase + 1, w - 1, y, y, zMid, zMid, y === Math.floor((y0 + y1) / 2) ? gem : edge);
          }
        }
        // Tier stud gems along backplate
        for (let n = 0; n < Math.min(lv, y1 - y0 + 1); n++) set(xBase, y0 + n, zMid, n % 2 ? gold : gem);
      } else if (type === 'iron-shield') {
        // Shield plate in X x Z, thickness in Y (0..h-1); Y=h-1 is embossed front
        for (let z = 0; z < l; z++) {
          let taper = 0;
          if (style === 0) taper = z < 4 ? Math.ceil((4 - z) * 0.9) : 0; // Heater/kite shield
          else if (style === 1) taper = z < 3 ? 3 - z : (z === l - 1 ? 0 : (z === l - 2 ? 1 : 0)); // Battlement bulwark
          else taper = z < 3 ? 3 - z : (z > l - 4 ? z - (l - 4) : 0); // Hexagonal citadel
          const xMin = taper, xMax = w - 1 - taper;
          for (let x = xMin; x <= xMax; x++) {
            const isRim = x === xMin || x === xMax || z === 0 || z === l - 1;
            const dx = Math.abs(x - (w - 1) / 2), dz = Math.abs(z - (l - 1) / 2);
            const isCross = dx < 1.1 || dz < 1.1;
            const isDiamond = dx + dz <= 2.6 + lv * 0.25;
            for (let y = 0; y < h; y++) {
              let col = dark;
              if (isRim) col = (y === h - 1 && (z === 0 || z === l - 1)) ? edge : gold;
              else if (y === h - 1) {
                if (dx + dz <= 1.6) col = gem;
                else if (style === 0 && isDiamond) col = edge;
                else if (style === 1 && isCross) col = gold;
                else if (style === 2 && Math.abs(dx - dz) < 1.0 && dx < 4) col = edge;
              }
              set(x, y, z, col);
            }
          }
        }
      } else if (type === 'wood-crossbow') {
        // Stock along Y (0..h-1) at Z=cz-1..cz, bow limbs spanning Z=2..l-3
        const zRail = Math.floor(l / 2);
        const yGrip = Math.floor(h * 0.45);
        // Stock & rail
        for (let y = 0; y < h; y++) {
          const c = y < 4 ? gold : (y % 4 === 0 ? dark : grip);
          box(cx - 1, cx + 1, y, y, zRail - 1, zRail, c);
        }
        // Loaded energy bolt along top of rail
        const boltX = Math.min(w - 1, cx + 1);
        for (let y = 3; y < h; y++) set(boltX, y, zRail, y >= h - 2 ? edge : (y === 3 ? gold : gem));
        // Bowstring at yGrip
        for (let z = 3; z <= l - 4; z++) set(cx, yGrip, z, edge);
        // Curved prod limbs
        for (let z = 2; z <= l - 3; z++) {
          const a = Math.abs((z - zRail) / (l / 2 - 2));
          let y = Math.round(2 + (h - 5) * (1 - a * a * 0.72));
          if (style === 1) y = Math.min(h - 2, y + (a > 0.7 ? 1 : 0));
          if (style === 2) y = Math.max(1, y - Math.round(Math.sin(a * Math.PI) * 1.5));
          const limbCol = a > 0.85 ? gold : a < 0.25 ? gem : dark;
          box(cx - 1, cx + 1, y, y + 1, z, z, limbCol);
          if (lv >= 3 && a > 0.45 && a < 0.65) set(cx, y + 2, z, gold);
        }
        // Tier gold studs on stock
        for (let n = 0; n < lv; n++) set(cx, 1 + n * 2, zRail - 1, n % 2 ? gem : gold);
      } else if (type === 'wood-boomerang') {
        // Curved glaive / tri-wing / chakram in YZ plane (thickness along X)
        for (let z = 0; z < l; z++) for (let y = 0; y < h; y++) {
          const ny = (y - (h - 1) / 2) / ((h - 1) / 2);
          const nz = (z - (l - 1) / 2) / ((l - 1) / 2);
          const r = Math.sqrt(ny * ny + nz * nz);
          const ang = Math.atan2(nz, ny);
          let hit = false, isEdge = false, isCore = false;
          if (style === 0) {
            // Sweeping twin-fang crescent boomerang
            const dArc = Math.abs(r - 0.72);
            if (dArc < 0.22 && ny < 0.45) { hit = true; isEdge = dArc > 0.14 || ny > 0.3; isCore = Math.abs(nz) < 0.18; }
          } else if (style === 1) {
            // 3-Winged Phoenix Glaive
            const wing = Math.cos(3 * ang);
            if (r < 0.28 || (r <= 0.94 && wing > 0.42)) { hit = true; isEdge = r > 0.74; isCore = r < 0.24; }
          } else {
            // Astral Razor Chakram (3/4 ring with twin tips)
            const dArc = Math.abs(r - 0.75);
            if (dArc < 0.19 && !(ny > 0.35 && Math.abs(nz) < 0.45)) { hit = true; isEdge = r > 0.84; isCore = dArc < 0.06 && (Math.abs(ny) < 0.2 || Math.abs(nz) < 0.2); }
          }
          if (hit) {
            const col = isCore ? gem : isEdge ? edge : ((y + z + lv) % 5 === 0 ? gold : dark);
            for (let x = 0; x < w; x++) set(x, y, z, (x === 0 || x === w - 1) && isEdge ? edge : col);
          }
        }
      }

      keepMainConnected(b, w, h, l, file);
      hashes.add(file + ':' + b.toString('base64'));
      fs.writeFileSync(path.join(out, file), b);
      count++;
    }
  }
}

// === PART 2: MAGE BRACELETS (gold-bracelet, silver-bracelet; slots 2, 4, 5 -> styles 0, 1, 2) ===
for (const type of ['gold-bracelet', 'silver-bracelet']) {
  for (let lv = 1; lv <= 5; lv++) {
    for (const [style, slot] of [2, 4, 5].entries()) {
      const file = `${type}${lv}-random${slot}.cub`;
      const srcPath = path.join(src, file);
      if (!fs.existsSync(srcPath)) continue;
      const { b, w, h, l, set } = makeCanvas(srcPath);
      const [dark, edge, gem, gold] = PAL[style];
      const metal = type.startsWith('gold') ? gold : edge;
      const rOuter = (Math.min(w, l) - 1) / 2;
      const rInner = Math.max(1.8, rOuter - 2.2);
      const mx = (w - 1) / 2, mz = (l - 1) / 2;
      for (let y = 0; y < h; y++) for (let z = 0; z < l; z++) for (let x = 0; x < w; x++) {
        const dx = x - mx, dz = z - mz;
        const r = Math.sqrt(dx * dx + dz * dz);
        if (r <= rOuter + 0.15 && r >= rInner) {
          const isRim = y === 0 || y === h - 1;
          const isCardinal = Math.abs(dx) < 1.1 || Math.abs(dz) < 1.1;
          const isDiag = Math.abs(Math.abs(dx) - Math.abs(dz)) < 1.0;
          let col = isRim ? metal : dark;
          if (!isRim && style === 0 && isCardinal) col = gem;
          else if (style === 1 && isCardinal && r >= rOuter - 1.1) col = gem;
          else if (style === 2 && isDiag) col = gem;
          if (lv >= 4 && isRim && isCardinal) col = gem;
          set(x, y, z, col);
        }
      }
      keepMainConnected(b, w, h, l, file);
      fs.writeFileSync(path.join(out, file), b);
      count++;
    }
  }
}

// === PART 3: 2 BRAND-NEW THEMES (Jade Dragon = slot 4, Solar Phoenix = slot 6) ON CORE 8 WEAPONS ===
const coreTypes = ['iron-dagger', 'iron-sword', 'iron-greatsword', 'iron-longsword', 'iron-axe', 'wood-bow', 'wood-staff', 'wood-wand'];
for (const type of coreTypes) {
  for (let lv = 1; lv <= 5; lv++) {
    for (const [idx, slot] of [4, 6].entries()) {
      const style = 3 + idx; // 3=Jade Dragon, 4=Solar Phoenix
      const file = `${type}${lv}-random${slot}.cub`;
      const srcPath = path.join(src, file);
      if (!fs.existsSync(srcPath)) continue;
      const { b, w, h, l, set } = makeCanvas(srcPath);
      const [dark, edge, gem, gold, grip] = PAL[style];
      const mid = Math.floor(h / 2), cx = Math.floor(w / 2);
      const put = (y, z, c, thick = 0) => {
        for (let x = Math.max(0, cx - thick); x <= Math.min(w - 1, cx + thick); x++) set(x, y, z, c);
      };
      for (let z = 0; z < l; z++) {
        if (type === 'wood-bow') {
          const a = Math.abs(2 * z / (l - 1) - 1), tip = a > 0.8;
          const wave = idx === 0 ? Math.round(Math.sin(a * 6) * 0.8) : Math.round(Math.cos(a * 3) * 0.7);
          const y = Math.max(2, Math.min(h - 3, 1 + Math.round((h - 4) * (1 - a * a * 0.9)) + wave));
          put(1, z, edge);
          for (let j = 0; j <= (tip ? 2 : 1); j++) put(y + j, z, tip ? gold : a < 0.2 ? grip : j ? dark : gem, a < 0.2 ? 1 : 0);
          if (a > 0.35 && a < 0.65) put(y + 2, z, lv >= 3 ? gem : gold);
          continue;
        }
        const guard = type === 'iron-greatsword' ? 8 : type === 'iron-longsword' ? 7 : 6;
        if (type.startsWith('wood-')) {
          const d = l - 1 - z, r = Math.min(mid - 1, 3);
          if (d > 2 * r) put(mid, z, z % 5 === 0 ? gold : (z % 5 === 2 ? gem : dark), 1);
          else {
            // Jade Lotus Ring (idx 0) or Solar Halo Sunburst (idx 1)
            const span = idx === 0 ? Math.min(r, Math.round(r * Math.sin(Math.PI * (d + 0.5) / (2 * r + 1)))) : Math.min(r, 1 + Math.abs(d - r));
            for (let j = -span; j <= span; j++) {
              if (Math.abs(j) === span) put(mid + j, z, gold);
              else if (Math.abs(j) === 0 && d === r) put(mid + j, z, edge, 1);
              else put(mid + j, z, (d + Math.abs(j)) % 2 === 0 ? gem : dark, Math.abs(j) < 2 ? 1 : 0);
            }
          }
          continue;
        }
        if (type === 'iron-axe') {
          put(mid, z, z % 4 === 0 ? gold : grip, 1);
          const d = Math.abs(l - 7 - z);
          for (let j = -7; j <= 7; j++) {
            const rad = idx === 0 ? (j < 0 ? 2 : 3 + Math.floor(j * 0.55)) : (4 - Math.floor(Math.abs(j) * 0.35) + (Math.abs(j) >= 6 ? 1 : 0));
            if (d <= rad) put(mid + j, z, Math.abs(j) >= 6 ? edge : d === rad ? gold : j === 0 ? gem : dark, Math.abs(j) < 4 ? 1 : 0);
          }
          continue;
        }
        if (z < guard) { put(mid, z, !z ? gem : z % 2 ? grip : gold, 1); continue; }
        if (z === guard) {
          for (let j = 1 - mid; j < mid; j++) {
            put(mid + j, z, j ? gold : gem, 1);
            if (Math.abs(j) === mid - 1) put(mid + j, z + (idx === 0 ? 1 : 2), edge);
          }
          continue;
        }
        const t = (z - guard) / Math.max(1, l - 1 - guard), d = l - 1 - z;
        const wave = idx === 0 ? Math.round(Math.sin(t * Math.PI * 3) * 0.9) : 0; // Flamberge Jade wave vs Solar Sun-blade
        let rad = Math.min(d, mid - 1 - Math.abs(wave), idx === 0 ? 1 + Number(t < 0.35) : 1 + Number(t > 0.2 && t < 0.75));
        if (type === 'iron-greatsword') rad = Math.min(rad + 1, d);
        for (let j = -rad; j <= rad; j++) {
          const isEdge = Math.abs(j) === rad;
          const isCenter = j === 0 && (z % 4 === 0 || idx === 1);
          put(mid + wave + j, z, isEdge ? edge : isCenter ? gem : dark, j === 0 && d > 1 ? 1 : 0);
        }
      }
      if (type === 'wood-bow') {
        for (let n = 0; n < lv; n++) put(h - 3, Math.floor(l / 2) - 2 + n, gold, 1);
      } else {
        for (let n = 0; n < lv; n++) put(mid, n + 1, n % 2 ? gem : gold, 1);
      }
      keepMainConnected(b, w, h, l, file);
      fs.writeFileSync(path.join(out, file), b);
      count++;
    }
  }
}

console.log(`${count} custom weapon models generated & verified`);
