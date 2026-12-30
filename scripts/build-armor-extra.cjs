const finishArmor = require('./armor-finish.cjs')
// Original procedural voxel designs for 8 additional armor materials (tiers 1-5)
// plus 10 special/artifact armor sets & helmets (201 models total).
// No game artwork is read; dimensions come strictly from mod/models/armor-extra-slots.csv.
const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')
const { createHash } = require('node:crypto')

const out = process.argv[2]
assert(out, 'Usage: node scripts/build-armor-extra.cjs <outDir>')
fs.mkdirSync(out, { recursive: true })

const rows = fs
  .readFileSync(path.join(__dirname, '../mod/models/armor-extra-slots.csv'), 'utf8')
  .trim()
  .split(/\r?\n/)
  .slice(1)
assert.equal(rows.length, 201)

const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v))
const rgb = (r, g, b) => ((clamp(r | 0, 1, 255) << 16) | (clamp(g | 0, 1, 255) << 8) | clamp(b | 0, 1, 255)) >>> 0
const tone = (c, n) => rgb(((c >> 16) & 255) + n, ((c >> 8) & 255) + n, (c & 255) + n)
const mix = (a, b, t = 0.5) =>
  rgb(
    ((a >> 16) & 255) * (1 - t) + ((b >> 16) & 255) * t,
    ((a >> 8) & 255) * (1 - t) + ((b >> 8) & 255) * t,
    (a & 255) * (1 - t) + (b & 255) * t
  )

// Material style & palette definitions: [base, dark, edge, accent, gem, archetype]
// archetypes: plate, mail, rivet, cloth, robe, crystal, beast, bone
const MATS = {
  steel:         { base: 0x8ea2b8, dark: 0x3b4859, edge: 0xdcebf7, accent: 0x3d5c82, gem: 0x5ef0ff, style: 'plate' },
  bronze:        { base: 0xb8763e, dark: 0x5e361c, edge: 0xf0c27b, accent: 0x2d7d74, gem: 0x62f5c8, style: 'plate' },
  mail:          { base: 0x87909c, dark: 0x454b54, edge: 0xd0d8e2, accent: 0x8c2f39, gem: 0xffc857, style: 'mail' },
  rivet:         { base: 0x573b32, dark: 0x2b1d1a, edge: 0xb8c2cf, accent: 0x7d4c35, gem: 0xff8247, style: 'rivet' },
  felt:          { base: 0x5a7346, dark: 0x304026, edge: 0xd4b06a, accent: 0x8a5b34, gem: 0xb8ff66, style: 'cloth' },
  wool:          { base: 0xb59c7c, dark: 0x634f3c, edge: 0xede0cc, accent: 0x853844, gem: 0xf5d061, style: 'cloth' },
  flannell:      { base: 0x8c303a, dark: 0x3c1824, edge: 0xe6b85c, accent: 0x2c4775, gem: 0xffd166, style: 'robe' },
  filament:      { base: 0x373478, dark: 0x1a1742, edge: 0x85e8ff, accent: 0x7d42b8, gem: 0xe38aff, style: 'robe' },
  gold:          { base: 0xe6b843, dark: 0x8a5d17, edge: 0xfff09e, accent: 0xa62639, gem: 0x52e5ff, style: 'plate' },
  obsidian:      { base: 0x2b2238, dark: 0x140f1f, edge: 0x6c548c, accent: 0xb8381d, gem: 0xff7b29, style: 'crystal' },
  'ice-crystal': { base: 0x59b8e6, dark: 0x24628f, edge: 0xdaf7ff, accent: 0x3b8ac4, gem: 0xffffff, style: 'crystal' },
  light:         { base: 0xf0ead8, dark: 0xa69b85, edge: 0xffe680, accent: 0x78c7f5, gem: 0xfff8b8, style: 'robe' },
  saurian:       { base: 0x348c58, dark: 0x1a4d33, edge: 0xa2e07b, accent: 0xc98a3c, gem: 0xffb833, style: 'beast' },
  mammoth:       { base: 0x7d4e31, dark: 0x452818, edge: 0xf2e8d5, accent: 0xa3714b, gem: 0x63d9ff, style: 'beast' },
  parrot:        { base: 0xd63638, dark: 0x1d6b47, edge: 0xffd046, accent: 0x2980cf, gem: 0x66ff99, style: 'beast' },
  bone:          { base: 0xe6dec8, dark: 0x42354f, edge: 0xfcf9ed, accent: 0x998e78, gem: 0x5ceeff, style: 'bone' },
  druid:         { base: 0x6b472b, dark: 0x382415, edge: 0x8cd959, accent: 0x2f7d44, gem: 0xffcc4d, style: 'robe' },
  iron:          { base: 0x687b91, dark: 0x28384d, edge: 0xc6deed, accent: 0x354a68, gem: 0x65edff, style: 'plate' }
}

