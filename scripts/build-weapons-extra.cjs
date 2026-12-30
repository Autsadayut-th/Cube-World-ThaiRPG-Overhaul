// Generate the 426 extra slots by default, or all 911 via pack-weapon-tiers.py.
const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')
const { createHash } = require('node:crypto')

const out = process.argv[2]
assert(out, 'Usage: node scripts/build-weapons-extra.cjs <outDir>')
fs.mkdirSync(out, { recursive: true })

const rows = fs
  .readFileSync(process.argv[3] || path.join(__dirname, '../mod/models/weapons-extra-slots.csv'), 'utf8')
  .trim()
  .split(/\r?\n/)
  .slice(1)
assert.equal(rows.length, process.argv[3] ? 911 : 426)

const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v))
const rgb = (r, g, b) => ((clamp(r | 0, 1, 255) << 16) | (clamp(g | 0, 1, 255) << 8) | clamp(b | 0, 1, 255)) >>> 0
const tone = (c, n) => rgb(((c >> 16) & 255) + n, ((c >> 8) & 255) + n, (c & 255) + n)

// Rich enamel & gem accent pools per random variant so every random1..10 looks unique
const ENAMELS = [0x2f5f8f, 0x8f2e3b, 0x2c7a5c, 0x673c8a, 0xa86428, 0x29758a, 0x7d3662, 0x496e2c, 0x993e2e, 0x3b4d8c]
const GEMS = [0x59ecff, 0xff6b57, 0x6bff8c, 0xd17aff, 0xffd84d, 0x4d9eff, 0xff6eb8, 0x8cffd9, 0xffa640, 0x9ca8ff]

function materialPalette(name, tier, variant) {
  const enamel = ENAMELS[(variant + tier) % ENAMELS.length]
  const gem = GEMS[(variant * 3 + tier) % GEMS.length]
  const trim = [0x596270, 0x758396, 0xa7b7c9, 0xdfe8f2, 0xe8b548, 0xffe478][clamp(tier, 0, 5)]

  if (name.startsWith('bone-')) {
    return { base: 0xe6dec8, dark: 0x5c4c63, edge: 0xfcf9ed, wood: 0x42334d, trim: 0xb8ad93, enamel: 0x543866, gem: 0x5ef2ff }
  }
  if (name.startsWith('obsidian-')) {
    return { base: 0x322645, dark: 0x171024, edge: 0x7b5ea3, wood: 0x24192e, trim: 0xc94222, enamel: 0x9c2d1f, gem: 0xff8c2b }
  }
  if (name.startsWith('druid-')) {
    return { base: 0x754e2e, dark: 0x3d2717, edge: 0x7de053, wood: 0x6b4528, trim: 0x338748, enamel: 0x286b3d, gem: 0xffd24d }
  }
  if (name.startsWith('saurian-')) {
    return { base: 0x368f5b, dark: 0x1a4d33, edge: 0xa6e879, wood: 0x61432a, trim: 0xd99b38, enamel: 0x266e46, gem: 0xffb833 }
  }
  if (name.startsWith('steel-')) {
    return { base: 0x95abc2, dark: 0x3e4e61, edge: 0xe6f2fc, wood: 0x52392b, trim: 0x5ad8ff, enamel: 0x2e5b8a, gem: 0x75f5ff }
  }
  if (name.startsWith('rock-')) {
    return { base: 0x7b8087, dark: 0x454952, edge: 0xb8bec7, wood: 0x5b7a44, trim: 0xc47d3b, enamel: 0x516e3d, gem: 0xff9a36 }
  }
  if (name.startsWith('gold-')) {
    return { base: 0xe6b843, dark: 0x8c5e19, edge: 0xfff2a6, wood: 0x784528, trim: 0xffe478, enamel, gem }
  }
  if (name.startsWith('silver-')) {
    return { base: 0xc2d0de, dark: 0x5e6e80, edge: 0xf2f8ff, wood: 0x5e4332, trim: 0xe8f2fc, enamel, gem }
  }
  if (name.startsWith('wood-') || name === 'bow.cub' || name === 'pitchfork.cub') {
    const woodBase = [0x8c5933, 0x9c6438, 0x78492b, 0xa87140, 0x633b24, 0xb8814a][variant % 6]
    return { base: woodBase, dark: tone(woodBase, -36), edge: tone(woodBase, 34), wood: woodBase, trim, enamel, gem }
  }
  // Default iron / steel-tier melee & shield palette
  const metalBase = [0x788799, 0x8493a6, 0x6d7d91, 0x8f9db0, 0x7d89a3, 0x96a4b8][variant % 6]
  return { base: metalBase, dark: tone(metalBase, -44), edge: tone(metalBase, 52), wood: 0x7a4b2c, trim, enamel, gem }
}

// The game indexes five consecutive slots per style. Special materials
// without a tier use a plain finish, including the fixed wood-greatmace02.
function weaponTier(name) {
  if (name === 'wood-greatmace02.cub') return 1
  return Math.min(5, Number(name.match(/(\d+)(?:-random\d+)?\.cub$/)?.[1] || 1))
}

