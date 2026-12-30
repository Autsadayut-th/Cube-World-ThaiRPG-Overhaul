// Original procedural adventure gear, tools, vessels, and instruments.
// No game artwork is read by this generator; dimensions come from mod/models/adventure-slots.csv.
const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')

const out = process.argv[2]
assert(out, 'Usage: node scripts/build-adventure.cjs <outDir>')
fs.mkdirSync(out, { recursive: true })

const rows = fs
  .readFileSync(path.join(__dirname, '../mod/models/adventure-slots.csv'), 'utf8')
  .trim()
  .split(/\r?\n/)
  .slice(1)
assert.equal(rows.length, 33)

const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v))
const rgb = (r, g, b) => ((clamp(r | 0, 1, 255) << 16) | (clamp(g | 0, 1, 255) << 8) | clamp(b | 0, 1, 255)) >>> 0
const tone = (c, n) =>
  rgb(((c >> 16) & 255) + n, ((c >> 8) & 255) + n, (c & 255) + n)
const mix = (a, b, t = 0.5) =>
  rgb(
    ((a >> 16) & 255) * (1 - t) + ((b >> 16) & 255) * t,
    ((a >> 8) & 255) * (1 - t) + ((b >> 8) & 255) * t,
    (a & 255) * (1 - t) + (b & 255) * t
  )

// Shared Cube World-friendly voxel palette
const P = {
  wood: 0x8f5932,
  woodDark: 0x5c371f,
  woodLight: 0xba804c,
  pine: 0xc9965b,
  ebony: 0x3a2a28,
  leather: 0x7d4928,
  leatherDark: 0x4e2d19,
  leatherLight: 0xa6693d,
  canvas: 0xe8ddc2,
  canvasShade: 0xc5b798,
  olive: 0x5f7545,
  azure: 0x3b86c4,
  royal: 0x2a5699,
  crimson: 0xb83535,
  crimsonDark: 0x7d2025,
  brass: 0xd9a841,
  brassDark: 0x9c7224,
  gold: 0xf4cc56,
  iron: 0x626b78,
  ironDark: 0x3b414c,
  steel: 0x9aa6b5,
  silver: 0xd7e1eb,
  ivory: 0xf6f1e3,
  sky: 0x9fd7f7,
  stone: 0x7a7f87,
  stoneDark: 0x52565e,
  moss: 0x5c7c47,
  ash: 0x3c393b,
  ember: 0xc94122,
  fireOut: 0xf0651d,
  fireMid: 0xffa826,
  fireCore: 0xfff08a,
  greenOut: 0x24a85a,
  greenMid: 0x57e389,
  greenCore: 0xc9ffd9,
  blueOut: 0x2674d9,
  blueMid: 0x59c2ff,
  blueCore: 0xd4f6ff,
  goldOut: 0xe8941c,
  goldMid: 0xffd245,
  goldCore: 0xfff8bf,
  rope: 0xb89660,
  teal: 0x2c8c84
}

function makeCanvas(name, w, h, d) {
  const buf = Buffer.alloc(12 + 3 * w * h * d)
  buf.writeUInt32LE(w, 0)
  buf.writeUInt32LE(h, 4)
  buf.writeUInt32LE(d, 8)
  const set = (x, y, z, c) => {
    x = Math.round(x)
    y = Math.round(y)
    z = Math.round(z)
    if (x < 0 || x >= w || y < 0 || y >= h || z < 0 || z >= d || !c) return
    buf.writeUIntBE(c >>> 0, 12 + 3 * (x + w * (y + h * z)), 3)
  }
  const get = (x, y, z) => {
    x = Math.round(x)
    y = Math.round(y)
    z = Math.round(z)
    if (x < 0 || x >= w || y < 0 || y >= h || z < 0 || z >= d) return 0
    return buf.readUIntBE(12 + 3 * (x + w * (y + h * z)), 3)
  }
  const box = (x0, y0, z0, x1, y1, z1, fn) => {
    const xa = clamp(Math.min(x0, x1) | 0, 0, w - 1)
    const xb = clamp(Math.max(x0, x1) | 0, 0, w - 1)
    const ya = clamp(Math.min(y0, y1) | 0, 0, h - 1)
    const yb = clamp(Math.max(y0, y1) | 0, 0, h - 1)
    const za = clamp(Math.min(z0, z1) | 0, 0, d - 1)
    const zb = clamp(Math.max(z0, z1) | 0, 0, d - 1)
    for (let z = za; z <= zb; z++) {
      for (let y = ya; y <= yb; y++) {
        for (let x = xa; x <= xb; x++) {
          const c = typeof fn === 'function' ? fn(x, y, z) : fn
          if (c) set(x, y, z, c)
        }
      }
    }
  }
  // 6-connected line: steps one axis at a time so every segment shares a face.
  const line6 = (x0, y0, z0, x1, y1, z1, fn) => {
    let x = Math.round(x0), y = Math.round(y0), z = Math.round(z0)
    const tx = Math.round(x1), ty = Math.round(y1), tz = Math.round(z1)
    const steps = Math.max(1, Math.abs(tx - x) + Math.abs(ty - y) + Math.abs(tz - z))
    let s = 0
    const paint = () => {
      const c = typeof fn === 'function' ? fn(x, y, z, s / steps) : fn
      if (c) set(x, y, z, c)
    }
    paint()
    while (x !== tx || y !== ty || z !== tz) {
      const dx = Math.abs(tx - x), dy = Math.abs(ty - y), dz = Math.abs(tz - z)
      if (dx >= dy && dx >= dz) x += Math.sign(tx - x)
      else if (dy >= dz) y += Math.sign(ty - y)
      else z += Math.sign(tz - z)
      s++
      paint()
    }
  }
  const verifyConnected = () => {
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
    assert.equal(tail, count, `detached voxels in ${name}: ${tail}/${count}`)
  }
  return { w, h, d, buf, set, get, box, line6, verifyConnected }
}