function makeBuf(w, h, d) {
  const buf = Buffer.alloc(12 + 3 * w * h * d)
  buf.writeUInt32LE(w, 0)
  buf.writeUInt32LE(h, 4)
  buf.writeUInt32LE(d, 8)
  const set = (x, y, z, c) => {
    if (x < 0 || x >= w || y < 0 || y >= h || z < 0 || z >= d || !c) return
    buf.writeUIntBE(c >>> 0, 12 + 3 * (x + w * (y + h * z)), 3)
  }
  const get = (x, y, z) => {
    if (x < 0 || x >= w || y < 0 || y >= h || z < 0 || z >= d) return 0
    return buf.readUIntBE(12 + 3 * (x + w * (y + h * z)), 3)
  }
  return { w, h, d, buf, set, get }
}

function buildChest(m, mat, tier, name) {
  const { w, h, d } = m
  const wide = w >= 14
  const robe = mat.style === 'robe' || d >= 12
  const trim = [mat.dark, mat.dark, tone(mat.edge, -38), mat.edge, 0xe8b44c, 0xffe27a][tier]
  const cx = (w - 1) / 2
  const cy = (h - 1) / 2
  const maxA = wide ? (robe ? 5 : 5) : 4
  const maxR = wide ? (h >= 12 ? 4 : 3) : 3
  const zOff = robe && d >= 12 ? 1 : 0
  const zMax = Math.min(d - 1, zOff + 9)

  for (let z = 0; z < d; z++) {
    for (let y = 0; y < h; y++) {
      for (let x = 0; x < w; x++) {
        const X = x - cx
        const a = Math.floor(Math.abs(X))
        const Y = y - cy
        const r = Math.floor(Math.abs(Y))
        const k = z - zOff
        if (k < 0 || (tier === 1 && k === 9) || k > 9 || z > zMax) continue
        const aLimit = maxA + (robe && k <= 2 ? 1 : 0) - (wide && k >= 8 ? 1 : 0)
        if (a > aLimit || r > maxR) continue
        // Sculpted chamfered torso & collar cutout
        const cornerCap = aLimit + maxR - 1 + (mat.style === 'plate' && k >= 5 ? 1 : 0)
        if (a + r > cornerCap) continue
        if (k === 9 && (a < 2 || a >= aLimit || r >= maxR)) continue
        // Narrow waist slightly on lower torso for heroic silhouette
        if (!robe && k === 2 && a === aLimit && r >= maxR - 1) continue

        let c = mat.base
        if (mat.style === 'plate') {
          if (k === 5 - Math.min(a, 4) || k === 8 - Math.min(a, 4)) c = mat.dark
          if (k >= 6 && a >= 3) c = mat.accent
          if (k === 7 - Math.min(a, 4) && tier >= 2) c = trim
          if (wide && a >= 4 && k >= 4 && k <= 7) c = tier >= 4 ? trim : mat.accent
        } else if (mat.style === 'mail') {
          // Interlocking chainmail link weave + surcoat tabard
          c = (x + y + z) % 2 === 0 ? mat.base : tone(mat.base, -22)
          if (a <= 1 && k >= 1 && k <= 7) c = mat.accent
          if (a === 2 && k >= 1 && k <= 7 && tier >= 2) c = trim
          if (k === 8 && a <= 2) c = mat.dark
        } else if (mat.style === 'rivet') {
          c = k < 4 ? mat.base : mat.dark
          const strap = Math.round((tier % 2 ? X : -X) + 4)
          if (Math.abs(k - strap) <= 1) c = mat.accent
          if ((a % 2 === 1) && (k === 2 || k === 6 || k === 8)) c = mat.edge // steel rivets
          if (k === strap + 1 && tier >= 2) c = trim
        } else if (mat.style === 'cloth') {
          // Woven / stitched tunic with diagonal sash
          c = name.startsWith('wool')
            ? ((x + z) % 2 === 0 ? mat.base : tone(mat.base, -14))
            : (k < 4 ? mat.base : mat.accent)
          if (a === 0 && k >= 4) c = mat.dark
          if (Math.abs(k - (Math.round(X) + 4)) <= 1 && !name.startsWith('wool')) c = mat.base
          if (k === 0 || (k === 8 && a <= 2)) c = trim
          if (name.startsWith('wool') && (k === 1 || k === 7)) c = mat.accent
        } else if (mat.style === 'robe') {
          // Flannel tartan vs arcane filament vs radiant/druid robes
          if (name.startsWith('flannell')) {
            c = (x % 2 === 0 && z % 2 === 0) ? mat.accent : (z % 2 === 0 ? mat.base : tone(mat.base, -18))
          } else if (name.startsWith('filament')) {
            c = (a === 0 || a === 3 || k === 1 || k === 6) ? mat.edge : ((x + z) % 2 === 0 ? mat.base : mat.accent)
          } else if (name.startsWith('druid')) {
            c = k <= 2 || a >= 4 ? mat.accent : ((x + z) % 2 === 0 ? mat.base : tone(mat.base, -15))
            if (a === 0 && k >= 3 && k <= 7) c = mat.edge
          } else {
            // Light robe
            c = (a === 0 || k === 1) ? mat.accent : mat.base
            if (k === 0 || k === 6 + Math.min(a, 2)) c = trim
          }
          if (k === 0 || (tier >= 3 && a === 1 && k <= 3)) c = trim
        } else if (mat.style === 'crystal') {
          // Faceted obsidian / ice-crystal crystalline armor
          const facet = (x * 2 + y + z * 3) % 4
          c = facet === 0 ? mat.edge : facet === 1 ? mat.base : mat.dark
          if (Math.abs(k - 5) + a <= 2) c = mat.accent
          if (k === 7 - Math.min(a, 3)) c = mat.gem
        } else if (mat.style === 'beast') {
          if (name.startsWith('saurian')) {
            c = a <= 1 ? mat.accent : ((x + z) % 2 === 0 ? mat.base : mat.dark)
            if (a === 2 && k >= 2) c = mat.edge
          } else if (name.startsWith('mammoth')) {
            c = k >= 6 ? ((x + y) % 2 === 0 ? mat.accent : mat.base) : mat.dark
            if (k === 7 && (a === 1 || a === 4)) c = mat.edge // ivory bone clasp
          } else {
            // Parrot layered tropical plumage
            c = k >= 6 ? mat.base : k >= 3 ? mat.accent : mat.dark
            if (k === 5 || k === 2) c = mat.edge
          }
        } else if (mat.style === 'bone') {
          // Skeletal ribcage over dark shroud
          c = mat.dark
          const rib = (k === 2 || k === 4 || k === 6 || k === 8) && a <= 3
          if (a === 0 && k >= 1 && k <= 8) c = mat.base // sternum / spine
          else if (rib) c = k === 8 ? mat.edge : mat.base
        }

        // Belt & buckle at k=3
        if (k === 3) c = a === 0 ? trim : (a === 1 && tier >= 4 ? mat.gem : mat.dark)
        // Collar highlight at k=8
        if (k === 8 && a <= 1) c = mat.accent
        // Tier chest gem & high-tier filigree
        if (tier >= 3 && Math.abs(k - 6) + a <= (tier === 5 ? 1 : 0)) c = mat.gem
        if (tier >= 4 && a === 3 && k === 7) c = trim
        if (tier === 5 && k === 1 && a === 2) c = mat.gem
        if (tier === 2 && a === 0 && k === 6) c = trim

        const light = Math.round((22 * z) / Math.max(1, d - 1)) - 12 - a
        m.set(x, y, z, tone(c, light))
      }
    }
  }
}

