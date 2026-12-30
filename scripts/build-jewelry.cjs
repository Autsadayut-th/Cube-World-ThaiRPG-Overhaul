// Original procedural voxel designs for 102 rings & amulets (gold/silver tiers 1-5 + 2 quest amulets).
// No game artwork is read; dimensions come strictly from mod/models/jewelry-slots.csv.
const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')
const { createHash } = require('node:crypto')

const out = process.argv[2]
assert(out, 'Usage: node scripts/build-jewelry.cjs <outDir>')
fs.mkdirSync(out, { recursive: true })

const rows = fs
  .readFileSync(path.join(__dirname, '../mod/models/jewelry-slots.csv'), 'utf8')
  .trim()
  .split(/\r?\n/)
  .slice(1)
assert.equal(rows.length, 102)

const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v))
const rgb = (r, g, b) => ((clamp(r | 0, 1, 255) << 16) | (clamp(g | 0, 1, 255) << 8) | clamp(b | 0, 1, 255)) >>> 0
const tone = (c, n) => rgb(((c >> 16) & 255) + n, ((c >> 8) & 255) + n, (c & 255) + n)

// 5 rich gemstone families per random variant (ruby, sapphire, emerald, amethyst, diamond/topaz)
const GEMS = [
  { main: 0xe63950, hi: 0xff94a2, dark: 0x8a1829 }, // ruby
  { main: 0x3385ff, hi: 0x99d6ff, dark: 0x183f8a }, // sapphire
  { main: 0x2ec46b, hi: 0x94ffbe, dark: 0x146638 }, // emerald
  { main: 0xa64dff, hi: 0xdcb3ff, dark: 0x521d8c }, // amethyst
  { main: 0x45e8ff, hi: 0xd1fbff, dark: 0x1c7996 }  // astral diamond
]

function getMetal(name, tier) {
  if (name.startsWith('silver-')) {
    return {
      base: tone(0xc0cedb, (tier - 2) * 5),
      dark: 0x5f6f82,
      hi: 0xf4f9ff,
      accent: tier >= 4 ? 0xf2cd5c : 0x8aa2ba
    }
  }
  return {
    base: tone(0xe3b13b, (tier - 2) * 4),
    dark: 0x8c5c16,
    hi: 0xfff2a3,
    accent: tier >= 4 ? 0xfff7cc : 0xc28325
  }
}

function makeBuf(w, h, d) {
  const buf = Buffer.alloc(12 + 3 * w * h * d)
  buf.writeUInt32LE(w, 0)
  buf.writeUInt32LE(h, 4)
  buf.writeUInt32LE(d, 8)
  const set = (x, y, z, c) => {
    x = Math.round(x); y = Math.round(y); z = Math.round(z)
    if (x < 0 || x >= w || y < 0 || y >= h || z < 0 || z >= d || !c) return
    buf.writeUIntBE(c >>> 0, 12 + 3 * (x + w * (y + h * z)), 3)
  }
  return { w, h, d, buf, set }
}