const builders = {
  // 1. Glider (17x20x7): swept hang-glider wing with azure-trimmed canvas & trapeze grip bar
  'glider.cub'(m) {
    const cx = 8
    // Swept wing canopy (z=4..5)
    for (let y = 0; y < 20; y++) {
      const half = Math.min(8, Math.floor(1 + (y * 8) / 14))
      const notch = y >= 15 ? Math.floor((y - 14) * 1.4) : 0
      for (let x = cx - half; x <= cx + half; x++) {
        const ax = Math.abs(x - cx)
        if (y >= 15 && ax < notch) continue
        const arch = ax <= 2 ? 5 : ax <= 5 ? 5 : 4
        const isEdge = ax === half || y === 0 || y === 19 || (y >= 15 && ax === notch)
        const stripe = ax === 3 || ax === 6
        const c = isEdge
          ? (y < 2 ? P.brass : P.woodDark)
          : stripe
            ? P.azure
            : tone(P.canvas, ((x + y) % 2) * 8 - 4)
        m.set(x, y, arch, c)
        if (ax <= 5 && y >= 2 && y <= 14) m.set(x, y, arch - 1, tone(P.canvasShade, -8))
      }
    }
    // Central keel beam + brass nose cap
    m.box(cx, 0, 4, cx, 16, 6, (x, y, z) => (y <= 1 ? P.brass : z === 6 ? P.woodLight : P.wood))
    // Crossbar spar
    m.box(2, 9, 4, 14, 9, 4, P.woodDark)
    // Under-slung pilot trapeze bar (z=0..4) connected at y=7..9
    m.line6(cx, 7, 4, 4, 8, 1, P.woodDark)
    m.line6(cx, 7, 4, 12, 8, 1, P.woodDark)
    m.box(4, 8, 0, 12, 8, 1, (x, y, z) => (z === 0 ? P.leather : P.iron))
    m.line6(cx, 12, 4, cx, 8, 1, P.rope)
  },

  // 2. Angel Wings (12x15x1): sculpted feathered wing with gold spine and ivory/sky plumage
  'angel-wings.cub'(m) {
    for (let y = 0; y < 15; y++) {
      const top = y < 4 ? y : 3
      const right = y < 5 ? 11 : y < 10 ? 11 - (y - 4) : 11 - Math.floor((y - 3) * 0.9)
      for (let x = 0; x <= right; x++) {
        if (y === 0 && x > 8) continue
        if (y >= 12 && x < 2) continue
        if (y === 14 && x > 4) continue
        const featherBand = (x + y) % 3
        let c = P.ivory
        if (x <= 1 && y <= 11) c = y % 2 === 0 ? P.gold : P.brass
        else if (y <= 1 && x <= 9) c = P.gold
        else if (x >= right - 1 || y >= 11) c = featherBand === 0 ? P.sky : tone(P.ivory, -14)
        else if (featherBand === 0) c = mix(P.ivory, P.sky, 0.35)
        else if (x <= 3) c = mix(P.ivory, P.gold, 0.2)
        m.set(x, y, 0, c)
      }
    }
    // Ensure feather notches stay sculpted while 4-connected
    for (let y = 2; y <= 12; y++) m.set(2, y, 0, tone(P.ivory, -6))
  },

  // 3. Parachute (20x20x20): red/ivory/gold dome canopy + 4 shroud lines to harness ring
  'parachute.cub'(m) {
    const cx = 9.5, cy = 9.5
    // Thick curved dome shell z=12..19 (guaranteed 6-connected across curvature)
    for (let z = 12; z <= 19; z++) {
      const t = (z - 12) / 7
      const rOuter = 9.6 * Math.sqrt(Math.max(0.05, 1 - t * t * 0.92))
      const rInner = Math.max(0, rOuter - 2.4)
      for (let y = 0; y < 20; y++) {
        for (let x = 0; x < 20; x++) {
          const dist = Math.hypot(x - cx, y - cy)
          if (dist <= rOuter && (z >= 17 || dist >= rInner)) {
            const ang = Math.atan2(y - cy, x - cx)
            const sector = Math.floor(((ang + Math.PI) / (2 * Math.PI)) * 8) % 8
            let c = sector % 2 === 0 ? P.crimson : P.canvas
            if (z === 12) c = P.gold
            else if (z >= 18) c = P.brass
            else c = tone(c, (z - 15) * 4)
            m.set(x, y, z, c)
          }
        }
      }
    }
    // 4 6-connected shroud lines from canopy rim (z=12) down to wooden harness ring (z=2..3)
    const anchors = [
      [3, 3, 7, 7],
      [16, 3, 12, 7],
      [3, 16, 7, 12],
      [16, 16, 12, 12]
    ]
    for (const [ax, ay, bx, by] of anchors) {
      m.line6(ax, ay, 13, bx, by, 3, P.rope)
    }
    // Harness yoke & grip bar (z=0..3) directly attached to ring sides
    m.box(7, 7, 2, 12, 12, 3, (x, y, z) =>
      x === 7 || x === 12 || y === 7 || y === 12 ? (z === 3 ? P.brass : P.leather) : 0
    )
    m.box(7, 9, 1, 12, 10, 2, (x, y, z) => (z === 1 ? P.wood : P.leatherDark))
    m.box(8, 9, 0, 11, 10, 1, P.leatherDark)
  },

  // 4. Backpack (15x15x10): saddle-leather pack with brass buckles, side pockets & bedroll
  'backpack.cub'(m) {
    // Main leather body
    m.box(2, 3, 0, 12, 12, 7, (x, y, z) => {
      if ((x === 2 || x === 12) && (y === 3 || y === 12) && z === 7) return 0
      const seam = x === 2 || x === 12 || z === 0
      return seam ? P.leatherDark : tone(P.leather, (z - 3) * 4)
    })
    // Top flap overlapping front
    m.box(2, 2, 5, 12, 11, 8, (x, y, z) => {
      if (y === 2 && z < 5) return 0
      return z === 8 ? P.leatherLight : tone(P.leather, 8)
    })
    // Twin vertical straps + brass buckles on front (y=2)
    for (const sx of [4, 10]) {
      m.box(sx, 2, 2, sx, 2, 8, (x, y, z) => (z === 4 || z === 5 ? P.gold : P.leatherDark))
      m.box(sx, 12, 1, sx, 13, 7, P.leatherDark)
    }
    // Side pouches
    m.box(0, 5, 1, 1, 10, 5, (x, y, z) => (z === 5 ? P.leatherLight : P.leather))
    m.box(13, 5, 1, 14, 10, 5, (x, y, z) => (z === 5 ? P.leatherLight : P.leather))
    // Rolled canvas bedroll strapped on top (z=8..9)
    m.box(3, 6, 8, 11, 10, 9, (x, y, z) =>
      x === 4 || x === 10 ? P.leatherDark : (x === 3 || x === 11 ? P.canvasShade : P.canvas)
    )
    // Back shoulder straps (y=13..14)
    m.box(4, 13, 1, 5, 14, 6, P.leather)
    m.box(9, 13, 1, 10, 14, 6, P.leather)
    m.box(5, 13, 6, 9, 13, 6, P.brass)
  },

  // 5. Bag 1 (17x15x13): explorer canvas/leather satchel with front pouch & map roll
  'bag1.cub'(m) {
    m.box(2, 3, 0, 14, 12, 10, (x, y, z) => {
      if (z <= 1) return P.leatherDark
      const edge = x === 2 || x === 14
      return edge ? P.leather : tone(P.olive, (z - 5) * 4)
    })
    // Leather cover flap
    m.box(2, 2, 7, 14, 11, 11, (x, y, z) =>
      z === 11 ? P.leatherLight : (x === 2 || x === 14 ? P.leatherDark : P.leather)
    )
    // Front lower pocket
    m.box(5, 1, 1, 11, 2, 5, (x, y, z) => (z === 5 ? P.brass : tone(P.olive, -12)))
    // Straps & brass buckles
    for (const sx of [4, 12]) {
      m.box(sx, 2, 2, sx, 2, 11, (x, y, z) => (z === 6 ? P.gold : P.leatherDark))
    }
    // Side pockets
    m.box(0, 5, 2, 1, 10, 7, P.leather)
    m.box(15, 5, 2, 16, 10, 7, P.leather)
    // Map tube & brass caps on top (z=11..12)
    m.box(3, 7, 11, 13, 10, 12, (x, y, z) =>
      x <= 4 || x >= 12 ? P.brass : P.canvas
    )
    // Back straps
    m.box(4, 13, 2, 5, 14, 9, P.leatherDark)
    m.box(11, 13, 2, 12, 14, 9, P.leatherDark)
  },

  // 6. Bag 2 (22x12x14): wide courier duffel saddlebag with arched handle
  'bag2.cub'(m) {
    // Wide stitched body
    m.box(2, 2, 0, 19, 9, 10, (x, y, z) => {
      const border = x === 2 || x === 19 || z === 0 || z === 10
      return border ? P.leatherDark : tone(P.leather, ((x + z) % 2) * 6 - 3)
    })
    // Front arched flap + center brass crest clasp
    m.box(3, 1, 5, 18, 2, 10, (x, y, z) => (z === 10 ? P.leatherLight : tone(P.leather, 12)))
    m.box(9, 0, 4, 12, 1, 7, (x, y, z) => (x === 10 || x === 11 ? P.gold : P.brassDark))
    // Side gusset pockets
    m.box(0, 3, 2, 1, 8, 8, (x, y, z) => (z === 8 ? P.brass : P.leatherDark))
    m.box(20, 3, 2, 21, 8, 8, (x, y, z) => (z === 8 ? P.brass : P.leatherDark))
    // Decorative straps
    for (const sx of [5, 16]) {
      m.box(sx, 1, 1, sx, 1, 10, (x, y, z) => (z === 5 ? P.gold : P.leatherDark))
      m.box(sx, 10, 1, sx, 11, 9, P.leatherDark)
    }
    // Arched carry handle (z=11..13)
    m.box(7, 5, 11, 7, 6, 13, P.brass)
    m.box(14, 5, 11, 14, 6, 13, P.brass)
    m.box(7, 5, 13, 14, 6, 13, P.leatherLight)
  },

  // 7. Pouch 1 (10x11x12): cinched leather coin/herb belt pouch
  'pouch1.cub'(m) {
    // Rounded belly z=0..7
    for (let z = 0; z <= 7; z++) {
      const rad = z === 0 ? 3 : z <= 5 ? 4.3 : 3.5
      for (let y = 1; y <= 9; y++) {
        for (let x = 0; x < 10; x++) {
          if (Math.hypot(x - 4.5, y - 5) <= rad) {
            m.set(x, y, z, z <= 1 ? P.leatherDark : tone(P.leather, (z - 3) * 5))
          }
        }
      }
    }
    // Drawstring gold cinch collar z=8
    m.box(2, 3, 8, 7, 7, 8, P.gold)
    // Flared ruffled mouth z=9..11
    m.box(2, 2, 9, 7, 8, 10, (x, y, z) => (x === 2 || x === 7 || y === 2 || y === 8 ? P.leatherLight : P.leatherDark))
    m.box(3, 3, 11, 6, 7, 11, (x, y) => (x === 3 || x === 6 || y === 3 || y === 7 ? P.leatherLight : 0))
    // Front gold tag & back belt loop
    m.box(4, 1, 4, 5, 1, 6, P.gold)
    m.box(4, 9, 5, 5, 10, 9, P.leatherDark)
  },

  // 8. Quiver (7x10x20): leather arrow tube with brass bands + 4 fletched arrows
  'quiver.cub'(m) {
    // Tapered leather quiver body z=0..14
    for (let z = 0; z <= 14; z++) {
      const yMin = z < 4 ? 3 : 2
      const yMax = z < 4 ? 6 : 7
      const xMin = z < 3 ? 2 : 1
      const xMax = z < 3 ? 4 : 5
      for (let y = yMin; y <= yMax; y++) {
        for (let x = xMin; x <= xMax; x++) {
          const band = z === 0 || z === 5 || z === 10 || z === 14
          const rim = x === xMin || x === xMax || y === yMin || y === yMax
          if (z < 14 || rim) {
            m.set(x, y, z, band ? P.brass : tone(P.leather, (x - 3) * 5))
          }
        }
      }
    }
    // Cross-body strap loop on side
    m.box(2, 8, 3, 4, 9, 12, (x, y, z) => (z === 7 ? P.gold : P.leatherDark))
    // 4 fletched arrows protruding z=14..19
    const arrows = [
      [2, 3, P.crimson],
      [4, 3, P.ivory],
      [2, 6, P.gold],
      [4, 6, P.crimson]
    ]
    for (const [ax, ay, fletch] of arrows) {
      m.box(ax, ay, 13, ax, ay, 19, P.woodLight)
      m.set(ax === 2 ? ax - 1 : ax + 1, ay, 17, fletch)
      m.set(ax === 2 ? ax - 1 : ax + 1, ay, 18, fletch)
      m.set(ax, ay === 3 ? ay - 1 : ay + 1, 17, tone(fletch, -18))
      m.set(ax, ay === 3 ? ay - 1 : ay + 1, 18, tone(fletch, -18))
    }
  },

  // 9. Lantern 02 (10x10x9): compact warm-gold brass adventurer lantern
  'lantern02.cub'(m) {
    // Stepped iron/brass base z=0..1
    m.box(1, 1, 0, 8, 8, 1, (x, y, z) => (z === 1 ? P.brass : P.ironDark))
    // 4 corner brass pillars z=2..6
    for (const x of [2, 7]) for (const y of [2, 7]) m.box(x, y, 2, x, y, 6, P.brassDark)
    // Glowing warm amber glass & flame core z=2..6
    m.box(3, 3, 2, 6, 6, 5, (x, y, z) =>
      x >= 4 && x <= 5 && y >= 4 && y <= 5 && z >= 3 && z <= 4 ? P.fireCore : P.fireMid
    )
    m.box(4, 4, 5, 5, 5, 6, P.fireOut)
    // Stepped roof cap z=6..7 + bail handle z=8
    m.box(1, 1, 6, 8, 8, 6, (x, y) => (x === 1 || x === 8 || y === 1 || y === 8 ? P.iron : P.brass))
    m.box(2, 2, 7, 7, 7, 7, P.brass)
    m.box(3, 4, 8, 6, 5, 8, P.iron)
  },

  // 10. Lantern Green (10x10x12): tall emerald pagoda lantern
  'lantern-green.cub'(m) {
    // Pedestal base z=0..2
    m.box(1, 1, 0, 8, 8, 1, P.ironDark)
    m.box(2, 2, 2, 7, 7, 2, P.teal)
    // 4 wrought-iron corner bars z=3..8
    for (const x of [2, 7]) for (const y of [2, 7]) m.box(x, y, 3, x, y, 8, P.iron)
    // Luminous emerald crystal core z=3..8
    m.box(3, 3, 3, 6, 6, 7, (x, y, z) =>
      x >= 4 && x <= 5 && y >= 4 && y <= 5 && z >= 4 && z <= 6 ? P.greenCore : P.greenMid
    )
    m.box(4, 4, 7, 5, 5, 8, P.greenOut)
    // Pagoda cap z=8..10 + top hanging ring z=10..11
    m.box(0, 0, 8, 9, 9, 8, (x, y) => (x === 0 || x === 9 || y === 0 || y === 9 ? P.ironDark : P.teal))
    m.box(2, 2, 9, 7, 7, 9, P.iron)
    m.box(3, 3, 10, 6, 6, 10, P.brass)
    m.box(3, 4, 11, 6, 5, 11, (x) => (x === 3 || x === 6 ? P.brass : P.gold))
  },

  // 11. Wall Lantern (11x20x25): warm street lantern on scrolled wrought-iron wall bracket
  'wall-lantern.cub'(m) {
    // Wall backplate at y=18..19
    m.box(3, 18, 10, 7, 19, 23, (x, y, z) => (x === 5 ? P.brass : P.ironDark))
    // Top horizontal arm y=5..18, z=21..22 + diagonal scroll brace
    m.box(4, 5, 21, 6, 18, 22, P.iron)
    m.line6(5, 17, 13, 5, 9, 21, P.ironDark)
    m.box(4, 4, 22, 6, 6, 24, P.brass)
    // Hanging stem z=16..21
    m.box(5, 5, 16, 5, 5, 21, P.brassDark)
    // Lantern roof z=13..16
    m.box(1, 1, 13, 9, 9, 13, P.ironDark)
    m.box(2, 2, 14, 8, 8, 14, P.iron)
    m.box(3, 3, 15, 7, 7, 15, P.brass)
    m.box(4, 4, 16, 6, 6, 16, P.brassDark)
    // Cage pillars & warm amber glowing lantern body z=4..12
    for (const x of [2, 8]) for (const y of [2, 8]) m.box(x, y, 4, x, y, 12, P.ironDark)
    m.box(3, 3, 5, 7, 7, 11, (x, y, z) =>
      x >= 4 && x <= 6 && y >= 4 && y <= 6 && z >= 6 && z <= 9 ? P.fireCore : P.fireMid
    )
    m.box(4, 4, 11, 6, 6, 12, P.fireOut)
    // Base & bottom finial z=0..4
    m.box(2, 2, 3, 8, 8, 4, P.iron)
    m.box(3, 3, 2, 7, 7, 2, P.brassDark)
    m.box(5, 5, 0, 5, 5, 1, P.brass)
  },

  // 12. Green Wall Lantern (11x20x25): verdigris-brass arcane wall lantern with emerald flame
  'green-wall-lantern.cub'(m) {
    // Diamond-accented wall backplate y=18..19
    m.box(2, 18, 12, 8, 19, 22, (x, y, z) => (z === 17 || x === 5 ? P.teal : P.ironDark))
    // Curved gothic arm + lower support strut
    m.box(4, 5, 22, 6, 18, 23, P.teal)
    m.line6(5, 17, 14, 5, 8, 22, P.brassDark)
    m.box(4, 4, 23, 6, 6, 24, P.gold)
    // Chain stem
    m.box(5, 5, 16, 5, 5, 22, P.brass)
    // Domed lantern cap z=13..16
    m.box(0, 0, 13, 10, 10, 13, (x, y) => (x === 0 || x === 10 || y === 0 || y === 10 ? P.brassDark : P.teal))
    m.box(2, 2, 14, 8, 8, 14, P.iron)
    m.box(3, 3, 15, 7, 7, 15, P.teal)
    m.box(4, 4, 16, 6, 6, 16, P.gold)
    // Emerald cage & core z=4..12
    for (const x of [2, 8]) for (const y of [2, 8]) m.box(x, y, 4, x, y, 12, P.teal)
    m.box(3, 3, 5, 7, 7, 11, (x, y, z) =>
      x >= 4 && x <= 6 && y >= 4 && y <= 6 && z >= 6 && z <= 10 ? P.greenCore : P.greenMid
    )
    m.box(4, 4, 11, 6, 6, 12, P.greenOut)
    // Tapered base finial z=0..4
    m.box(2, 2, 3, 8, 8, 4, P.ironDark)
    m.box(3, 3, 2, 7, 7, 2, P.teal)
    m.box(4, 4, 1, 6, 6, 1, P.brassDark)
    m.set(5, 5, 0, P.gold)
  },

  // 13. Torch (6x6x17): hand torch with leather grip, iron sconce, blazing flame
  'torch.cub'(m) {
    // Handle z=0..9
    m.box(2, 2, 0, 3, 3, 9, (x, y, z) => {
      if (z === 0) return P.iron
      if (z >= 2 && z <= 5) return z % 2 === 0 ? P.leather : P.leatherDark
      return P.wood
    })
    // Iron brazier cup z=9..11
    m.box(1, 1, 9, 4, 4, 10, P.ironDark)
    m.box(0, 0, 11, 5, 5, 11, (x, y) => (x === 0 || x === 5 || y === 0 || y === 5 ? P.iron : P.ember))
    // Multi-layered flame z=11..16
    m.box(1, 1, 12, 4, 4, 13, (x, y) => (x >= 2 && x <= 3 && y >= 2 && y <= 3 ? P.fireCore : P.fireMid))
    m.box(1, 2, 14, 4, 3, 14, P.fireOut)
    m.box(2, 1, 14, 3, 4, 14, P.fireMid)
    m.box(2, 2, 15, 3, 3, 15, P.fireCore)
    m.set(2, 2, 16, P.fireMid)
    m.set(3, 3, 16, P.fireOut)
  },

  // 14-16. Wall Torches (6x16x19) — green, blue, yellow variants
  'torch-green.cub'(m) { buildWallTorch(m, P.ironDark, P.teal, P.greenOut, P.greenMid, P.greenCore, 0) },
  'torch-blue.cub'(m) { buildWallTorch(m, P.steel, P.iron, P.blueOut, P.blueMid, P.blueCore, 1) },
  'torch-yellow.cub'(m) { buildWallTorch(m, P.brassDark, P.gold, P.goldOut, P.goldMid, P.goldCore, 2) },

  // 17. Boat 2 (16x26x26): wooden sailboat with striped blue/cream sail & red pennant
  'boat2.cub'(m) {
    const cx = 7.5
    // Hull z=0..6, bow at y=0, stern at y=25
    for (let y = 0; y < 26; y++) {
      const bowFactor = y < 8 ? (y + 1) / 8 : y > 21 ? 1 - (y - 21) * 0.1 : 1
      for (let z = 0; z <= 6; z++) {
        const half = Math.max(1, Math.round((4.5 + z * 0.5) * bowFactor))
        const x0 = clamp(Math.floor(cx - half + 0.5), 0, 15)
        const x1 = clamp(Math.ceil(cx + half - 0.5), 0, 15)
        for (let x = x0; x <= x1; x++) {
          const shell = z <= 1 || x <= x0 + 1 || x >= x1 - 1 || y <= 1 || y >= 24
          if (shell) {
            const c = z === 6 ? P.woodLight : z === 4 ? P.brassDark : tone(P.wood, ((x + y) % 2) * 8 - 4)
            m.set(x, y, z, c)
          } else if (z === 2) {
            m.set(x, y, z, tone(P.pine, (y % 3) * 6 - 6))
          }
        }
      }
    }
    // Cross-benches
    for (const by of [8, 14, 20]) m.box(2, by, 4, 13, by + 1, 4, P.woodLight)
    // Rudder at stern
    m.box(7, 25, 0, 8, 25, 6, P.woodDark)
    // Central mast z=2..24
    m.box(7, 11, 2, 8, 12, 24, P.woodDark)
    // Yardarms at z=10 and z=22
    m.box(1, 10, 10, 14, 10, 10, P.wood)
    m.box(2, 10, 22, 13, 10, 22, P.wood)
    // Billowing canvas sail z=10..22 (connect each row to previous y for 6-connectivity)
    let prevY = 10
    for (let z = 10; z <= 22; z++) {
      const bulge = Math.round(Math.sin(((z - 10) / 12) * Math.PI) * 3)
      const y = 10 - bulge
      const xPad = z >= 19 ? 2 : 1
      const yLo = Math.min(y, prevY)
      const yHi = Math.max(y, prevY)
      for (let yy = yLo; yy <= yHi; yy++) {
        for (let x = xPad; x <= 15 - xPad; x++) {
          const stripe = z === 14 || z === 18
          m.set(x, yy, z, stripe ? P.azure : tone(P.canvas, (bulge - 1) * 6))
        }
      }
      prevY = y
      m.line6(7, 11, z, 7, y, z, P.rope)
    }
    // Red masthead pennant z=24..25
    m.box(7, 12, 24, 8, 18, 25, (x, y, z) => (y > 16 && z === 24 ? 0 : P.crimson))
  },

  // 18. Pirate Boat (15x36x16): sleek ebony/crimson corsair skiff with skull-banner sail
  'pirate-boat.cub'(m) {
    const cx = 7
    for (let y = 0; y < 36; y++) {
      const factor = y < 10 ? (y + 1) / 10 : y > 30 ? 1 - (y - 30) * 0.1 : 1
      for (let z = 0; z <= 6; z++) {
        const half = Math.max(1, Math.round((4.2 + z * 0.45) * factor))
        const x0 = clamp(cx - half, 0, 14)
        const x1 = clamp(cx + half, 0, 14)
        for (let x = x0; x <= x1; x++) {
          const shell = z <= 1 || x <= x0 + 1 || x >= x1 - 1 || y <= 1 || y >= 34
          if (shell) {
            let c = P.ebony
            if (z === 5) c = P.crimson
            else if (z === 6) c = P.brassDark
            else c = tone(P.ebony, ((x + y) % 2) * 8)
            m.set(x, y, z, c)
          } else if (z === 2) {
            m.set(x, y, z, P.woodDark)
          }
        }
      }
    }
    // Golden prow figurehead spike (y=0..3, z=6..8)
    m.line6(cx, 3, 6, cx, 0, 8, P.gold)
    // Crimson benches + treasure chest at stern
    for (const by of [11, 18, 24]) m.box(2, by, 4, 12, by + 1, 4, P.crimsonDark)
    m.box(4, 28, 2, 10, 32, 6, (x, y, z) => (z === 6 || x === 7 ? P.brass : P.wood))
    // Stern lantern post
    m.box(cx, 34, 6, cx, 34, 10, P.ironDark)
    m.box(cx - 1, 33, 9, cx + 1, 35, 11, (x, y, z) => (x === cx && y === 34 && z === 10 ? P.fireCore : P.fireMid))
    // Mast z=2..15 + dark crimson-trimmed pirate sail z=8..14
    m.box(cx, 15, 2, cx, 16, 15, P.woodDark)
    m.box(1, 14, 8, 13, 14, 8, P.ebony)
    m.box(2, 14, 14, 12, 14, 14, P.ebony)
    let prevY = 14
    for (let z = 8; z <= 14; z++) {
      const bulge = Math.round(Math.sin(((z - 8) / 6) * Math.PI) * 2)
      const y = 14 - bulge
      const yLo = Math.min(y, prevY)
      const yHi = Math.max(y, prevY)
      for (let yy = yLo; yy <= yHi; yy++) {
        for (let x = 2; x <= 12; x++) {
          const skull = z >= 10 && z <= 12 && x >= 6 && x <= 8
          const cross = (z === 9 || z === 13) && (x === 5 || x === 9)
          const c = skull || cross ? P.ivory : (x === 2 || x === 12 ? P.crimson : P.ironDark)
          m.set(x, yy, z, c)
        }
      }
      prevY = y
      m.line6(cx, 15, z, cx, y, z, P.rope)
    }
    m.box(cx, 16, 15, cx, 21, 15, P.crimson)
  },

  // 19. Airship (24x72x42): classic royal-blue & cream explorer sky-galleon
  'airship.cub'(m) {
    const cx = 11.5
    // Gondola sky-ship hull z=1..12, y=12..60
    for (let y = 12; y <= 60; y++) {
      const t = (y - 12) / 48
      const bow = t < 0.2 ? t / 0.2 : t > 0.85 ? (1 - t) / 0.15 : 1
      for (let z = 1; z <= 12; z++) {
        const half = Math.max(1, Math.round((4.5 + z * 0.4) * Math.max(0.2, bow)))
        const x0 = clamp(Math.floor(cx - half + 0.5), 3, 20)
        const x1 = clamp(Math.ceil(cx + half - 0.5), 3, 20)
        for (let x = x0; x <= x1; x++) {
          const shell = z <= 2 || x <= x0 + 1 || x >= x1 - 1 || y <= 14 || y >= 58
          if (shell) {
            let c = tone(P.wood, ((x + y) % 2) * 8 - 4)
            if (z === 9) c = P.brass
            else if (z === 12) c = P.woodLight
            else if (z <= 2) c = P.woodDark
            m.set(x, y, z, c)
          } else if (z === 7) {
            m.set(x, y, z, P.pine)
          }
        }
      }
    }
    // Stern bridge cabin
    m.box(7, 46, 7, 16, 56, 14, (x, y, z) =>
      z === 14 ? P.royal : (z === 11 && (x === 9 || x === 14) ? P.fireMid : P.woodLight)
    )
    // Twin side paddle propellers (x=0..4 and x=19..23)
    for (const side of [-1, 1]) {
      const px = side < 0 ? 1 : 22
      m.box(side < 0 ? 1 : 17, 34, 7, side < 0 ? 6 : 22, 37, 8, P.brass)
      m.box(px, 31, 5, px, 40, 10, (x, y, z) =>
        (y === 35 || y === 36 || z === 7 || z === 8) ? P.woodLight : 0
      )
    }
    // Massive dirigible balloon envelope z=20..40, y=2..69 (thick 6-connected shell)
    for (let y = 2; y <= 69; y++) {
      const yn = (y - 35.5) / 34
      const env = Math.sqrt(Math.max(0, 1 - yn * yn))
      if (env <= 0.05) continue
      const rx = 10.5 * env
      const rz = 9.8 * env
      for (let z = 20; z <= 40; z++) {
        const zn = (z - 30) / Math.max(0.5, rz)
        if (Math.abs(zn) > 1) continue
        const xSpan = rx * Math.sqrt(Math.max(0, 1 - zn * zn))
        const x0 = clamp(Math.floor(cx - xSpan + 0.5), 1, 22)
        const x1 = clamp(Math.ceil(cx + xSpan - 0.5), 1, 22)
        for (let x = x0; x <= x1; x++) {
          const outer = x <= x0 + 1 || x >= x1 - 1 || Math.abs(zn) > 0.72 || y <= 6 || y >= 65
          if (!outer) continue
          let c = Math.floor((y - 2) / 6) % 2 === 0 ? P.canvas : P.royal
          if (z === 30) c = P.gold
          else if (y <= 5 || y >= 66) c = P.brass
          m.set(x, y, z, c)
        }
      }
    }
    // Tail stabilizer fins on balloon (y=55..70)
    m.box(11, 56, 35, 12, 69, 41, (x, y, z) => (z === 41 ? P.gold : P.crimson))
    m.box(11, 56, 19, 12, 67, 25, P.crimson)
    m.box(0, 56, 29, 23, 68, 31, (x, y) => (x <= 1 || x >= 22 ? P.gold : P.royal))
    // Rigging struts connecting gondola (z=7..12) solidly into balloon (z=21..25)
    for (const ry of [20, 35, 50]) {
      m.box(6, ry, 7, 7, ry, 24, P.rope)
      m.box(16, ry, 7, 17, ry, 24, P.rope)
      m.box(6, ry, 22, 17, ry, 24, P.brassDark)
      m.box(6, ry, 7, 17, ry, 8, P.woodDark)
    }
  },

  // 20. Steel Empire Airship (32x140x55): armored ironclad zeppelin dreadnought
  'steel-empire-airship.cub'(m) {
    const cx = 15.5
    // Heavy steel warship gondola hull z=2..17, y=16..124
    for (let y = 16; y <= 124; y++) {
      const t = (y - 16) / 108
      const factor = t < 0.16 ? 0.15 + (t / 0.16) * 0.85 : t > 0.86 ? 0.25 + ((1 - t) / 0.14) * 0.75 : 1
      for (let z = 2; z <= 17; z++) {
        const half = Math.max(1, Math.round((6.5 + (z - 2) * 0.25) * factor))
        const x0 = clamp(Math.floor(cx - half + 0.5), 4, 27)
        const x1 = clamp(Math.ceil(cx + half - 0.5), 4, 27)
        for (let x = x0; x <= x1; x++) {
          const shell = z <= 3 || z >= 16 || x <= x0 + 1 || x >= x1 - 1 || y <= 18 || y >= 122
          if (!shell) continue
          let c = tone(P.ironDark, ((y >> 2) % 2) * 10)
          if (z === 13 || z === 14) c = P.crimsonDark
          else if (z === 17) c = P.iron
          else if (y % 12 === 0) c = P.steel
          m.set(x, y, z, c)
        }
      }
    }
    // Armored ram prow at y=9..18, z=8..13
    m.line6(15, 18, 10, 15, 9, 12, P.steel)
    m.line6(16, 18, 10, 16, 9, 12, P.steel)
    // Side engine pods with glowing ember thrusters (y=58..84)
    for (const side of [-1, 1]) {
      const xA = side < 0 ? 1 : 26
      const xB = side < 0 ? 5 : 30
      m.box(side < 0 ? 4 : 23, 66, 9, side < 0 ? 8 : 27, 74, 12, P.iron)
      m.box(xA, 58, 7, xB, 84, 14, (x, y, z) =>
        y === 84 ? P.fireMid : (y === 58 ? P.brass : (z === 10 || z === 11 ? P.crimson : P.ironDark))
      )
    }
    // Colossal armored zeppelin envelope z=25..53, y=2..137 (thick 6-connected shell)
    for (let y = 2; y <= 137; y++) {
      const yn = (y - 69.5) / 68
      const env = Math.sqrt(Math.max(0, 1 - yn * yn))
      if (env <= 0.04) continue
      const rx = 14.5 * env
      const rz = 13.5 * env
      for (let z = 25; z <= 53; z++) {
        const zn = (z - 39) / Math.max(0.5, rz)
        if (Math.abs(zn) > 1) continue
        const xSpan = rx * Math.sqrt(Math.max(0, 1 - zn * zn))
        const x0 = clamp(Math.floor(cx - xSpan + 0.5), 1, 30)
        const x1 = clamp(Math.ceil(cx + xSpan - 0.5), 1, 30)
        for (let x = x0; x <= x1; x++) {
          const outer = x <= x0 + 1 || x >= x1 - 1 || Math.abs(zn) > 0.74 || y <= 8 || y >= 131
          if (!outer) continue
          let c = y % 14 < 2 ? P.steel : P.ironDark
          if (z >= 38 && z <= 40) c = P.crimson
          else if (z === 41 || z === 37) c = P.brassDark
          else if (y <= 6 || y >= 133) c = P.brass
          m.set(x, y, z, c)
        }
      }
    }
    // Broad armored tail fins (y=112..138)
    m.box(15, 112, 46, 16, 136, 54, (x, y, z) => (z === 54 ? P.brass : P.crimsonDark))
    m.box(15, 112, 23, 16, 133, 30, P.crimsonDark)
    m.box(0, 112, 38, 31, 135, 40, (x) => (x <= 1 || x >= 30 ? P.brass : P.iron))
    // 5 pairs of steel truss struts bridging gondola (z=16) cleanly into envelope (z=30)
    for (const ry of [30, 50, 70, 90, 110]) {
      m.box(8, ry, 16, 10, ry + 1, 31, P.iron)
      m.box(21, ry, 16, 23, ry + 1, 31, P.iron)
      m.box(8, ry, 29, 23, ry, 31, P.brassDark)
      m.box(8, ry, 16, 23, ry, 17, P.steel)
    }
  },

  // 21. Anchor (16x2x13): forged iron ship anchor with wooden stock & barbed flukes
  'anchor.cub'(m) {
    // Central vertical shank x=7..8, z=1..11
    m.box(7, 0, 1, 8, 1, 10, (x, y, z) => (z <= 2 ? P.steel : P.iron))
    // Top eye ring z=10..12
    m.box(6, 0, 10, 9, 1, 12, (x, y, z) => (x >= 7 && x <= 8 && z === 11 ? 0 : P.brass))
    // Horizontal timber & brass stock z=8..9
    m.box(3, 0, 8, 12, 1, 9, (x) => (x <= 4 || x >= 11 ? P.brassDark : P.wood))
    // Curved flukes left & right z=0..5
    m.line6(7, 0, 1, 1, 0, 5, P.ironDark)
    m.line6(7, 1, 1, 1, 1, 5, P.iron)
    m.line6(8, 0, 1, 14, 0, 5, P.ironDark)
    m.line6(8, 1, 1, 14, 1, 5, P.iron)
    // Sharp barbed fluke tips
    m.box(0, 0, 4, 2, 1, 6, P.steel)
    m.box(13, 0, 4, 15, 1, 6, P.steel)
    m.box(6, 0, 0, 9, 1, 1, P.ironDark)
  },

  // 22. Reins (16x1x16): flat 1-voxel leather bridle & looped reins with brass rings
  'reins.cub'(m) {
    // Outer U-shaped leather reins loop
    m.line6(3, 0, 14, 12, 0, 14, P.leather)
    m.line6(3, 0, 14, 2, 0, 4, P.leather)
    m.line6(12, 0, 14, 13, 0, 4, P.leather)
    m.line6(2, 0, 4, 7, 0, 1, P.leatherDark)
    m.line6(13, 0, 4, 8, 0, 1, P.leatherDark)
    m.box(6, 0, 0, 9, 0, 2, P.leatherLight)
    // Horizontal browband & noseband
    m.box(3, 0, 10, 12, 0, 11, (x) => (x === 7 || x === 8 ? P.gold : P.leatherLight))
    m.box(3, 0, 5, 12, 0, 6, P.leatherDark)
    // Brass bit rings on left & right cheeks
    m.box(1, 0, 4, 3, 0, 7, (x, y, z) => (x === 2 && z === 5 ? 0 : P.gold))
    m.box(12, 0, 4, 14, 0, 7, (x, y, z) => (x === 13 && z === 5 ? 0 : P.gold))
    // Center cheek strap
    m.box(7, 0, 6, 8, 0, 14, P.leather)
  },

  // 23. Climbing Spikes (12x13x6): leather gauntlet cuff + twin forged-steel climbing claws
  'climbing-spikes.cub'(m) {
    // Leather cuff & palm strap at y=6..12
    m.box(1, 6, 1, 10, 12, 4, (x, y, z) =>
      y === 9 ? P.brass : (z === 4 ? P.leatherLight : P.leather)
    )
    // Iron crossbar mount y=4..6
    m.box(0, 4, 1, 11, 6, 4, (x, y, z) => (z === 4 ? P.steel : P.ironDark))
    // 3 curved steel climbing spikes projecting forward y=0..4
    for (const sx of [1, 5, 9]) {
      m.box(sx, 2, 2, sx + 1, 4, 4, P.iron)
      m.line6(sx, 2, 3, sx, 0, 0, P.steel)
      m.line6(sx + 1, 2, 3, sx + 1, 0, 0, P.silver)
    }
    // Brass rivets on cuff
    m.set(3, 9, 5, P.gold)
    m.set(8, 9, 5, P.gold)
  },

  // 24. Compass 2 (29x29x15): ornate brass navigator's compass with cardinal rose & red-north needle
  'compass2.cub'(m) {
    const cx = 14, cy = 14
    // Circular brass case z=0..9 (low beveled bezel so dial & needle stay clearly visible)
    for (let z = 0; z <= 9; z++) {
      for (let y = 2; y <= 26; y++) {
        for (let x = 2; x <= 26; x++) {
          const dist = Math.hypot(x - cx, y - cy)
          if (dist > 12.4) continue
          if (z <= 5) {
            m.set(x, y, z, dist > 10.6 ? P.brassDark : tone(P.brass, (z - 3) * 6))
          } else if (z === 6) {
            // Dial plate
            m.set(x, y, z, dist > 10.3 ? P.brass : (dist > 9.3 ? P.royal : P.ivory))
          } else if (dist > 10.2 && dist <= 12.2 && z <= 8) {
            // Raised beveled bezel rim
            m.set(x, y, z, z === 8 ? P.gold : P.brassDark)
          }
        }
      }
    }
    // Cardinal rose markings on dial z=7
    for (let k = -8; k <= 8; k++) {
      m.set(cx + k, cy, 7, Math.abs(k) >= 6 ? P.gold : P.royal)
      m.set(cx, cy + k, 7, Math.abs(k) >= 6 ? P.gold : P.royal)
    }
    for (let k = -5; k <= 5; k++) {
      m.set(cx + k, cy + k, 7, P.brassDark)
      m.set(cx + k, cy - k, 7, P.brassDark)
    }
    // Center pivot pin & bold red-north / silver-south needle z=7..9
    m.box(cx - 1, cy - 1, 7, cx + 1, cy + 1, 9, P.gold)
    m.line6(cx, cy, 8, cx, cy - 8, 8, P.crimson)
    m.line6(cx - 1, cy - 1, 8, cx, cy - 7, 8, P.crimson)
    m.line6(cx + 1, cy - 1, 8, cx, cy - 7, 8, P.crimson)
    m.line6(cx, cy, 8, cx, cy + 8, 8, P.silver)
    m.line6(cx - 1, cy + 1, 8, cx, cy + 7, 8, P.steel)
    m.line6(cx + 1, cy + 1, 8, cx, cy + 7, 8, P.steel)
    // Top crown stem & suspension ring at y=0..3, z=6..14
    m.box(12, 1, 6, 16, 3, 9, P.brassDark)
    m.box(11, 0, 9, 17, 2, 14, (x, y, z) =>
      x >= 13 && x <= 15 && z >= 10 && z <= 13 ? 0 : P.gold
    )
  },

  // 25. Pet Whistle (6x18x6): carved ivory/brass pet whistle with sound notch & ring
  'pet-whistle.cub'(m) {
    // Mouthpiece y=0..4
    m.box(2, 0, 2, 3, 4, 3, P.brass)
    // Main carved ivory & brass chamber y=5..14
    m.box(1, 5, 1, 4, 14, 4, (x, y, z) => {
      if (y === 7 && z === 4 && (x === 2 || x === 3)) return 0 // sound fipple notch
      if (y === 5 || y === 10 || y === 14) return P.gold
      if (x === 1 || x === 4) return tone(P.ivory, -14)
      return P.ivory
    })
    // Accent gem on top
    m.box(2, 11, 5, 3, 12, 5, P.teal)
    // Tail lanyard eyelet y=15..17
    m.box(2, 15, 2, 3, 17, 3, P.brassDark)
    m.set(1, 16, 2, P.gold)
    m.set(4, 16, 2, P.gold)
  },

  // 26. Whistle (3x21x3): slim silver signal whistle with gold bands
  'whistle.cub'(m) {
    m.box(1, 0, 1, 1, 3, 1, P.silver)
    m.box(0, 4, 0, 2, 18, 2, (x, y, z) => {
      if ((y === 7 || y === 8) && z === 2 && x === 1) return 0
      if (y === 4 || y === 11 || y === 17) return P.gold
      return z === 2 ? P.silver : P.steel
    })
    m.box(0, 19, 1, 2, 20, 1, (x, y) => (x === 1 && y === 19 ? 0 : P.brass))
  },

  // 27. Flute (30x3x3): rosewood transverse flute with gold ferrules & silver keys
  'flute.cub'(m) {
    m.box(0, 0, 0, 29, 2, 2, (x, y, z) => {
      if (x === 0 || x === 1 || x === 8 || x === 18 || x === 28 || x === 29) return P.gold
      if (x === 5 && z === 2 && y === 1) return P.ivory // embouchure plate
      if (z === 2 && y === 1 && [11, 13, 15, 19, 21, 23].includes(x)) return P.silver
      return z === 2 ? P.woodLight : tone(P.woodDark, (x % 2) * 8)
    })
  },

  // 28. Bell (12x12x17): brass handbell with hardwood handle & internal clapper
  'bell.cub'(m) {
    const cx = 5.5, cy = 5.5
    // Flared brass bell skirt z=2..10
    for (let z = 2; z <= 10; z++) {
      const t = (z - 2) / 8
      const rOuter = 5.8 - t * 3.1
      const rInner = Math.max(0, rOuter - 1.4)
      for (let y = 0; y < 12; y++) {
        for (let x = 0; x < 12; x++) {
          const dist = Math.hypot(x - cx, y - cy)
          if (dist <= rOuter && (z >= 9 || dist >= rInner)) {
            let c = z === 3 || z === 8 ? P.gold : tone(P.brass, (z - 6) * 5)
            if (z === 2) c = P.brassDark
            m.set(x, y, z, c)
          }
        }
      }
    }
    // Internal clapper rod connected to crown (z=9) down to striker ball (z=0..2)
    m.box(5, 5, 1, 6, 6, 9, P.ironDark)
    m.box(5, 5, 0, 6, 6, 1, P.silver)
    // Turned hardwood handle z=11..16 with gold collar & pommel
    m.box(4, 4, 11, 7, 7, 11, P.gold)
    m.box(5, 5, 12, 6, 6, 15, P.woodDark)
    m.box(4, 4, 15, 7, 7, 16, (x, y, z) => (z === 16 ? P.gold : P.wood))
  },

  // 29. Harp (17x3x20): Celtic wooden & gold lap harp with silver strings
  'harp.cub'(m) {
    // Base pedestal z=0..2
    m.box(1, 0, 0, 14, 2, 2, (x, y, z) => (z === 0 ? P.woodDark : P.wood))
    // Carved vertical golden forepillar x=1..3, z=2..18
    m.box(1, 0, 2, 3, 2, 18, (x, y, z) => (z % 4 === 0 ? P.gold : P.brass))
    // Angled soundbox from (13, 2) up to (15, 16)
    for (let z = 2; z <= 16; z++) {
      const sx = Math.round(12 + ((z - 2) / 14) * 3)
      m.box(sx, 0, z, Math.min(16, sx + 1), 2, z, (x, y) => (y === 1 ? P.woodLight : P.wood))
    }
    // Curved swan-neck crown across top z=16..19
    for (let x = 1; x <= 15; x++) {
      const arch = Math.round(17 + Math.sin(((x - 1) / 14) * Math.PI) * 2)
      m.box(x, 0, arch - 1, x, 2, arch, (xx, yy, zz) => (zz === arch ? P.gold : P.brassDark))
    }
    // 5 vertical shimmering silver strings at y=1
    for (const sx of [5, 7, 9, 11, 13]) {
      const arch = Math.round(17 + Math.sin(((sx - 1) / 14) * Math.PI) * 2)
      m.box(sx, 1, 2, sx, 1, arch - 1, sx % 4 === 1 ? P.goldCore : P.silver)
    }
  },

  // 30. Fiddle (21x27x6): warm-amber figure-8 violin with scroll, f-holes, bridge & strings
  'fiddle.cub'(m) {
    const cx = 10
    // Figure-8 soundbox y=10..26, z=1..4
    for (let y = 10; y <= 26; y++) {
      const upper = Math.exp(-Math.pow((y - 14) / 3.8, 2)) * 7.2
      const lower = Math.exp(-Math.pow((y - 22) / 4.4, 2)) * 9.5
      const half = Math.max(3, Math.round(Math.max(upper, lower)))
      for (let x = cx - half; x <= cx + half; x++) {
        for (let z = 1; z <= 4; z++) {
          const edge = x === cx - half || x === cx + half || y === 10 || y === 26
          const fhole = z === 4 && (Math.abs(x - cx) === 4) && y >= 17 && y <= 20
          let c = edge ? P.woodDark : (z === 4 ? P.woodLight : P.wood)
          if (fhole) c = P.ebony
          m.set(x, y, z, c)
        }
      }
    }
    // Neck, fingerboard & scroll pegbox y=0..13
    m.box(9, 3, 2, 11, 13, 4, (x, y, z) => (z === 4 ? P.ebony : P.woodDark))
    m.box(8, 0, 2, 12, 3, 5, (x, y, z) => (y === 0 ? P.gold : P.woodDark))
    // Tuning pegs
    m.set(7, 1, 3, P.ebony)
    m.set(13, 1, 3, P.ebony)
    m.set(7, 2, 3, P.ebony)
    m.set(13, 2, 3, P.ebony)
    // Ebony tailpiece, chinrest & bridge
    m.box(9, 21, 5, 11, 25, 5, P.ebony)
    m.box(4, 22, 5, 8, 25, 5, P.leatherDark)
    m.box(8, 18, 5, 12, 18, 5, P.pine)
    // Fine strings along z=5 from pegbox to tailpiece
    m.box(9, 3, 5, 9, 21, 5, P.silver)
    m.box(11, 3, 5, 11, 21, 5, P.silver)
  },

  // 31. Lute (26x6x12): pear-shaped Renaissance lute with striped bowl & rosette
  'lute.cub'(m) {
    const cz = 5.5
    // Pear-shaped vaulted body x=10..25
    for (let x = 10; x <= 25; x++) {
      const t = (x - 10) / 15
      const rad = Math.sin(Math.pow(t, 0.72) * Math.PI) * 5.6
      const z0 = clamp(Math.floor(cz - rad + 0.5), 0, 11)
      const z1 = clamp(Math.ceil(cz + rad - 0.5), 0, 11)
      for (let z = z0; z <= z1; z++) {
        const zn = (z - cz) / Math.max(0.8, rad)
        const depth = Math.max(1, Math.round(Math.sqrt(Math.max(0, 1 - zn * zn)) * 4.5))
        for (let y = 1; y <= 1 + depth; y++) {
          let c = y === 1 ? P.pine : (z % 2 === 0 ? P.wood : P.woodDark)
          if (y === 1 && (z === z0 || z === z1)) c = P.woodDark
          m.set(x, y, z, c)
        }
      }
    }
    // Ornate rosette soundhole & bridge on soundboard (y=0..1)
    m.box(16, 1, 4, 19, 1, 7, (x, y, z) =>
      (x === 17 || x === 18) && (z === 5 || z === 6) ? P.ebony : P.gold
    )
    m.box(21, 0, 3, 21, 1, 8, P.ebony)
    // Neck x=3..11 + angled pegbox x=0..3
    m.box(3, 1, 4, 11, 3, 7, (x, y) => (y === 1 ? P.ebony : P.woodDark))
    m.box(0, 2, 4, 3, 5, 7, (x, y, z) => (z === 4 || z === 7 ? P.brass : P.woodDark))
    // Strings at y=0
    m.box(3, 0, 5, 21, 0, 5, P.silver)
    m.box(3, 0, 6, 21, 0, 6, P.silver)
  },

  // 32. Iron Pickaxe (7x17x26): forged iron curved mining pickaxe with leather grip
  'iron-pickaxe.cub'(m) {
    // Hardwood shaft x=2..4, y=7..9, z=0..24
    m.box(2, 7, 0, 4, 9, 24, (x, y, z) => {
      if (z === 0) return P.brass
      if (z >= 2 && z <= 8) return z % 2 === 0 ? P.leather : P.leatherDark
      if (z >= 21) return P.ironDark
      return x === 3 ? P.woodLight : P.wood
    })
    // Forged steel collar head block z=20..24
    m.box(1, 5, 20, 5, 11, 24, (x, y, z) => (z === 24 ? P.steel : P.iron))
    // Sweeping front pick tine (y=0..5, curving down from z=23 to z=18)
    for (let y = 0; y <= 5; y++) {
      const zMid = Math.round(18 + (y / 5) * 4.5)
      const thick = y <= 1 ? 0 : 1
      m.box(2, y, zMid - thick, 4, y, zMid + 1, (x, yy, zz) =>
        yy <= 1 ? P.silver : (zz >= zMid ? P.steel : P.ironDark)
      )
    }
    // Sweeping back chisel blade (y=11..16, curving down from z=23 to z=19)
    for (let y = 11; y <= 16; y++) {
      const zMid = Math.round(22.5 - ((y - 11) / 5) * 3.5)
      m.box(1, y, zMid - 1, 5, y, zMid + 1, (x, yy, zz) =>
        yy >= 15 ? P.silver : (zz >= zMid ? P.steel : P.ironDark)
      )
    }
    // Crown iron cap z=25
    m.box(2, 7, 25, 4, 9, 25, P.steel)
  },

  // 33. Campfire (35x35x12): cobblestone firepit ring, glowing ash hearth, crossed logs & leaping flames
  'campfire.cub'(m) {
    const cx = 17, cy = 17
    // Circular ash & ember hearth base (z=0) connecting all stones & logs cleanly
    for (let y = 1; y <= 33; y++) {
      for (let x = 1; x <= 33; x++) {
        const dist = Math.hypot(x - cx, y - cy)
        if (dist <= 16.5) {
          let c = P.ash
          if (dist < 8 && (x + y) % 3 === 0) c = P.ember
          else if (dist > 12) c = P.stoneDark
          m.set(x, y, 0, c)
        }
      }
    }
    // Ring of 12 sculpted cobblestones (r ~ 14..16.5, z=0..3)
    for (let k = 0; k < 12; k++) {
      const ang = (k / 12) * Math.PI * 2
      const sx = Math.round(cx + Math.cos(ang) * 14.5)
      const sy = Math.round(cy + Math.sin(ang) * 14.5)
      const h = 2 + (k % 2)
      for (let z = 1; z <= h; z++) {
        for (let dy = -2; dy <= 2; dy++) {
          for (let dx = -2; dx <= 2; dx++) {
            if (Math.abs(dx) + Math.abs(dy) <= (z === h ? 2 : 3)) {
              const moss = z === h && k % 3 === 0 && dx === 0
              m.set(sx + dx, sy + dy, z, moss ? P.moss : tone(P.stone, (k % 3 - 1) * 12))
            }
          }
        }
      }
    }
    // Crossed split-oak firewood logs (z=1..4)
    for (const [x0, y0, x1, y1, zBase] of [
      [8, 17, 26, 17, 1],
      [17, 8, 17, 26, 1],
      [10, 10, 24, 24, 2],
      [24, 10, 10, 24, 2]
    ]) {
      m.line6(x0, y0, zBase, x1, y1, zBase + 1, (x, y, z) => {
        for (let dz = 0; dz <= 1; dz++) {
          for (let dx = -1; dx <= 1; dx++) {
            const dist = Math.hypot(x - cx, y - cy)
            const c = dist < 4.5 ? P.ember : (dz === 1 ? P.woodLight : P.woodDark)
            m.set(x + dx, y, z + dz, c)
          }
        }
        return P.wood
      })
    }
    // Multi-layered dancing campfire flames (z=2..11)
    for (let z = 2; z <= 11; z++) {
      const t = (z - 2) / 9
      const rad = 7.2 * (1 - t * 0.85)
      for (let y = 9; y <= 25; y++) {
        for (let x = 9; x <= 25; x++) {
          const dist = Math.hypot(x - cx, y - cy)
          const flicker = Math.sin(x * 0.9 + z * 0.7) * 0.9 + Math.cos(y * 0.8 - z * 0.6) * 0.9
          if (dist <= rad + flicker * 0.65) {
            let c = P.fireOut
            if (dist < rad * 0.45 && z <= 8) c = P.fireCore
            else if (dist < rad * 0.75) c = P.fireMid
            m.set(x, y, z, c)
          }
        }
      }
    }
    // Guarantee flame peak connected to central core
    m.box(cx, cy, 2, cx, cy, 11, (x, y, z) => (z <= 7 ? P.fireCore : P.fireMid))
  }
}