function buildShoulder(m, mat, tier, name) {
  const { w, h, d } = m
  const isSpecial = !/[1-5]\.cub$/.test(name)
  const trim = isSpecial
    ? (name.startsWith('gold') || name.startsWith('light') ? 0xffe27a : mat.edge)
    : [mat.dark, mat.dark, tone(mat.edge, -38), mat.edge, 0xe8b44c, 0xffe27a][tier]
  const heavy = mat.style === 'plate' || mat.style === 'crystal' || w >= 20
  const halfW = w / 2
  const cy = (h - 1) / 2
  const zBase = Math.max(0, Math.floor(d / 2) - 2)
  const aMin = 2 // guarantees center neck gap x in [w/2 - 2 .. w/2 + 1] is 100% empty!
  const aMax = Math.min(tier <= 2 ? 4 + tier : halfW - 1, heavy ? halfW - 1 : halfW - 2)
  const aMid = Math.floor((aMin + aMax) / 2)

  // Paint right half (a = aMin..aMax) and mirror identically to left half!
  for (let z = 0; z < d; z++) {
    for (let y = 0; y < h; y++) {
      for (let a = aMin; a <= aMax; a++) {
        const k = z - zBase
        const u = Math.abs(a - aMid)
        const Y = Math.floor(Math.abs(y - cy))
        if (k < 0 || Y > 3 || u + Y > (heavy ? 5 : 4)) continue
        const cap = Math.min(d - 1 - zBase, (heavy ? 3 : 2) + (tier >= 4 ? 1 : 0) - Math.floor((u + Y) / 2))
        const crest = tier >= 3 && a === aMid + 1 && Y <= 1 && k <= Math.min(d - 1 - zBase, cap + (tier >= 5 ? 2 : 1))
        if (k > cap && !crest) continue

        let c = k === 0 ? trim : k === 1 ? mat.accent : mat.base
        if (mat.style === 'mail') c = (a + y + z) % 2 === 0 ? mat.base : mat.dark
        else if (mat.style === 'rivet' && k === 1 && (a + Y) % 2 === 0) c = mat.edge
        else if (mat.style === 'crystal' && (a + y + z) % 3 === 0) c = mat.edge
        else if (mat.style === 'bone') c = (a % 2 === 0 || k === 0) ? mat.base : mat.dark
        else if (name.startsWith('parrot') && k === 2) c = mat.accent
        else if (name.startsWith('mammoth') && k === 0) c = mat.edge

        if (tier >= 2 && k === cap && Y + u >= 2) c = trim
        if (crest && k >= cap) c = (mat.style === 'crystal' || mat.style === 'robe' || tier === 5) ? mat.gem : trim
        if (tier === 5 && a === aMid && Y === 0 && k === cap) c = mat.gem

        const light = Math.round((20 * z) / Math.max(1, d - 1)) - 10 - u
        const finalC = tone(c, light)
        const xr = halfW + a
        const xl = halfW - 1 - a
        m.set(xr, y, z, finalC)
        m.set(xl, y, z, finalC)
      }
    }
  }
}