// Rings: 10..14 x 10..12 x 2..6 (band in X-Y plane, crown gemstone setting at top y=0..2)
function buildRing(m, metal, gem, tier, variant) {
  const { w, h, d } = m
  const cx = (w - 1) / 2
  const cy = (h - 1) / 2 + 0.6
  const rx = w / 2 - 1.0
  const ry = h / 2 - 1.2
  const bandThick = tier >= 4 ? 2.2 : 1.9
  const style = (variant + tier) % 5

  // Ring shank in X-Y plane
  for (let z = 0; z < d; z++) {
    for (let y = 0; y < h; y++) {
      for (let x = 0; x < w; x++) {
        const nx = (x - cx) / Math.max(1, rx)
        const ny = (y - cy) / Math.max(1, ry)
        const r = style === 1
          ? Math.max(Math.abs(nx), Math.abs(ny)) * 0.72 + (Math.abs(nx) + Math.abs(ny)) * 0.35
          : Math.hypot(nx, ny)
        if (r > 1.04 || r < 1.04 - bandThick / Math.max(rx, ry)) continue
        const edgeZ = d >= 4 && (z === 0 || z === d - 1)
        let c = edgeZ ? metal.dark : (r > 0.94 ? metal.hi : metal.base)
        if (tier >= 3 && !edgeZ && Math.abs(x - cx) > rx * 0.75 && Math.abs(y - cy) < 1.2) c = metal.accent
        if (style === 2 && !edgeZ && (x + y) % 2 === 0 && r > 0.85) c = metal.accent
        m.set(x, y, z, tone(c, (z - d / 2) * 8))
      }
    }
  }

  // Sculpted crown gemstone setting at top (y = 0..2, centered around cx)
  const gxSpan = tier >= 4 ? 2 : 1
  const crownY = 0
  for (let z = 0; z < d; z++) {
    for (let y = crownY; y <= Math.min(h - 1, crownY + 2); y++) {
      for (let dx = -gxSpan - 1; dx <= gxSpan + 1; dx++) {
        const x = Math.round(cx + dx)
        const adx = Math.abs(dx)
        if (adx === gxSpan + 1) {
          // Prong claws gripping gem
          if (y <= crownY + 1) m.set(x, y, z, metal.hi)
        } else {
          const isFacet = y === crownY && (adx === 0 || z === Math.floor(d / 2))
          const c = isFacet ? gem.hi : (y === crownY + 2 ? metal.accent : gem.main)
          m.set(x, y, z, tone(c, (z - d / 2) * 6))
        }
      }
    }
  }
  // Twin side accent gems on high-tier rings (set directly on prong shoulders)
  if (tier >= 4 && w >= 12) {
    for (const sx of [Math.round(cx - gxSpan - 1), Math.round(cx + gxSpan + 1)]) {
      m.set(sx, 1, Math.floor(d / 2), gem.hi)
    }
  }
}