function buildWallTorch(m, metalDark, metalTrim, fOut, fMid, fCore, variant) {
  // Wall mounting plate at y=14..15, z=3..11
  m.box(1, 14, 3, 4, 15, 11, (x, y, z) => (z === 3 || z === 11 ? metalTrim : metalDark))
  // Horizontal sconce arm y=7..14, z=6..7
  m.box(2, 7, 6, 3, 14, 7, metalDark)
  // Angled wooden torch shaft climbing from (y=11,z=1) to (y=5,z=11)
  for (let z = 1; z <= 11; z++) {
    const y = Math.round(11 - ((z - 1) / 10) * 6)
    const band = z === 6 || z === 7 || z === 11
    m.box(2, y, z, 3, y + 1, z, band ? metalTrim : P.wood)
  }
  // Brazier cup at y=3..8, z=11..12
  m.box(1, 3, 11, 4, 8, 12, (x, y, z) =>
    z === 12 && x >= 2 && x <= 3 && y >= 4 && y <= 7 ? fOut : metalDark
  )
  // Sculpted arcane/solar flame z=13..18 with distinct crown per variant
  m.box(1, 4, 13, 4, 7, 14, (x, y) => (x >= 2 && x <= 3 && y >= 5 && y <= 6 ? fCore : fMid))
  m.box(2, 4, 15, 3, 7, 15, fMid)
  m.box(2, 5, 16, 3, 6, 17, (x, y, z) => (z === 16 ? fCore : fOut))
  if (variant === 0) {
    m.set(2, 5, 18, fMid)
    m.set(3, 6, 18, fCore)
  } else if (variant === 1) {
    m.box(2, 5, 18, 3, 5, 18, fCore)
    m.set(1, 5, 15, fOut)
    m.set(4, 6, 15, fOut)
  } else {
    m.box(2, 5, 18, 3, 6, 18, fMid)
    m.set(2, 4, 16, fOut)
    m.set(3, 7, 16, fOut)
  }
}

const seen = new Set()
for (const row of rows) {
  const [name, W, H, D] = row.split(',')
  const w = +W, h = +H, d = +D
  const fn = builders[name]
  assert(fn, `Missing builder for ${name}`)
  const m = makeCanvas(name, w, h, d)
  fn(m)
  m.verifyConnected()
  fs.writeFileSync(path.join(out, name), m.buf)
  seen.add(name)
}
assert.equal(seen.size, 33)
console.log('Generated 33 connected Adventure Gear CUB models in', out)