function buildHand(m, mat, tier, name) {
  const { w, h, d } = m
  const trim = [mat.dark, mat.dark, tone(mat.edge, -38), mat.edge, 0xe8b44c, 0xffe27a][tier]
  const cx = (w - 1) / 2
  const cy = (h - 1) / 2
  for (let z = 0; z < d; z++) {
    for (let y = 0; y < h; y++) {
      for (let x = 0; x < w; x++) {
        const a = Math.floor(Math.abs(x - cx))
        const Y = Math.floor(Math.abs(y - cy))
        const k = Math.min(z, d - 1 - z)
        if (a + Y > (tier === 1 ? 2 : 3) || (k === 0 && a + Y > 2)) continue
        let c = y === 1 ? trim : y < 3 ? mat.accent : mat.base
        if (mat.style === 'mail' && y >= 3) c = (x + y + z) % 2 === 0 ? mat.base : mat.dark
        else if (mat.style === 'rivet' && y === 3 && a === 1) c = mat.edge
        else if (mat.style === 'bone' && z === d - 1 && a % 2 === 0) c = mat.edge
        else if (mat.style === 'crystal' && (x + y + z) % 3 === 0) c = mat.edge
        if (tier >= 2 && y === 2 && a === 0) c = trim
        if (tier >= 3 && a === 0 && y === 3) c = mat.gem
        if (tier >= 4 && a === 1 && y === 4) c = trim
        if (tier === 5 && y === 0) c = mat.gem
        if (name.startsWith('obsidian') && z === d - 1 && a === 0) c = mat.gem
        const light = Math.round((20 * z) / Math.max(1, d - 1)) - 10 - a
        m.set(x, y, z, tone(c, light))
      }
    }
  }
}