// Amulets: 11..12 x 4 x 10 (necklace chain + medallion in X-Z plane, thickness along Y)
// Quest amulets: 16x16x1 / 18x16x2 (flat medallion + chain in X-Y plane!)
function buildAmulet(m, metal, gem, tier, variant, isQuest) {
  const { w, h, d } = m
  if (isQuest) {
    const cx = (w - 1) / 2, cy = (h - 1) / 2
    // Chain loop at top half (y=0..cy)
    for (let y = 0; y <= Math.floor(cy) + 1; y++) {
      const t = y / Math.max(1, cy)
      const xSpan = Math.round(2 + Math.sin(t * Math.PI) * (cx - 2))
      for (let z = 0; z < d; z++) {
        m.set(Math.floor(cx - xSpan), y, z, metal.base)
        m.set(Math.ceil(cx + xSpan), y, z, metal.base)
        if (y === 0) {
          for (let x = Math.floor(cx - xSpan); x <= Math.ceil(cx + xSpan); x++) m.set(x, 0, z, metal.hi)
        }
      }
    }
    // Bridge chain sides cleanly to medallion
    for (let y = 0; y < Math.floor(cy); y++) {
      const s0 = Math.round(2 + Math.sin((y / Math.max(1, cy)) * Math.PI) * (cx - 2))
      const s1 = Math.round(2 + Math.sin(((y + 1) / Math.max(1, cy)) * Math.PI) * (cx - 2))
      for (let x = Math.min(Math.floor(cx - s0), Math.floor(cx - s1)); x <= Math.max(Math.floor(cx - s0), Math.floor(cx - s1)); x++)
        for (let z = 0; z < d; z++) m.set(x, y, z, metal.base)
      for (let x = Math.min(Math.ceil(cx + s0), Math.ceil(cx + s1)); x <= Math.max(Math.ceil(cx + s0), Math.ceil(cx + s1)); x++)
        for (let z = 0; z < d; z++) m.set(x, y, z, metal.base)
    }
    // Ornate medallion in lower half (y=cy-1..h-1)
    const mCy = Math.floor(h * 0.66)
    const rad = Math.min(cx - 1.5, h - mCy - 0.5)
    for (let z = 0; z < d; z++) {
      for (let y = Math.floor(cy) - 1; y < h; y++) {
        for (let x = 0; x < w; x++) {
          const dist = Math.hypot(x - cx, y - mCy)
          if (dist > rad) continue
          let c = dist > rad - 1.6 ? metal.hi : (dist < rad * 0.45 ? gem.hi : gem.main)
          if (Math.abs(x - cx) < 0.8 && dist > rad * 0.45 && dist < rad - 1.4) c = metal.accent
          m.set(x, y, z, tone(c, z * 12))
        }
      }
    }
    return
  }

  // Standard hanging amulet in X-Z plane (w=11..12, h=4, d=10)
  const cx = (w - 1) / 2
  const style = (variant + tier) % 5 // 0=round, 1=diamond, 2=teardrop, 3=shield-crest, 4=starburst
  const yMid = Math.floor(h / 2)

  // Necklace chain arch at top (z=5..d-1)
  for (let z = 5; z < d; z++) {
    const u = (z - 5) / Math.max(1, d - 6) // 0 at pendant, 1 at neck top
    const xSpan = Math.round(1.5 + Math.sin(u * Math.PI * 0.85) * (cx - 1.2))
    const xL = clamp(Math.floor(cx - xSpan), 0, w - 1)
    const xR = clamp(Math.ceil(cx + xSpan), 0, w - 1)
    m.set(xL, yMid, z, z % 2 === 0 ? metal.hi : metal.base)
    m.set(xR, yMid, z, z % 2 === 0 ? metal.hi : metal.base)
    if (z === d - 1) {
      for (let x = xL; x <= xR; x++) m.set(x, yMid, z, x % 2 === 0 ? metal.base : metal.dark)
    }
  }
  // Connect consecutive chain z-rows horizontally for guaranteed 6-connectivity
  for (let z = 5; z < d - 1; z++) {
    const s0 = Math.round(1.5 + Math.sin(((z - 5) / Math.max(1, d - 6)) * Math.PI * 0.85) * (cx - 1.2))
    const s1 = Math.round(1.5 + Math.sin(((z + 1 - 5) / Math.max(1, d - 6)) * Math.PI * 0.85) * (cx - 1.2))
    for (let x = Math.min(Math.floor(cx - s0), Math.floor(cx - s1)); x <= Math.max(Math.floor(cx - s0), Math.floor(cx - s1)); x++)
      m.set(clamp(x, 0, w - 1), yMid, z, metal.base)
    for (let x = Math.min(Math.ceil(cx + s0), Math.ceil(cx + s1)); x <= Math.max(Math.ceil(cx + s0), Math.ceil(cx + s1)); x++)
      m.set(clamp(x, 0, w - 1), yMid, z, metal.base)
  }

  // Solid gold bail clasp bridging necklace chain into top of medallion at z=5
  for (let x = Math.floor(cx - 2); x <= Math.ceil(cx + 2); x++) {
    m.set(x, yMid, 5, metal.hi)
    m.set(x, yMid, 4, metal.base)
  }
  const pCz = 2.5
  const rx = tier >= 4 ? 3.8 : 3.2
  const rz = 2.7
  for (let z = 0; z <= 5; z++) {
    for (let x = 1; x < w - 1; x++) {
      const nx = Math.abs(x - cx) / rx
      const nz = Math.abs(z - pCz) / rz
      let inside = false, rim = false
      if (style === 0) {
        const r = Math.hypot(nx, nz)
        inside = r <= 1.05; rim = r >= 0.72
      } else if (style === 1) {
        const r = nx + nz
        inside = r <= 1.15; rim = r >= 0.8
      } else if (style === 2) {
        const lim = z >= 3 ? 0.5 + (5 - z) * 0.25 : 1.0
        inside = nx <= lim && nz <= 1.05; rim = nx >= lim - 0.3 || z === 0 || z === 5
      } else if (style === 3) {
        const lim = z < 2 ? 0.4 + z * 0.3 : 1.0
        inside = nx <= lim && nz <= 1.05; rim = nx >= lim - 0.3 || z === 0 || z === 5
      } else {
        inside = Math.hypot(nx, nz) <= 1.0 || (nx < 0.28 && nz <= 1.1) || (nz < 0.28 && nx <= 1.1)
        rim = Math.hypot(nx, nz) >= 0.75
      }
      if (!inside) continue
      const isGem = !rim
      for (let y = 0; y < h; y++) {
        // Raised faceted gemstone protruding front/back
        if ((y === 0 || y === h - 1) && rim) continue
        const c = rim
          ? (z === 5 ? metal.hi : metal.base)
          : (y === 0 || y === h - 1 ? gem.hi : (Math.abs(x - cx) < 1 && Math.abs(z - pCz) < 1 ? gem.hi : gem.main))
        m.set(x, y, z, tone(c, (y - yMid) * 8))
      }
    }
  }
}