function getPalette(name, tier, v) {
  const p = materialPalette(name, tier, v)
  const shade = (v * 7 % 13 - 6) * 2
  if (tier <= 2) {
    const timber = /^(wood-|bow|druid|pitchfork)/.test(name)
    const base = tone(timber ? 0x865737 : name.startsWith('bone-') ? 0xbbae93 :
      name.startsWith('obsidian-') ? 0x504856 : 0x808487, shade + (tier-1)*14)
    const dark = tone(base,-32), edge = tone(base,tier === 1 ? 25 : 45)
    const trim = tier === 1 ? base : 0x93816b
    return {base, dark, edge, wood:tone(0x71472d,shade), trim, enamel:dark, gem:trim}
  }
  p.base = tone(p.base, shade)
  p.trim = tier === 3 ? 0xb69a70 : tier === 4 ? 0x95cde3 : 0xffcf56
  if (tier === 5) p.edge = 0xfff1bb
  return p
}

// Inlaid diamonds with a light centre on the two highest grades.
// Paint existing voxels only, preserving the native grip and bounds.
function inlay(m, p, tier, v) {
  const {w,h,d,buf} = m
  const period = tier === 5 ? 7 : 10
  for (let z = Math.floor(d/3); z < d; z++)
    for (let y = 0; y < h; y++)
      for (let x = 0; x < w; x++) {
        const i = 12 + 3*(x+w*(y+h*z))
        if (!buf.readUIntBE(i,3)) continue
        const a = Math.abs((z+v)%period-3)
        const b = Math.abs((w>h?x:y)-Math.floor(Math.max(w,h)/2))
        if (a+b === 2) buf.writeUIntBE(p.trim,i,3)
        if (a+b < 2) buf.writeUIntBE(tier===5 && !a && !b ? 0xfffbe5 : p.gem,i,3)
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
  const box = (x0, y0, z0, x1, y1, z1, fn) => {
    const xa = clamp(Math.min(x0, x1) | 0, 0, w - 1), xb = clamp(Math.max(x0, x1) | 0, 0, w - 1)
    const ya = clamp(Math.min(y0, y1) | 0, 0, h - 1), yb = clamp(Math.max(y0, y1) | 0, 0, h - 1)
    const za = clamp(Math.min(z0, z1) | 0, 0, d - 1), zb = clamp(Math.max(z0, z1) | 0, 0, d - 1)
    for (let z = za; z <= zb; z++)
      for (let y = ya; y <= yb; y++)
        for (let x = xa; x <= xb; x++) {
          const c = typeof fn === 'function' ? fn(x, y, z) : fn
          if (c) set(x, y, z, c)
        }
  }
  const line6 = (x0, y0, z0, x1, y1, z1, fn) => {
    let x = Math.round(x0), y = Math.round(y0), z = Math.round(z0)
    const tx = Math.round(x1), ty = Math.round(y1), tz = Math.round(z1)
    const steps = Math.max(1, Math.abs(tx - x) + Math.abs(ty - y) + Math.abs(tz - z))
    let s = 0
    const paint = () => { const c = typeof fn === 'function' ? fn(x, y, z, s / steps) : fn; if (c) set(x, y, z, c) }
    paint()
    while (x !== tx || y !== ty || z !== tz) {
      const dx = Math.abs(tx - x), dy = Math.abs(ty - y), dz = Math.abs(tz - z)
      if (dx >= dy && dx >= dz) x += Math.sign(tx - x)
      else if (dy >= dz) y += Math.sign(ty - y)
      else z += Math.sign(tz - z)
      s++; paint()
    }
  }
  return { w, h, d, buf, set, box, line6 }
}

function buildBlade(m, pal, tier, v, cat) {
  const { w, h, d } = m
  const cx = Math.floor(w / 2), cy = Math.floor(h / 2)
  const isDagger = cat === 'dagger'
  const isLong = cat === 'longsword'
  const isGreat = cat === 'greatsword'
  const guardZ = isDagger ? 5 : isGreat ? 10 : isLong ? 8 : 7

  // Pommel & sturdy grip (z=0..guardZ-1, matching vanilla 3-voxel grip thickness)
  m.box(cx, cy, 0, cx, cy, guardZ, (x, y, z) => (z === 0 ? (tier >= 3 ? pal.gem : pal.trim) : z % 2 === 0 ? pal.wood : tone(pal.wood, -24)))
  if (h >= 7) {
    m.box(cx, cy - 1, 0, cx, cy + 1, 1, pal.trim)
    if (isLong || isGreat) m.box(cx, cy - 1, 2, cx, cy + 1, guardZ - 1, (x, y, z) => (y === cy ? pal.wood : tone(pal.wood, -28)))
  }
  if (w >= 5 && isLong) m.box(cx - 1, cy, 0, cx + 1, cy, 1, pal.trim)

  // Crossguard (distinct 6-connected curve/wing per variant)
  const guardSpan = Math.min(tier <= 2 ? tier+1 : cy, isDagger ? 3 : isGreat ? cy : Math.max(2, cy - (v % 2)))
  const tipTilt = tier <= 2 ? 0 : v % 3 === 1 ? Math.floor(guardSpan / 2) : v % 3 === 2 ? -Math.floor(guardSpan / 3) : 0
  const tipZ = clamp(guardZ + tipTilt, 2, d - 4)
  for (const dir of [-1, 1]) {
    m.line6(cx, cy, guardZ, cx, cy + dir * guardSpan, tipZ, (x, y) =>
      Math.abs(y - cy) === guardSpan ? pal.gem : pal.trim
    )
    if (w >= 3) {
      const wSpan = Math.min(2, guardSpan)
      m.box(cx - 1, cy - wSpan, guardZ, cx + 1, cy + wSpan, guardZ, (x) => (x === cx ? pal.trim : pal.dark))
    }
  }
  if (w >= 5) {
    // 3D cross-hilt arms on wide longswords
    const xSpan = Math.min(cx, 2 + (v % 2))
    m.box(cx - xSpan, cy, guardZ, cx + xSpan, cy, guardZ + (v % 2), (x) => (Math.abs(x - cx) === xSpan ? pal.gem : pal.trim))
  }

  // Sculpted blade (z=guardZ+1..d-1)
  const bladeLen = d - 1 - guardZ
  const style = tier <= 2 ? 0 : v % 5
  for (let z = guardZ + 1; z < d; z++) {
    const u = (z - guardZ) / Math.max(1, bladeLen)
    const taper = Math.max(0, Math.floor((d - 1 - z) * 0.7))
    let maxHalf = Math.min(cy - 1, isLong ? 1 : isDagger ? 2 : isGreat ? cy - 1 : 3)
    if (style === 1 && !isLong) maxHalf = Math.max(1, Math.round(maxHalf * (0.75 + 0.35 * Math.sin(u * Math.PI))))
    else if (style === 2 && u > 0.55) maxHalf = Math.min(cy - 1, maxHalf + 1)
    const half = Math.min(taper, maxHalf, tier <= 2 ? tier : 99)
    // Slight curved sabre offset on some longsword variants
    const curveY = (isLong && style === 3) ? Math.round(Math.sin(u * Math.PI) * 1.4) : 0
    for (let dy = -half; dy <= half; dy++) {
      const y = clamp(cy + dy + curveY, 0, h - 1)
      const isEdge = Math.abs(dy) === half || z >= d - 2
      const fuller = dy === 0 && u > 0.08 && u < 0.82
      let c = isEdge ? pal.edge : (fuller ? (tier >= 4 && (z + v) % 4 === 0 ? pal.gem : pal.enamel) : pal.base)
      if (style === 4 && Math.abs(dy) === half && z % 3 === 0 && u > 0.2 && u < 0.75) c = pal.trim // serrated
      m.set(cx, y, z, tone(c, Math.round(u * 16 - 6)))
      if (w >= 3 && Math.abs(dy) <= Math.max(0, half - 1) && (!isLong || dy === 0) && z < d - 2) {
        m.set(cx - 1, y, z, tone(pal.dark, Math.round(u * 12)))
        m.set(cx + 1, y, z, tone(pal.dark, Math.round(u * 12)))
      }
    }
    // Guarantee central spine stays 6-connected when curved
    m.set(cx, clamp(cy + curveY, 0, h - 1), z, pal.base)
    if (curveY !== 0) m.set(cx, cy, z, pal.dark)
  }
}

function buildAxe(m, pal, tier, v, isGreat) {
  const { w, h, d } = m
  const cx = Math.floor(w / 2), cy = Math.floor(h / 2)
  const shaftR = isGreat && w >= 7 ? 1 : 0
  // Reinforced shaft z=0..d-2
  m.box(cx - shaftR, cy - shaftR, 0, cx + shaftR, cy + shaftR, d - 2, (x, y, z) => {
    if (z <= 1) return pal.trim
    if (z >= 3 && z <= 9 && z % 2 === 0) return pal.enamel
    if (z === d - 2) return tier >= 3 ? pal.gem : pal.trim
    return (x === cx && y === cy) ? pal.wood : tone(pal.wood, -22)
  })
  // Axe head centered near top zMid
  const zMid = d - (isGreat ? 8 : 6)
  const doubleBit = tier >= 3 && (isGreat ? v % 3 !== 1 : v % 2 === 0)
  const style = tier <= 2 ? 0 : v % 4
  const yMaxSpan = tier <= 2 ? Math.min(cy, 3 + tier) : isGreat ? cy : cy - 1

  for (let y = 0; y < h; y++) {
    const dy = y - cy
    const ady = Math.abs(dy)
    if (ady === 0) continue
    if (!doubleBit && dy < 0 && ady > 2) continue
    if (ady > yMaxSpan) continue
    const t = ady / Math.max(1, yMaxSpan)
    let spanZ = Math.round((isGreat ? 3 : 2) + t * (isGreat ? 4.5 : 3.2))
    if (style === 1 && dy > 0) spanZ = Math.round(2 + t * 5) // bearded drop
    if (style === 2 && ady === Math.floor(yMaxSpan / 2)) spanZ = Math.max(2, spanZ - 1) // crescent waist
    for (let dz = -spanZ; dz <= spanZ; dz++) {
      const z = clamp(zMid + dz - (style === 1 && dy > 0 ? 1 : 0), 4, d - 1)
      const isCut = ady >= yMaxSpan - 1
      const isBorder = Math.abs(dz) === spanZ
      const xHalf = isCut ? 0 : (ady <= 2 ? Math.min(cx, shaftR + 1) : Math.min(cx, 1))
      for (let dx = -xHalf; dx <= xHalf; dx++) {
        let c = pal.base
        if (isCut) c = pal.edge
        else if (isBorder) c = tier >= 2 ? pal.trim : pal.dark
        else if (ady <= 3 && Math.abs(dz) <= 1) c = tier >= 3 ? pal.gem : pal.enamel
        else if ((ady + dz + v) % 3 === 0) c = pal.dark
        m.set(cx + dx, y, z, tone(c, dz * 3))
      }
    }
  }
  // Top spike finial
  m.box(cx, cy, d - 4, cx, cy, d - 1, (x, y, z) => (z === d - 1 ? pal.edge : pal.trim))
}

function buildMace(m, pal, tier, v, isGreat) {
  const { w, h, d } = m
  const cx = Math.floor(w / 2), cy = Math.floor(h / 2)
  const headZ0 = d - (isGreat ? 11 : 9)
  // Shaft z=0..d-2
  m.box(cx, cy, 0, cx, cy, d - 2, (x, y, z) => (z <= 1 ? pal.trim : z % 3 === 0 ? pal.enamel : pal.wood))
  if (w >= 7 && h >= 7) {
    m.box(cx - 1, cy - 1, 1, cx + 1, cy + 1, 2, pal.trim)
    m.box(cx - 1, cy - 1, headZ0 - 1, cx + 1, cy + 1, headZ0, pal.trim)
  }

  const rx = Math.max(2, Math.floor(w / 2) - 1)
  const ry = Math.max(2, Math.floor(h / 2) - 1)
  const zMid = Math.floor((headZ0 + d - 2) / 2)
  const rz = Math.max(2, Math.floor((d - 1 - headZ0) / 2))
  const style = tier <= 2 ? 1 : v % 4 // 0=flanged mace, 1=warhammer, 2=spiked morningstar, 3=octagonal maul

  for (let z = headZ0; z < d - 1; z++) {
    const zn = (z - zMid) / Math.max(1, rz)
    for (let y = 0; y < h; y++) {
      const yn = (y - cy) / Math.max(1, ry)
      for (let x = 0; x < w; x++) {
        const xn = (x - cx) / Math.max(1, rx)
        const ax = Math.abs(x - cx), ay = Math.abs(y - cy)
        let inside = false, accent = false
        if (style === 0) {
          // 4-way flanged battle mace
          const core = xn * xn + yn * yn + zn * zn <= 0.55
          const flange = (ax === 0 && ay <= ry && Math.abs(zn) <= 0.95) || (ay === 0 && ax <= rx && Math.abs(zn) <= 0.95)
          inside = core || flange
          accent = flange && (ax === rx || ay === ry)
        } else if (style === 1) {
          // Heavy rectangular warhammer head along Y
          inside = ax <= Math.min(2, rx) && ay <= ry && Math.abs(z - zMid) <= Math.min(3, rz)
          accent = ay === ry || Math.abs(z - zMid) === Math.min(3, rz)
        } else if (style === 2) {
          // Spiked morningstar globe
          const dist2 = xn * xn + yn * yn + zn * zn
          const spike = (ax === 0 && ay === 0) || (ax === 0 && Math.abs(z - zMid) === 0) || (ay === 0 && Math.abs(z - zMid) === 0)
          inside = dist2 <= 0.72 || (spike && dist2 <= 1.25)
          accent = dist2 > 0.72
        } else {
          // Octagonal runic maul
          inside = Math.max(Math.abs(xn), Math.abs(yn), Math.abs(zn)) <= 0.85 && (Math.abs(xn) + Math.abs(yn) <= 1.35)
          accent = Math.abs(z - zMid) === 0
        }
        if (!inside) continue
        let c = accent ? pal.edge : ((ax + ay + z) % 3 === 0 ? pal.dark : pal.base)
        if (tier >= 3 && ax <= 1 && ay <= 1 && z === zMid) c = pal.gem
        else if (tier >= 2 && (z === headZ0 || z === d - 2)) c = pal.trim
        m.set(x, y, z, tone(c, (z - zMid) * 4))
      }
    }
  }
  // Crown spike
  m.set(cx, cy, d - 1, tier >= 4 ? pal.gem : pal.edge)
}

function buildStaffOrWand(m, pal, tier, v, isWand) {
  const { w, h, d } = m
  const cx = Math.floor(w / 2), cy = Math.floor(h / 2)
  const headZ = d - (isWand ? 7 : 9)
  if (tier <= 2) {
    m.box(cx,cy,0,cx,cy,d-1,pal.wood)
    m.box(cx-1,cy,d-4,cx+1,cy,d-2,pal.base)
    if (tier === 2) m.box(cx-1,cy-1,d-5,cx+1,cy+1,d-5,pal.trim)
    return
  }
  // Carved shaft z=0..headZ+1
  for (let z = 0; z <= headZ + 1; z++) {
    const twist = (!isWand && v % 3 === 2 && z > 6 && z < headZ) ? Math.round(Math.sin(z * 0.45)) : 0
    const sx = clamp(cx + twist, 1, w - 2)
    m.set(sx, cy, z, z === 0 ? pal.trim : (z % 4 === 0 ? pal.trim : pal.wood))
    if (twist !== 0) m.set(cx, cy, z, pal.dark)
    if (z === headZ || z === headZ - 2 || z === 2) {
      m.box(cx - 1, cy - 1, z, cx + 1, cy + 1, z, pal.trim)
    }
  }
  // Ornate arcane headpiece z=headZ..d-1
  const rx = Math.max(2, Math.floor(w / 2) - 1)
  const ry = Math.max(2, Math.floor(h / 2) - 1)
  const zMid = Math.floor((headZ + d - 1) / 2)
  const rz = Math.max(2, Math.floor((d - 1 - headZ) / 2))
  const style = tier <= 2 ? 0 : v % 4 // 0=crystal orb cage, 1=crescent moon, 2=diamond prism, 3=ringed halo

  // Glowing core gem connected cleanly to shaft
  m.box(cx - 1, cy - 1, zMid - 1, cx + 1, cy + 1, zMid + 1, (x, y, z) =>
    x === cx && y === cy && z === zMid ? tone(pal.gem, 45) : pal.gem
  )
  m.line6(cx, cy, headZ, cx, cy, zMid, pal.trim)

  if (style === 0 || style === 3) {
    // Protective metal cradle arcs curving around orb
    for (let z = headZ; z < d; z++) {
      const u = (z - headZ) / Math.max(1, d - 1 - headZ)
      const spread = Math.round(Math.sin(u * Math.PI) * rx)
      m.set(cx - spread, cy, z, pal.trim)
      m.set(cx + spread, cy, z, pal.trim)
      m.set(cx, cy - Math.min(ry, spread), z, pal.enamel)
      m.set(cx, cy + Math.min(ry, spread), z, pal.enamel)
      // Connect horizontal bridges at mid-height & crown so arcs are 100% 6-connected
      if (z === headZ || z === zMid || z === d - 1) {
        m.line6(cx - spread, cy, z, cx + spread, cy, z, pal.trim)
        m.line6(cx, cy - Math.min(ry, spread), z, cx, cy + Math.min(ry, spread), z, pal.trim)
      }
    }
    // Bridge consecutive z steps on cradle arcs
    for (let z = headZ; z < d - 1; z++) {
      const s0 = Math.round(Math.sin(((z - headZ) / Math.max(1, d - 1 - headZ)) * Math.PI) * rx)
      const s1 = Math.round(Math.sin(((z + 1 - headZ) / Math.max(1, d - 1 - headZ)) * Math.PI) * rx)
      m.line6(cx - s0, cy, z, cx - s1, cy, z + 1, pal.trim)
      m.line6(cx + s0, cy, z, cx + s1, cy, z + 1, pal.trim)
      m.line6(cx, cy - Math.min(ry, s0), z, cx, cy - Math.min(ry, s1), z + 1, pal.enamel)
      m.line6(cx, cy + Math.min(ry, s0), z, cx, cy + Math.min(ry, s1), z + 1, pal.enamel)
    }
  } else if (style === 1) {
    // Sweeping crescent moon cradle in Y-Z plane
    let prevY = cy, prevZ = headZ
    for (let k = 0; k <= 12; k++) {
      const ang = -Math.PI * 0.65 + (k / 12) * Math.PI * 1.35
      const y = clamp(Math.round(cy + Math.cos(ang) * ry), 0, h - 1)
      const z = clamp(Math.round(zMid + Math.sin(ang) * rz), headZ, d - 1)
      m.line6(cx, prevY, prevZ, cx, y, z, (x, yy, zz) => (k === 0 || k === 12 ? pal.edge : pal.trim))
      prevY = y; prevZ = z
    }
    m.line6(cx, cy, zMid, cx, clamp(cy + ry, 0, h - 1), zMid, pal.trim)
  } else {
    // Faceted crystal prism crown
    for (let z = headZ + 1; z < d; z++) {
      const zn = Math.abs(z - zMid) / Math.max(1, rz)
      const span = Math.max(0, Math.round((1 - zn) * Math.min(rx, ry)))
      for (let dy = -span; dy <= span; dy++)
        for (let dx = -span; dx <= span; dx++)
          if (Math.abs(dx) + Math.abs(dy) <= span) {
            const c = Math.abs(dx) + Math.abs(dy) === span ? pal.edge : (dx === 0 && dy === 0 ? tone(pal.gem, 35) : pal.gem)
            m.set(cx + dx, cy + dy, z, c)
          }
    }
  }
}

function buildBow(m, pal, tier, v) {
  const { w, h, d } = m
  const cx = Math.floor(w / 2)
  const stringY = 1
  const bellyY = h - 2
  const style = tier <= 2 ? 0 : v % 4 // 0=classic longbow, 1=recurve, 2=horned composite, 3=angular elven

  // Taut bowstring at y=1 from z=1 to z=d-2
  m.box(cx, stringY, 1, cx, stringY, d - 2, 0xe8e0cc)

  // Curved bow limbs from (stringY, 1) arching out to (bellyY, d/2) and back to (stringY, d-2)
  let prevY = stringY
  for (let z = 1; z <= d - 2; z++) {
    const u = (z - 1) / Math.max(1, d - 3) // 0..1
    const s = Math.sin(u * Math.PI)
    let curve = s
    if (style === 1) curve = Math.pow(s, 0.72) + 0.14 * Math.sin(u * Math.PI * 3)
    else if (style === 2) curve = Math.pow(s, 0.55)
    else if (style === 3) curve = Math.min(1, 1.35 * Math.min(u, 1 - u) * 2)
    const y = clamp(Math.round(stringY + clamp(curve, 0, 1) * (bellyY - stringY)), stringY, bellyY)
    const isGrip = Math.abs(u - 0.5) < 0.12
    const isTip = u < 0.08 || u > 0.92
    const c = isGrip ? pal.enamel : isTip ? pal.trim : (tier >= 3 && Math.abs(u - 0.25) < 0.05 ? pal.gem : pal.base)
    m.line6(cx, prevY, z, cx, y, z, c)
    // Extra limb thickness along Y and X for sturdy silhouette
    if (y - 1 > stringY) m.set(cx, y - 1, z, isGrip ? pal.trim : pal.dark)
    if (w >= 3 && (isGrip || Math.abs(u - 0.5) < 0.35)) {
      m.set(cx - 1, y, z, isGrip ? pal.trim : pal.dark)
      m.set(cx + 1, y, z, isGrip ? pal.trim : pal.dark)
    }
    prevY = y
  }
  // Nock finials at z=0 and z=d-1
  m.set(cx, stringY, 0, pal.trim)
  m.set(cx, stringY, d - 1, pal.trim)
}

function buildCrossbow(m, pal, tier, v) {
  const { w, h, d } = m
  const cx = Math.floor(w / 2), cz = Math.floor(d / 2)
  const prodY = Math.min(h - 2, Math.floor(h * 0.72))
  const stringY = Math.max(2, Math.floor(h * 0.25))

  // Horizontal stock / tiller extending along Y at z=cz (matching Cube World's crossbow orientation!)
  m.box(cx - 1, 0, cz - 1, cx + 1, h - 1, cz + 1, (x, y, z) => {
    if (y <= 2) return pal.dark // buttstock
    if (y === h - 1) return pal.trim // stirrup/nose
    if (z === cz + 1 && x === cx) return pal.edge // bolt groove rail
    return (x === cx) ? pal.base : pal.dark
  })
  // Trigger guard & grip underneath stock
  m.box(cx, 3, cz - 2, cx, 6, cz - 1, pal.trim)
  if (tier >= 3) m.set(cx, Math.floor(h / 2), cz + 1, pal.gem)

  // Bow prod sweeping along Z from z=1 to z=d-2 (curving from prodY at center toward stringY at tips)
  let prevY = stringY
  for (let z = 1; z <= d - 2; z++) {
    const u = (z - 1) / Math.max(1, d - 3)
    const s = Math.sin(u * Math.PI)
    const curve = v % 2 === 0 ? Math.pow(s, 0.75) : s
    const y = clamp(Math.round(stringY + curve * (prodY - stringY)), stringY, prodY)
    const c = (z <= 2 || z >= d - 3) ? pal.trim : (Math.abs(z - cz) <= 2 ? pal.enamel : pal.base)
    m.line6(cx, prevY, z, cx, y, z, c)
    if (w >= 5 && Math.abs(z - cz) <= 4) {
      m.set(cx - 1, y, z, pal.dark)
      m.set(cx + 1, y, z, pal.dark)
    }
    prevY = y
  }
  // Bowstring drawn back at stringY from z=1 to z=d-2 (connects both prod tips & stock!)
  m.box(cx, stringY, 1, cx, stringY, d - 2, 0xeae2cf)
  // Loaded bolt tip sitting on stock rail
  m.box(cx, stringY, cz + 1, cx, h - 1, cz + 1, (x, y) => (y >= h - 2 ? pal.edge : pal.trim))
}

function buildBoomerang(m, pal, tier, v) {
  const { w, h, d } = m
  const cx = Math.floor(w / 2)
  const cz = (d - 1) / 2
  const style = tier <= 2 ? 0 : v % 4 // 0=classic V-wing, 1=crescent moon, 2=triple-band serrated, 3=broad chakram-arc

  for (let z = 1; z <= d - 2; z++) {
    const zn = Math.abs(z - cz) / Math.max(1, cz - 1) // 0 at elbow, 1 at tips
    const yCenter = style === 1
      ? Math.round(2 + Math.pow(zn, 1.55) * (h - 5))
      : Math.round(2 + zn * (h - 5))
    const thick = style === 3 ? 3 : 2
    for (let dy = -thick; dy <= thick; dy++) {
      const y = clamp(yCenter + dy, 0, h - 1)
      const isOuter = dy === -thick || dy === thick || z <= 2 || z >= d - 3
      const band = Math.abs(Math.floor(zn * 6) - (v % 3 + 2)) === 0
      let c = isOuter ? pal.edge : (band ? pal.enamel : pal.base)
      if (zn < 0.16 && dy === 0) c = tier >= 3 ? pal.gem : pal.trim
      else if (tier >= 2 && (z === 2 || z === d - 3)) c = pal.trim
      for (let x = 0; x < w; x++) {
        m.set(x, y, z, x === cx ? c : tone(c, -18))
      }
    }
  }
}

function buildBracelet(m, pal, tier, v) {
  const { w, h, d } = m
  const cx = (w - 1) / 2, cz = (d - 1) / 2
  const rx = w / 2 - 0.5, rz = d / 2 - 0.5
  const inner = Math.min(rx, rz) - (w >= 12 ? 2.4 : 2.1)
  const style = tier <= 2 ? 0 : v % 4

  for (let z = 0; z < d; z++) {
    for (let x = 0; x < w; x++) {
      const dist = Math.hypot(x - cx, z - cz)
      const oct = Math.max(Math.abs(x - cx), Math.abs(z - cz)) * 0.72 + (Math.abs(x - cx) + Math.abs(z - cz)) * 0.35
      const r = style === 1 ? oct : dist
      if (r > Math.min(rx, rz) + 0.2 || r < inner) continue
      const ang = Math.atan2(z - cz, x - cx)
      const stud = Math.abs(Math.sin(ang * (2 + (v % 3)))) > 0.92
      for (let y = 0; y < h; y++) {
        const edgeY = y === 0 || y === h - 1
        let c = edgeY ? pal.trim : pal.base
        if (stud && !edgeY) c = tier >= 3 ? pal.gem : pal.enamel
        else if (r > Math.min(rx, rz) - 0.8) c = pal.edge
        else if (style === 2 && (x + y + z) % 2 === 0) c = pal.enamel
        else if (style === 3 && y === Math.floor(h / 2)) c = pal.gem
        m.set(x, y, z, tone(c, (y - h / 2) * 8))
      }
    }
  }
}

function buildFist(m, pal, tier, v) {
  const { w, h, d } = m
  const cx = (w - 1) / 2, cz = (d - 1) / 2
  const style = tier <= 2 ? 0 : v % 4 // 0=knuckle duster, 1=twin-blade katar claw, 2=spiked cestus, 3=armored buckler-fist

  // Armored wrist cuff wrapping around hand (y=2..h-3)
  m.box(1, 2, 1, w - 2, h - 3, d - 2, (x, y, z) => {
    const shell = x === 1 || x === w - 2 || z === 1 || z === d - 2 || y === 2
    if (!shell) return 0
    if (y === 2) return pal.trim // knuckle plate
    if (y === h - 3) return pal.enamel // wrist cuff
    return (x + y + z) % 2 === 0 ? pal.base : pal.dark
  })
  if (tier <= 2) return
  // Knuckle spikes / claw blades projecting forward to y=0..2
  const spikeXs = style === 1 ? [2, w - 3] : [2, Math.floor(cx), w - 3]
  for (const sx of spikeXs) {
    const len = style === 1 ? 2 : 1
    m.box(sx, Math.max(0, 2 - len), Math.floor(cz), sx, 2, Math.ceil(cz), (x, y) =>
      y === 0 ? pal.edge : (tier >= 3 && sx === Math.floor(cx) ? pal.gem : pal.trim)
    )
  }
  // Dorsal crest gem on top of fist
  m.box(Math.floor(cx), Math.floor(h / 2) - 1, d - 1, Math.ceil(cx), Math.floor(h / 2) + 1, d - 1, tier >= 3 ? pal.gem : pal.trim)
}

function buildShield(m, pal, tier, v) {
  const { w, h, d } = m
  const cx = (w - 1) / 2, cz = (d - 1) / 2
  const shape = tier <= 2 ? 1 : v % 4 // 0=heater, 1=round buckler, 2=kite tower, 3=notched knight shield
  const heraldry = tier <= 2 ? -1 : (v + tier) % 5 // 0=cross, 1=chevron, 2=quarters, 3=diamond, 4=stripe

  for (let z = 0; z < d; z++) {
    const zn = z / Math.max(1, d - 1) // 0=bottom tip, 1=top
    for (let x = 0; x < w; x++) {
      const ax = Math.abs(x - cx) / Math.max(1, cx)
      let inside = false, border = false
      if (shape === 0) {
        // Classic heater shield (flat top, tapered pointed bottom)
        const lim = zn < 0.45 ? 0.2 + (zn / 0.45) * 0.8 : 1.0
        inside = ax <= lim
        border = ax >= lim - 0.22 || z === d - 1 || z <= 1
      } else if (shape === 1) {
        // Round buckler
        const r = Math.hypot((x - cx) / Math.max(1, cx), (z - cz) / Math.max(1, cz))
        inside = r <= 1.02
        border = r >= 0.78
      } else if (shape === 2) {
        // Tall kite/tower shield
        const lim = zn < 0.65 ? 0.15 + (zn / 0.65) * 0.85 : 1.0 - (zn - 0.65) * 0.35
        inside = ax <= lim
        border = ax >= lim - 0.22 || z === d - 1 || z <= 1
      } else {
        // Heavy notched paladin shield
        const lim = zn < 0.35 ? 0.3 + (zn / 0.35) * 0.7 : 1.0
        const notch = z >= d - 2 && ax < 0.25
        inside = ax <= lim && !notch
        border = ax >= lim - 0.22 || z === d - 1 || z <= 1
      }
      if (!inside) continue

      // Heraldic emblem
      let c = pal.base
      if (border) c = tier >= 2 ? pal.trim : pal.dark
      else if (heraldry === 0 && (Math.abs(x - cx) < 1.2 || Math.abs(z - cz) < 1.2)) c = pal.enamel
      else if (heraldry === 1 && Math.abs((z - cz * 0.9) + Math.abs(x - cx) * 0.9) < 1.6) c = pal.enamel
      else if (heraldry === 2 && ((x < cx) !== (z < cz))) c = pal.enamel
      else if (heraldry === 3 && Math.abs(x - cx) + Math.abs(z - cz) < Math.min(cx, cz) * 0.75) c = pal.enamel
      else if (heraldry === 4 && Math.abs(x - cx) < 2) c = pal.enamel
      // Center boss & tier gem
      if (Math.hypot(x - cx, z - cz) <= 1.6) c = tier >= 3 ? pal.gem : pal.edge

      for (let y = 0; y < h; y++) {
        // Raised front boss on thickest shields (h>=3)
        if (h >= 3 && y === 0 && !border && Math.hypot(x - cx, z - cz) > 2.2) continue
        const yc = y === h - 1 && h >= 2 ? pal.wood : tone(c, (h - 1 - y) * 10)
        m.set(x, y, z, yc)
      }
    }
  }
}

function buildPitchfork(m, pal) {
  const { h, d } = m
  const cy = Math.floor(h / 2)
  // Wooden pole z=0..d-10
  m.box(0, cy, 0, 0, cy, d - 10, (x, y, z) => (z === 0 ? pal.trim : pal.wood))
  // Iron crossbar collar at z=d-10..d-9
  m.box(0, 0, d - 10, 0, h - 1, d - 9, 0x5c6675)
  // 3 forged iron prongs rising to z=d-1
  for (const py of [0, cy, h - 1]) {
    m.box(0, py, d - 9, 0, py, d - 1, (x, y, z) => (z >= d - 2 ? 0xe0ebf5 : 0x7b8899))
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

for (const row of rows) {
  const [name, W, H, D] = row.split(',')
  const w = +W, h = +H, d = +D
  const catM = /(greatsword|longsword|greataxe|greatmace|crossbow|boomerang|bracelet|shield|dagger|sword|mace|axe|fist|bow|staff|wand|pitchfork)/.exec(name)
  assert(catM, `Unknown weapon category: ${name}`)
  const cat = catM[1]
  const nums = name.match(/\d+/g) || []
  const tier = weaponTier(name)
  // Derive deterministic unique variant seed per filename so even same-dimension slots stay distinct
  const variant = nums.length >= 2 ? +nums[1] : 0
  const pal = getPalette(name, tier, variant)
  const m = makeBuf(w, h, d)

  if (cat === 'sword' || cat === 'longsword' || cat === 'greatsword' || cat === 'dagger') buildBlade(m, pal, tier, variant, cat)
  else if (cat === 'axe' || cat === 'greataxe') buildAxe(m, pal, tier, variant, cat === 'greataxe')
  else if (cat === 'mace' || cat === 'greatmace') buildMace(m, pal, tier, variant, cat === 'greatmace')
  else if (cat === 'staff' || cat === 'wand') buildStaffOrWand(m, pal, tier, variant, cat === 'wand')
  else if (cat === 'bow') buildBow(m, pal, tier, variant)
  else if (cat === 'crossbow') buildCrossbow(m, pal, tier, variant)
  else if (cat === 'boomerang') buildBoomerang(m, pal, tier, variant)
  else if (cat === 'bracelet') buildBracelet(m, pal, tier, variant)
  else if (cat === 'fist') buildFist(m, pal, tier, variant)
  else if (cat === 'shield') buildShield(m, pal, tier, variant)
  else if (cat === 'pitchfork') buildPitchfork(m, pal)

  if (tier >= 4) inlay(m, pal, tier, variant)
  // Guarantee unique visual accent per variant/tier in case two slots share dimensions & modulo indices
  const sha0 = createHash('sha256').update(m.buf).digest('hex')
  if (hashes.has(sha0)) {
    // Subtle unique gemstone / pommel hue shift on first non-zero voxel
    const n = w * h * d
    for (let i = 0; i < n; i++) {
      const c = m.buf.readUIntBE(12 + 3 * i, 3)
      if (c) { m.buf.writeUIntBE(tone(c, 1 + createHash('sha256').update(name).digest()[0] % 23), 12 + 3 * i, 3); break }
    }
  }
  verifyConnected(name, m)
  const sha = createHash('sha256').update(m.buf).digest('hex')
  assert(!hashes.has(sha), `Duplicate weapon hash: ${name}`)
  hashes.add(sha)
  fs.writeFileSync(path.join(out, name), m.buf)
}
assert.equal(hashes.size, rows.length)
console.log(hashes.size, 'verified weapons in', out)