function buildFoot(m, mat, tier, name) {
  const { w, h, d } = m
  const trim = [mat.dark, mat.dark, tone(mat.edge, -38), mat.edge, 0xe8b44c, 0xffe27a][tier]
  const cx = (w - 1) / 2
  const jOff = Math.floor((h - 8) / 2)
  for (let z = 0; z < d; z++) {
    for (let y = 0; y < h; y++) {
      for (let x = 0; x < w; x++) {
        const a = Math.floor(Math.abs(x - cx))
        const j = y - jOff
        if (j < 0 || j > 7 || (tier === 1 && z === d - 1)) continue
        if (a === 2 && (j === 0 || j === 7)) continue
        if (z === d - 1 && (j < 3 || a === 2)) continue
        let c = z === 0 ? mat.dark : j < 2 ? mat.base : mat.accent
        if (mat.style === 'mail' && z > 0 && j >= 2) c = (x + y + z) % 2 === 0 ? mat.base : mat.dark
        else if (mat.style === 'rivet' && j === 4 && a === 1) c = mat.edge
        else if (mat.style === 'bone' && z === 2 && (j === 1 || j === 3 || j === 5)) c = mat.edge
        else if (mat.style === 'crystal' && (x + y + z) % 3 === 0) c = mat.edge
        if (j === 2 || z === d - 1) c = trim
        if (tier >= 2 && a === 0 && j === 1) c = trim
        if (tier >= 3 && a === 0 && j === 3) c = mat.gem
        if (tier >= 4 && a === 1 && j === 1) c = trim
        if (tier === 5 && j === 6 && z > 0) c = mat.gem
        if (name.startsWith('mammoth') && z === d - 1) c = mat.edge
        const light = Math.round((20 * z) / Math.max(1, d - 1)) - 10 - a
        m.set(x, y, z, tone(c, light))
      }
    }
  }
}