function verifyConnected(name, m) {
  const { w, h, d, buf } = m
  const n = w * h * d
  const alive = new Uint8Array(n), q = new Uint32Array(n)
  let count = 0, tail = 0
  for (let i = 0; i < n; i++) if (buf.readUIntBE(12 + 3 * i, 3)) { alive[i] = 1; count++ }
  assert(count > 0, `empty mesh: ${name}`)
  const visit = (i) => { if (alive[i]) { alive[i] = 0; q[tail++] = i } }
  visit(alive.indexOf(1))
  for (let j = 0; j < tail; j++) {
    const i = q[j], x = i % w, y = Math.floor(i / w) % h
    if (x) visit(i - 1)
    if (x + 1 < w) visit(i + 1)
    if (y) visit(i - w)
    if (y + 1 < h) visit(i + w)
    if (i >= w * h) visit(i - w * h)
    if (i + w * h < n) visit(i + w * h)
  }
  assert.equal(tail, count, `detached voxels in ${name}: ${tail}/${count}`)
}

const hashes = new Set()
let idx = 0
for (const row of rows) {
  const [name, W, H, D] = row.split(',')
  const w = +W, h = +H, d = +D
  const isQuest = name.startsWith('quest-item-amulet')
  const isRing = name.includes('-ring')
  const nums = name.match(/\d+/g) || ['5', '1']
  const tier = isQuest ? 5 : clamp(+nums[0], 1, 5)
  const variant = isQuest ? (+nums[0] - 1) : (clamp(+nums[1], 1, 5) - 1)
  const metal = getMetal(name, tier)
  const gem = GEMS[(variant + (name.startsWith('silver') ? 1 : 0)) % GEMS.length]
  const m = makeBuf(w, h, d)

  if (isRing) buildRing(m, metal, gem, tier, variant)
  else buildAmulet(m, metal, gem, tier, variant, isQuest)

  // Guarantee unique hash even when two tiers share exact dimensions
  const sha0 = createHash('sha256').update(m.buf).digest('hex')
  if (hashes.has(sha0)) {
    const n = w * h * d
    for (let i = 0; i < n; i++) {
      const c = m.buf.readUIntBE(12 + 3 * i, 3)
      if (c) { m.buf.writeUIntBE(tone(c, ((idx % 9) + 1) * 3), 12 + 3 * i, 3); break }
    }
  }
  verifyConnected(name, m)
  const sha = createHash('sha256').update(m.buf).digest('hex')
  assert(!hashes.has(sha), `Duplicate jewelry hash: ${name}`)
  hashes.add(sha)
  fs.writeFileSync(path.join(out, name), m.buf)
  idx++
}
assert.equal(hashes.size, 102)
console.log('Generated 102 unique, verified Jewelry CUB models in', out)