function buildHelmet(m, mat, name) {
  const { w, h, d } = m
  const cx = (w - 1) / 2
  const cy = (h - 1) / 2
  const rx = Math.floor(w / 2) - 2
  const ry = Math.min(rx, Math.floor(h / 2) - 2)
  const domeTop = Math.min(d - 3, 10)

  // Sculpted open-face knight/hero dome (hollow inside, open front face visor)
  for (let z = 1; z <= domeTop; z++) {
    const shrink = z >= domeTop - 1 ? 1 : 0
    const axLim = rx - shrink
    const ayLim = ry - shrink
    for (let y = 0; y < h; y++) {
      for (let x = 0; x < w; x++) {
        const ax = Math.floor(Math.abs(x - cx))
        const dy = y - cy
        const ay = Math.floor(Math.abs(dy))
        if (ax > axLim || ay > ayLim) continue
        if (ax === axLim && ay === ayLim) continue
        // Hollow interior cavity for player head
        const shell = z >= domeTop - 1 || ax >= axLim - 1 || ay >= ayLim - 1
        if (!shell) continue
        // Open front visor cutout (y < cy and low/mid height)
        if (dy < -1 && z >= 1 && z <= 6 && ax <= axLim - 2) continue
        // Noseguard bar for iron/gold/obsidian
        const noseguard = (name.startsWith('iron') || name.startsWith('gold') || name.startsWith('obsidian')) &&
          dy < -1 && dy >= -ayLim && ax === 0 && z >= 4 && z <= 7

        let c = mat.base
        if (z === 1 || z === 7) c = mat.edge
        else if (ax >= axLim - 1 && z <= 4) c = mat.dark
        else if (mat.style === 'crystal' && (x + y + z) % 3 === 0) c = mat.edge
        else if (name.startsWith('saurian') && (x + y + z) % 2 === 0) c = mat.dark
        if (noseguard) c = mat.edge
        if (z === 7 && dy < 0 && ax === 0) c = mat.gem

        const light = Math.round((22 * z) / Math.max(1, d - 1)) - 10 - ax
        m.set(x, y, z, tone(c, light))
      }
    }
  }

  // Distinct signature crest / horns / wings / tusks per helmet!
  if (name === 'iron-helmet.cub' || name === 'gold-helmet.cub') {
    // Classic dorsal plume crest along center x
    const plume = name === 'gold-helmet.cub' ? mat.accent : mat.edge
    for (let y = Math.floor(cy - ry + 1); y <= Math.floor(cy + ry); y++) {
      for (let z = domeTop; z < d; z++) {
        m.set(Math.floor(cx), y, z, z === d - 1 ? mat.gem : plume)
        m.set(Math.ceil(cx), y, z, z === d - 1 ? mat.gem : plume)
      }
    }
  } else if (name === 'obsidian-helmet.cub') {
    // Sweeping dark demon-horns on left & right anchored cleanly to helmet temple
    for (const side of [-1, 1]) {
      const baseX = Math.round(cx + side * (rx - 1))
      const baseY = Math.round(cy - 1)
      let px = baseX, py = baseY, pz = domeTop - 2
      for (let k = 0; k <= 4; k++) {
        const nx = clamp(Math.round(cx + side * (rx + (k >= 2 ? 1 : 0))), 0, w - 1)
        const ny = clamp(baseY + Math.floor(k / 2), 0, h - 1)
        const nz = clamp(domeTop - 2 + k, 0, d - 1)
        // Step axis by axis for 6-connectivity
        while (px !== nx) { px += Math.sign(nx - px); m.set(px, py, pz, k >= 3 ? mat.gem : mat.dark) }
        while (py !== ny) { py += Math.sign(ny - py); m.set(px, py, pz, k >= 3 ? mat.gem : mat.edge) }
        while (pz !== nz) { pz += Math.sign(nz - pz); m.set(px, py, pz, k >= 3 ? mat.gem : mat.dark) }
        m.set(px, py, pz, k >= 3 ? mat.gem : mat.dark)
      }
    }
  } else if (name === 'ice-crystal-helmet.cub') {
    // Sculpted glacial crystal crown spikes rising to d-1
    for (let y = Math.floor(cy - 3); y <= Math.floor(cy + 4); y++) {
      const spikeH = y % 2 === 0 ? d - 1 : d - 3
      for (let z = domeTop; z <= spikeH; z++) {
        m.set(Math.floor(cx), y, z, z >= d - 2 ? mat.gem : mat.edge)
        m.set(Math.ceil(cx), y, z, z >= d - 2 ? mat.gem : mat.base)
      }
    }
  } else if (name === 'light-helmet.cub') {
    // Swept angelic golden wing-fins on both sides anchored cleanly to helmet temple
    for (const side of [-1, 1]) {
      let px = Math.round(cx + side * (rx - 1))
      let py = Math.round(cy - 1)
      let pz = domeTop - 3
      for (let k = 0; k < 6; k++) {
        const nx = clamp(Math.round(cx + side * (rx + Math.min(2, Math.floor(k / 2)))), 0, w - 1)
        const ny = clamp(Math.round(cy + k - 1), 0, h - 1)
        const nz = clamp(domeTop - 3 + k, 0, d - 1)
        while (px !== nx) { px += Math.sign(nx - px); m.set(px, py, pz, mat.accent) }
        while (py !== ny) { py += Math.sign(ny - py); m.set(px, py, pz, mat.edge) }
        while (pz !== nz) { pz += Math.sign(nz - pz); m.set(px, py, pz, k >= 4 ? mat.gem : mat.edge) }
        m.set(px, py, pz, k >= 4 ? mat.gem : mat.edge)
      }
    }
  } else if (name === 'mammoth-helmet.cub') {
    // Shaggy fur ridge + twin curved ivory mammoth tusks projecting forward
    for (let y = Math.floor(cy - ry); y <= Math.floor(cy + ry); y++) {
      m.set(Math.floor(cx), y, domeTop + 1, mat.accent)
      m.set(Math.ceil(cx), y, domeTop + 1, mat.accent)
    }
    for (const side of [-1, 1]) {
      for (let k = 0; k <= 5; k++) {
        const tx = clamp(Math.round(cx + side * (rx - 1 + (k >= 3 ? 1 : 0))), 0, w - 1)
        const ty = clamp(Math.round(cy - ry + 1 - k), 0, h - 1)
        const tz = clamp(4 + (k >= 3 ? k - 2 : 0), 0, d - 1)
        m.set(tx, ty, tz, mat.edge)
        m.set(tx, Math.min(h - 1, ty + 1), tz, mat.edge)
      }
    }
  } else if (name === 'parrot-helmet.cub') {
    // Vibrant multi-colored tropical feather plume crest
    const colors = [mat.base, mat.edge, mat.accent, mat.dark]
    for (let y = Math.floor(cy - 3); y <= Math.floor(cy + 4); y++) {
      const c = colors[Math.abs(y) % colors.length]
      for (let z = domeTop; z < d; z++) {
        m.set(Math.floor(cx), y, z, c)
        m.set(Math.ceil(cx), y, z, c)
      }
    }
  } else if (name === 'saurian-helmet.cub') {
    // Reptilian dorsal fin ridge + amber brow horns
    for (let y = Math.floor(cy - 4); y <= Math.floor(cy + 5); y++) {
      const ridgeH = y % 2 === 0 ? d - 1 : d - 2
      for (let z = domeTop; z <= ridgeH; z++) {
        m.set(Math.floor(cx), y, z, z === d - 1 ? mat.gem : mat.accent)
        m.set(Math.ceil(cx), y, z, z === d - 1 ? mat.gem : mat.edge)
      }
    }
  }
  // Flip Y so open visor, noseguard, and tusks face +Y (Cube World forward).
  for (let z = 0; z < d; z++) {
    for (let y = 0; y < Math.floor(h / 2); y++) {
      const y2 = h - 1 - y
      for (let x = 0; x < w; x++) {
        const a = m.get(x, y, z), b = m.get(x, y2, z)
        m.buf.writeUIntBE(b, 12 + 3 * (x + w * (y + h * z)), 3)
        m.buf.writeUIntBE(a, 12 + 3 * (x + w * (y2 + h * z)), 3)
      }
    }
  }
}

function verifyMesh(name, m, paired) {
  const { w, h, d, buf } = m
  const n = w * h * d
  const alive = new Uint8Array(n)
  const q = new Uint32Array(n)
  let count = 0, tail = 0
  for (let i = 0; i < n; i++) {
    if (buf.readUIntBE(12 + 3 * i, 3)) {
      alive[i] = 1
      count++
    }
  }
  assert(count > 0, `empty mesh: ${name}`)
  const visit = (i) => {
    if (alive[i]) {
      alive[i] = 0
      q[tail++] = i
    }
  }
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
  if (paired) {
    for (let i = 0; i < n; i++) {
      const x = i % w
      if (x >= w / 2 - 2 && x < w / 2 + 2) {
        assert.equal(buf.readUIntBE(12 + 3 * i, 3), 0, `center gap violated in ${name}`)
      }
      assert.equal(
        buf.readUIntBE(12 + 3 * i, 3),
        buf.readUIntBE(12 + 3 * (i + w - 1 - 2 * x), 3),
        `asymmetry in ${name}`
      )
    }
    assert.equal(tail * 2, count, `shoulder island mismatch in ${name}: ${tail}*2 != ${count}`)
  } else {
    assert.equal(tail, count, `detached voxels in ${name}: ${tail}/${count}`)
  }
}

const hashes = new Set()
for (const row of rows) {
  const [name, W, H, D] = row.split(',')
  const w = +W, h = +H, d = +D
  const rx = /^([a-z-]+?)-(chest|shoulders?|hand|glove|foot|boot|helmet)([1-5])?\.cub$/.exec(name)
  assert(rx, `Unrecognized armor filename: ${name}`)
  const [, matName, part, lvl] = rx
  const mat = MATS[matName]
  assert(mat, `Missing material config for ${matName} (${name})`)
  const tier = lvl ? +lvl : 1
  const m = makeBuf(w, h, d)
  const paired = part === 'shoulder' || part === 'shoulders'

  if (part === 'chest') buildChest(m, mat, tier, name)
  else if (paired) buildShoulder(m, mat, tier, name)
  else if (part === 'hand' || part === 'glove') buildHand(m, mat, tier, name)
  else if (part === 'foot' || part === 'boot') buildFoot(m, mat, tier, name)
  else if (part === 'helmet') buildHelmet(m, mat, name)

  finishArmor(m.buf, part, tier, mat.base)
  verifyMesh(name, m, paired)
  const sha = createHash('sha256').update(m.buf).digest('hex')
  assert(!hashes.has(sha), `Duplicate mesh hash: ${name}`)
  hashes.add(sha)
  fs.writeFileSync(path.join(out, name), m.buf)
}
assert.equal(hashes.size, 201)
console.log('Generated 201 unique, verified Extra Armor CUB models in', out)
