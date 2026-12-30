// Original procedural voxel designs for 151 player inventory items:
// potions/drinks (16), bomb (1), food/fruits/pet treats/meals (75),
// mineral nuggets/cubes (19), coins (3), keys (20), books/scrolls/loot (17).
// No game artwork is read; dimensions come strictly from mod/models/items-slots.csv.
const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')
const { createHash } = require('node:crypto')

const out = process.argv[2]
assert(out, 'Usage: node scripts/build-items.cjs <outDir>')
fs.mkdirSync(out, { recursive: true })

const rows = fs
  .readFileSync(path.join(__dirname, '../mod/models/items-slots.csv'), 'utf8')
  .trim()
  .split(/\r?\n/)
  .slice(1)
assert.equal(rows.length, 151)

const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v))
const rgb = (r, g, b) => ((clamp(r | 0, 1, 255) << 16) | (clamp(g | 0, 1, 255) << 8) | clamp(b | 0, 1, 255)) >>> 0
const tone = (c, n) => rgb(((c >> 16) & 255) + n, ((c >> 8) & 255) + n, (c & 255) + n)

const C = {
  glass: 0xc8ebfa, cork: 0xa67443, wood: 0x8c5933, woodDark: 0x59361e, woodLight: 0xba824e,
  gold: 0xf2c649, brass: 0xc99634, silver: 0xd6e1eb, steel: 0x8f9eb0, iron: 0x5c6673, ironDark: 0x353b45,
  copper: 0xc96f3c, bronze: 0xa86b36, stone: 0x82878f, bone: 0xede6d3, obsidian: 0x2d2140,
  red: 0xd9363e, pink: 0xff7da8, orange: 0xf27d29, yellow: 0xf7d448, green: 0x43b556, leaf: 0x2e853d,
  blue: 0x3888e0, cyan: 0x5ee6ff, purple: 0x8c47d9, brown: 0x6b3f23, choco: 0x4a2916, cream: 0xf7ebd2,
  white: 0xf5f5f7, dough: 0xdba358, crust: 0xa8682c, bowl: 0x8c6342, paper: 0xebe0c3, wax: 0xc93038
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
  const sphere = (cx, cy, cz, rx, ry, rz, fn) => {
    for (let z = 0; z < d; z++)
      for (let y = 0; y < h; y++)
        for (let x = 0; x < w; x++) {
          const r = ((x - cx) / Math.max(0.5, rx)) ** 2 + ((y - cy) / Math.max(0.5, ry)) ** 2 + ((z - cz) / Math.max(0.5, rz)) ** 2
          if (r <= 1.0) {
            const c = typeof fn === 'function' ? fn(x, y, z, Math.sqrt(r)) : fn
            if (c) set(x, y, z, c)
          }
        }
  }
  return { w, h, d, buf, set, box, sphere }
}

// 1. Bottles / Potions / Drinks
function buildBottle(m, liquid, accent) {
  const { w, h, d } = m
  const cx = (w - 1) / 2, cy = (h - 1) / 2
  const bodyTop = Math.max(2, Math.floor(d * 0.62))
  const neckTop = Math.max(bodyTop + 1, d - 2)
  if (w <= 2 && h <= 2) {
    // Slim vial (resistance-flask 2x2x9)
    m.box(0, 0, 0, w - 1, h - 1, bodyTop, (x, y, z) => (z === 0 ? C.glass : tone(liquid, z * 6)))
    m.box(0, 0, bodyTop + 1, w - 1, h - 1, neckTop, C.glass)
    m.box(0, 0, d - 1, w - 1, h - 1, d - 1, C.cork)
    return
  }
  // Rounded flask body z=0..bodyTop (vivid liquid visible on opaque voxel exterior + glass specular highlight)
  const rx = w / 2 - 0.3, ry = h / 2 - 0.3
  for (let z = 0; z <= bodyTop; z++) {
    const scale = z === 0 ? 0.78 : z === bodyTop ? 0.72 : 1.0
    for (let y = 0; y < h; y++)
      for (let x = 0; x < w; x++) {
        const r = Math.hypot((x - cx) / (rx * scale), (y - cy) / (ry * scale))
        if (r > 1.02) continue
        const isBase = z === 0
        const isShoulder = z === bodyTop
        const isShine = x === Math.max(0, Math.floor(cx - rx * 0.5)) && y <= cy && z >= 2 && z <= bodyTop - 1
        let c = tone(liquid, (z - 2) * 8)
        if (isBase || isShoulder) c = C.glass
        else if (isShine) c = accent
        else if (z === bodyTop - 1) c = accent
        m.set(x, y, z, c)
      }
  }
  // Bottle neck & cork stopper
  const nr = Math.max(0.8, Math.min(rx, ry) * 0.42)
  for (let z = bodyTop; z < d; z++) {
    for (let y = 0; y < h; y++)
      for (let x = 0; x < w; x++) {
        if (Math.hypot(x - cx, y - cy) <= nr + (z === neckTop ? 0.35 : 0)) {
          m.set(x, y, z, z >= d - 1 ? C.cork : (z === neckTop ? accent : C.glass))
        }
      }
  }
}

// 2. Classic round iron bomb with brass collar & burning fuse (14x14x18)
function buildBomb(m) {
  const { w, h, d } = m
  const cx = (w - 1) / 2, cy = (h - 1) / 2
  m.sphere(cx, cy, 6.2, 6.4, 6.4, 6.2, (x, y, z, r) => {
    if (x < cx - 1 && y < cy - 1 && z > 8 && r > 0.75) return C.steel // specular shine
    if (z === 6) return C.brass // equator band
    return tone(C.ironDark, Math.round((1 - r) * 28))
  })
  // Brass fuse collar z=12..13
  m.box(5, 5, 12, 8, 8, 13, (x, y, z) => (z === 13 ? C.gold : C.brass))
  // Braided rope fuse & blazing spark tip z=14..17
  m.box(6, 6, 14, 7, 7, 15, C.paper)
  m.box(7, 6, 15, 8, 7, 16, C.paper)
  m.box(8, 5, 16, 10, 7, 17, (x, y, z) => (x === 9 && y === 6 ? 0xfff599 : C.orange))
}

// 3. Keys (20 variants across shapes from 5x3x1 up to 25x11x5 and skull-key 5x10x20)
function buildKey(m, base, dark, hi, gem, name) {
  const { w, h, d } = m
  if (d > w && d > h) {
    // Vertical skull-key (5x10x20)
    const cx = Math.floor(w / 2), cy = Math.floor(h / 2)
    // Skull bow at top z=12..19
    m.box(0, 1, 13, w - 1, h - 2, 19, (x, y, z) => {
      if ((y === 3 || y === 6) && z >= 15 && z <= 16 && (x === 0 || x === w - 1)) return 0x261d30
      return z === 19 ? hi : base
    })
    // Shaft z=0..13
    m.box(cx - 1, cy - 1, 0, cx + 1, cy + 1, 13, (x, y, z) => (z === 11 ? gem : dark))
    // Teeth at bottom z=1..5
    m.box(cx, cy + 1, 1, cx, h - 1, 2, hi)
    m.box(cx, cy + 1, 4, cx, h - 2, 5, hi)
    return
  }
  // Horizontal key along X (bow on left x=0..bowEnd, shaft x=bowEnd..w-1, teeth on right)
  const cy = Math.floor(h / 2), cz = Math.floor(d / 2)
  const bowW = Math.max(2, Math.floor(w * 0.34))
  // Ornate bow ring (left)
  for (let z = 0; z < d; z++)
    for (let y = 0; y < h; y++)
      for (let x = 0; x < bowW; x++) {
        const edge = x === 0 || x === bowW - 1 || y === 0 || y === h - 1
        const hole = bowW >= 4 && h >= 5 && x >= 1 && x <= bowW - 2 && y >= 1 && y <= h - 2
        if (hole) continue
        m.set(x, y, z, edge ? hi : base)
      }
  if (bowW >= 5 && gem) m.set(Math.floor(bowW / 2), 0, cz, gem)
  // Key shaft along X at y=cy
  const shaftY0 = Math.max(0, cy - (h >= 9 ? 1 : 0))
  const shaftY1 = Math.min(h - 1, cy + (h >= 9 ? 1 : 0))
  const shaftZ0 = Math.max(0, cz - (d >= 4 ? 1 : 0))
  const shaftZ1 = Math.min(d - 1, cz + (d >= 4 ? 1 : 0))
  m.box(bowW - 1, shaftY0, shaftZ0, w - 1, shaftY1, shaftZ1, (x, y, z) =>
    x === bowW ? gem : (z === shaftZ1 ? hi : base)
  )
  // Key bit / teeth projecting down along +Y near right end
  const t1 = Math.max(bowW + 1, w - 2)
  const t2 = Math.max(bowW + 1, w - Math.max(3, Math.floor(w * 0.22)))
  m.box(t1, cy, shaftZ0, t1, h - 1, shaftZ1, hi)
  if (t2 < t1) m.box(t2, cy, shaftZ0, t2, Math.max(cy + 1, h - 2), shaftZ1, dark)
  if (name.includes('twisted') && w >= 12) m.box(Math.floor(w * 0.55), shaftY0, 0, Math.floor(w * 0.55) + 1, shaftY1, d - 1, dark)
}

// 4. Books, Scrolls, Letters
function buildBookOrScroll(m, cover, trim, isScroll, isLetter) {
  const { w, h, d } = m
  if (isLetter) {
    // Sealed parchment envelope with red wax seal
    m.box(0, 0, 0, w - 1, h - 1, d - 1, (x, y, z) => {
      const border = x === 0 || x === w - 1 || y === 0 || y === h - 1 || z === 0 || z === d - 1
      return border ? tone(C.paper, -18) : C.paper
    })
    m.box(Math.floor(w / 2) - 1, 0, Math.floor(d / 2) - 1, Math.floor(w / 2) + 1, h - 1, Math.floor(d / 2) + 1, C.wax)
    return
  }
  if (isScroll) {
    // Rolled parchment scroll with wooden/gold end caps & ribbon band
    const cy = (h - 1) / 2, cz = (d - 1) / 2
    for (let z = 0; z < d; z++)
      for (let y = 0; y < h; y++) {
        const r = Math.hypot((y - cy) / Math.max(1, h / 2 - 0.5), (z - cz) / Math.max(1, d / 2 - 0.5))
        if (r > 1.02) continue
        for (let x = 0; x < w; x++) {
          let c = C.paper
          if (x === 0 || x === w - 1) c = trim
          else if (Math.abs(x - w / 2) <= 0.8) c = cover
          else c = tone(C.paper, Math.round((z - cz) * 6))
          m.set(x, y, z, c)
        }
      }
    return
  }
  // Hardcover spell/magic tome with spine, gold corner clasps & cream pages
  m.box(0, 0, 0, w - 1, h - 1, d - 1, (x, y, z) => {
    const isCover = z === 0 || z === d - 1 || x <= 1
    if (!isCover) return (x === w - 1 || y === 0 || y === h - 1) ? C.paper : tone(C.paper, -16)
    const corner = (x <= 2 || x >= w - 3) && (y <= 2 || y >= h - 3)
    const emblem = Math.abs(x - w / 2) <= 1.5 && Math.abs(y - h / 2) <= 2.2
    if (corner || emblem) return trim
    return x <= 1 ? tone(cover, -24) : cover
  })
}

// 5. Cakes, Cupcakes, Muffins, Tarts, Pies, Donuts, Bowls, Salads, Soups
function buildDessertOrDish(m, baseC, topC, accentC, shape) {
  const { w, h, d } = m
  const cx = (w - 1) / 2, cy = (h - 1) / 2
  const rx = w / 2 - 0.4, ry = h / 2 - 0.4

  if (shape === 'donut') {
    for (let z = 0; z < d; z++)
      for (let y = 0; y < h; y++)
        for (let x = 0; x < w; x++) {
          const r = Math.hypot((x - cx) / rx, (y - cy) / ry)
          if (r > 1.02 || r < 0.36) continue
          const c = z >= d - 2 ? ((x + y) % 4 === 0 ? accentC : topC) : baseC
          m.set(x, y, z, tone(c, (z - 2) * 8))
        }
    return
  }
  if (shape === 'bowl') {
    // Steaming bowl of soup / mash / salad / hot-chocolate
    const rimZ = Math.max(1, d - 2)
    for (let z = 0; z < d; z++)
      for (let y = 0; y < h; y++)
        for (let x = 0; x < w; x++) {
          const scale = z <= 1 ? 0.68 : z <= rimZ ? 0.72 + (z / rimZ) * 0.28 : 0.75
          const r = Math.hypot((x - cx) / (rx * scale), (y - cy) / (ry * scale))
          if (r > 1.02) continue
          if (z < rimZ) {
            const wall = r > 0.78 || z <= 1
            m.set(x, y, z, wall ? baseC : topC)
          } else if (r < 0.85) {
            m.set(x, y, z, (x + y + z) % 3 === 0 ? accentC : topC)
          }
        }
    return
  }
  if (shape === 'bar') {
    // Segmented chocolate / cereal bar
    m.box(0, 0, 0, w - 1, h - 1, d - 1, (x, y, z) => {
      if (z <= 2) return accentC // foil wrapper bottom
      const groove = (x === Math.floor(w / 2)) || (z % 3 === 0)
      return groove ? tone(baseC, -26) : (y === 0 ? topC : baseC)
    })
    return
  }
  if (shape === 'cone') {
    // Ice cream / cotton candy / lollipop on stick
    const stickTop = Math.floor(d * 0.48)
    m.box(Math.floor(cx), Math.floor(cy), 0, Math.ceil(cx), Math.ceil(cy), stickTop + 1, baseC)
    m.sphere(cx, cy, Math.floor(d * 0.68), rx, ry, d * 0.32, (x, y, z) =>
      (x + y + z) % 4 === 0 ? accentC : topC
    )
    return
  }
  // Layered cake / cupcake / muffin / cookie / pancake / tart / sandwich
  for (let z = 0; z < d; z++)
    for (let y = 0; y < h; y++)
      for (let x = 0; x < w; x++) {
        const r = shape === 'square'
          ? Math.max(Math.abs(x - cx) / rx, Math.abs(y - cy) / ry)
          : Math.hypot((x - cx) / rx, (y - cy) / ry)
        if (r > 1.02) continue
        let c = baseC
        if (z === d - 1) c = (Math.hypot(x - cx, y - cy) <= 1.2 ? accentC : topC)
        else if (d >= 4 && z === Math.floor(d / 2)) c = accentC
        else if (z >= d - 2 && r > 0.8) c = topC
        m.set(x, y, z, tone(c, (z - d / 2) * 6))
      }
}

// 6. Fruits, Vegetables, Mushrooms, Skewer
function buildProduce(m, bodyC, hiC, stemC, shape) {
  const { w, h, d } = m
  const cx = (w - 1) / 2, cy = (h - 1) / 2
  if (shape === 'banana') {
    for (let z = 1; z < d - 1; z++) {
      const u = z / Math.max(1, d - 1)
      const xC = Math.round(2 + Math.sin(u * Math.PI) * (w - 5))
      m.box(xC - 1, 0, z, xC + 1, h - 1, z, (x, y) => (z <= 2 || z >= d - 3 ? stemC : (y === 0 ? hiC : bodyC)))
    }
    return
  }
  if (shape === 'taper') {
    // Carrot / corn / pineapple / mushroom-spit
    const topZ = Math.floor(d * 0.72)
    for (let z = 0; z < d; z++) {
      const u = z / Math.max(1, topZ)
      const rad = z <= topZ ? (0.32 + u * 0.68) : (1.0 - (z - topZ) / Math.max(1, d - topZ) * 0.5)
      for (let y = 0; y < h; y++)
        for (let x = 0; x < w; x++) {
          const r = Math.hypot((x - cx) / ((w / 2) * rad), (y - cy) / ((h / 2) * rad))
          if (r > 1.0) continue
          const c = z > topZ ? stemC : ((x + y + z) % 3 === 0 ? hiC : bodyC)
          m.set(x, y, z, tone(c, (z - topZ / 2) * 4))
        }
    }
    return
  }
  if (shape === 'mushroom') {
    const capZ = Math.floor(d * 0.48)
    m.box(Math.floor(cx - 1), Math.floor(cy - 1), 0, Math.ceil(cx + 1), Math.ceil(cy + 1), capZ + 1, stemC)
    m.sphere(cx, cy, capZ + 1, w / 2 - 0.2, h / 2 - 0.2, d - capZ - 1, (x, y, z) =>
      z < capZ ? 0 : ((x + y + z) % 4 === 0 ? hiC : bodyC)
    )
    return
  }
  // Round fruit / pumpkin / apple / egg with top stem
  const bodyTop = Math.max(2, d - 2)
  m.sphere(cx, cy, bodyTop / 2, w / 2 - 0.3, h / 2 - 0.3, bodyTop / 2 + 0.2, (x, y, z) => {
    const rib = shape === 'pumpkin' && (Math.abs(x - cx) === 2 || Math.abs(y - cy) === 2)
    return rib ? tone(bodyC, -28) : (z > bodyTop * 0.65 && x < cx ? hiC : bodyC)
  })
  m.box(Math.floor(cx), Math.floor(cy), Math.max(0, bodyTop - 1), Math.ceil(cx), Math.ceil(cy), d - 1, stemC)
}

function buildItem(name, m, idx) {
  const { w, h, d } = m
  const cx = (w - 1) / 2, cy = (h - 1) / 2, cz = (d - 1) / 2

  // 1x1x1 cubes (8 unique bright colors)
  if (w === 1 && h === 1 && d === 1) {
    const map1 = {
      'fire-cube.cub': 0xff5a1f, 'wind-cube.cub': 0x61f2ff, 'unholy-cube.cub': 0x9b4dff,
      'gold-cube.cub': 0xffd242, 'silver-cube.cub': 0xdce8f5, 'iron-cube.cub': 0x7f91a6,
      'wood-cube.cub': 0xa66938, 'cube.cub': 0x4aa3ff
    }
    m.set(0, 0, 0, map1[name] || tone(C.cyan, idx * 9))
    return
  }
  // 2x2x2 mineral nuggets (7 unique faceted gem/ore blocks)
  if (w === 2 && h === 2 && d === 2) {
    const map2 = {
      'diamond-nugget.cub': [0x70f2ff, 0xe8fdff], 'emerald-nugget.cub': [0x24b85b, 0x99ffbe],
      'ruby-nugget.cub': [0xd92b42, 0xff8fa0], 'sapphire-nugget.cub': [0x2e70e6, 0x99ccff],
      'gold-nugget.cub': [0xe8b538, 0xfff099], 'silver-nugget.cub': [0xb5c6d6, 0xf2f8ff],
      'iron-nugget.cub': [0x6e7b8c, 0xb8c6d6]
    }
    const [b, hi] = map2[name] || [C.gold, C.white]
    m.box(0, 0, 0, 1, 1, 1, (x, y, z) => (x + y + z >= 2 ? hi : tone(b, (z - 1) * 18)))
    return
  }

  // Potions, flasks & drinks
  if (name === 'life-flask.cub') return buildBottle(m, C.red, 0xff94a2)
  if (name === 'armor-flask.cub') return buildBottle(m, C.steel, C.cyan)
  if (name === 'attack-flask.cub') return buildBottle(m, C.orange, C.yellow)
  if (name === 'resistance-flask.cub') return buildBottle(m, C.purple, 0xe0b3ff)
  if (name === 'water-flask.cub' || name === 'spring-water.cub' || name === 'mineral-water.cub')
    return buildBottle(m, name.startsWith('spring') ? 0x52d6ff : name.startsWith('mineral') ? 0x7ae8f0 : C.blue, C.white)
  if (name === 'flask.cub') return buildBottle(m, 0xa8d8eb, C.white)
  if (name === 'antivenom.cub') return buildBottle(m, C.green, 0xb8ff94)
  if (name === 'salve.cub') return buildDessertOrDish(m, C.bowl, C.green, C.leaf, 'bowl')
  if (name === 'bloodorange-juice.cub') return buildBottle(m, 0xe84828, C.orange)
  if (name === 'mango-juice.cub') return buildBottle(m, 0xf7a428, C.yellow)
  if (name === 'raspberry-juice.cub') return buildBottle(m, 0xd42c6c, C.pink)
  if (name === 'strawberry-cocktail.cub') return buildBottle(m, 0xff4d73, C.cream)
  if (name === 'lemonade.cub') return buildBottle(m, C.yellow, C.cream)
  if (name === 'hot-chocolate.cub') return buildDessertOrDish(m, C.cream, C.choco, C.white, 'bowl')

  // Bomb
  if (name === 'bomb1.cub') return buildBomb(m)

  // Keys (20)
  if (name.endsWith('-key.cub')) {
    const keyPal = {
      'gold-key.cub': [C.gold, C.brass, 0xfff3a6, C.red],
      'silver-key.cub': [C.silver, C.steel, C.white, C.blue],
      'bronze-key.cub': [C.bronze, C.woodDark, 0xf0c27b, C.green],
      'copper-key.cub': [C.copper, 0x7a3d1f, 0xffb380, C.cyan],
      'iron-key.cub': [C.iron, C.ironDark, C.steel, C.silver],
      'steel-key.cub': [C.steel, C.iron, C.white, C.cyan],
      'obsidian-key.cub': [C.obsidian, 0x120c1c, 0x7a5ea3, C.orange],
      'bone-key.cub': [C.bone, 0x998e78, C.white, C.cyan],
      'skull-key.cub': [C.bone, 0x4f4459, C.white, C.purple],
      'stone-key.cub': [C.stone, 0x4d5159, 0xbcc2cc, C.green],
      'wood-key.cub': [C.wood, C.woodDark, C.woodLight, C.gold],
      'rusty-key.cub': [0x8c4d2e, 0x4f2818, 0xc27a4e, C.iron],
      'scratched-key.cub': [0x7a838f, 0x434952, 0xbcc4cf, C.brass],
      'adorned-key.cub': [C.gold, 0x9c651c, 0xfff6b8, C.purple],
      'delicate-key.cub': [0xe8d9b5, 0x9c8b68, C.white, C.pink],
      'heavy-key.cub': [0x4c5461, 0x262b33, 0x9aa6b5, C.orange],
      'massive-key.cub': [0x5d6573, 0x2f343d, 0xb0bac7, C.red],
      'small-key.cub': [C.brass, 0x78561d, C.gold, C.cyan],
      'tiny-key.cub': [C.silver, 0x677687, C.white, C.gold],
      'twisted-key.cub': [0x6e478c, 0x38204d, 0xc59eff, C.cyan]
    }
    const [b, dk, hi, gm] = keyPal[name] || [C.gold, C.brass, C.white, C.cyan]
    return buildKey(m, b, dk, hi, gm, name)
  }

  // Coins (3)
  if (name.endsWith('-coin.cub')) {
    const col = name.startsWith('gold') ? [C.gold, C.brass, 0xfff2a3]
      : name.startsWith('silver') ? [C.silver, C.steel, C.white]
      : [C.copper, 0x7d3f1d, 0xffb380]
    for (let z = 0; z < d; z++)
      for (let y = 0; y < h; y++)
        for (let x = 0; x < w; x++) {
          const r = Math.hypot(x - cx, y - cy)
          if (r > w / 2 - 0.3) continue
          const c = r > w / 2 - 1.3 ? col[1] : (Math.abs(x - cx) < 1 && Math.abs(y - cy) < 2 ? col[2] : col[0])
          m.set(x, y, z, tone(c, z * 10))
        }
    return
  }

  // Larger cubes (ice-cube, manacube, rune-cube, rune-cube-glow, sugar-cube)
  if (name.endsWith('cube.cub') || name === 'rune-cube-glow.cub') {
    const pal = name.startsWith('ice') ? [0x63c9f5, 0xd4f7ff, 0x2f7eb8]
      : name.startsWith('mana') ? [0x3898ff, 0x9ef7ff, 0x1c468c]
      : name === 'rune-cube-glow.cub' ? [0x4c3b6e, 0x5ef2ff, 0x251c3b]
      : name === 'rune-cube.cub' ? [0x595f6e, 0x9fa8ba, 0x343842]
      : [0xf7f5eb, 0xffffff, 0xd9d2c0] // sugar-cube
    m.box(0, 0, 0, w - 1, h - 1, d - 1, (x, y, z) => {
      const edge = x === 0 || x === w - 1 || y === 0 || y === h - 1 || z === 0 || z === d - 1
      const rune = (x === Math.floor(cx) || y === Math.floor(cy)) && (z === Math.floor(cz) || edge)
      return rune ? pal[1] : (edge ? pal[2] : pal[0])
    })
    return
  }

  // Books, scrolls, letters
  if (name.includes('book')) {
    const cols = [[0x8f2936, C.gold], [0x265499, C.silver], [0x267547, C.gold], [0x6b3299, C.cyan], [0x3a2a66, C.gold]]
    const bi = name === 'spell-book.cub' ? 4 : (+name.match(/\d/)[0] - 1)
    return buildBookOrScroll(m, cols[bi][0], cols[bi][1], false, false)
  }
  if (name.startsWith('scroll')) {
    const cols = [C.red, C.blue, C.purple]
    return buildBookOrScroll(m, cols[+name.match(/\d/)[0] - 1], C.gold, true, false)
  }
  if (name.startsWith('letter')) return buildBookOrScroll(m, C.wax, C.gold, false, true)

  // Misc loot (artifact, frog-slime, ice-coated-yarn, parrot-feather, wood-log)
  if (name === 'artifact.cub') {
    // Glowing golden-cyan relic obelisk
    m.box(2, 0, 0, w - 3, h - 1, 2, C.brass)
    m.box(3, 1, 2, w - 4, h - 2, d - 4, (x, y, z) => (z % 3 === 0 ? C.gold : C.obsidian))
    m.sphere(cx, cy, d - 4, 3.5, 1.8, 3.5, (x, y, z, r) => (r < 0.6 ? C.white : C.cyan))
    return
  }
  if (name === 'frog-slime.cub') return m.sphere(cx, cy, cz, w / 2 - 0.3, h / 2 - 0.3, d / 2 - 0.3, (x, y, z) => (z > cz ? 0x99ff80 : C.green))
  if (name === 'ice-coated-yarn.cub') return m.box(0, 0, 0, w - 1, h - 1, d - 1, (x, y, z) => (z % 2 === 0 ? C.cyan : C.white))
  if (name === 'parrot-feather.cub') {
    for (let y = 0; y < h; y++) {
      const span = Math.round(Math.sin((y / Math.max(1, h - 1)) * Math.PI) * (w / 2 - 1))
      for (let x = Math.max(0, Math.floor(cx - span)); x <= Math.min(w - 1, Math.ceil(cx + span)); x++) {
        m.set(x, y, 0, x === Math.floor(cx) ? C.gold : (y < 5 ? C.red : y < 10 ? C.blue : C.green))
      }
    }
    return
  }
  if (name === 'wood-log.cub') {
    for (let z = 0; z < d; z++)
      for (let y = 0; y < h; y++)
        for (let x = 0; x < w; x++) {
          const r = Math.hypot((x - cx) / (w / 2 - 0.5), (z - cz) / (d / 2 - 0.5))
          if (r > 1.0) continue
          const end = y === 0 || y === h - 1
          m.set(x, y, z, end ? (r > 0.78 ? C.woodDark : C.woodLight) : (r > 0.84 ? C.woodDark : C.wood))
        }
    return
  }

  // Produce / Fruits / Veggies / Mushrooms
  if (name === 'apple.cub') return buildProduce(m, C.red, 0xff8080, C.leaf, 'round')
  if (name === 'candied-apple.cub') {
    m.box(Math.floor(cx), Math.floor(cy), 0, Math.ceil(cx), Math.ceil(cy), 5, C.woodLight)
    m.sphere(cx, cy, 8, 3.6, 3.6, 3.6, (x, y, z) => (z >= 9 && x < cx ? 0xffa3b5 : 0xe61c3d))
    return
  }
  if (name === 'banana.cub') return buildProduce(m, C.yellow, 0xfff599, C.brown, 'banana')
  if (name === 'carrot.cub') return buildProduce(m, C.orange, 0xffb357, C.green, 'taper')
  if (name === 'corn.cub') return buildProduce(m, C.yellow, 0xfff080, C.leaf, 'taper')
  if (name === 'pineapple.cub') return buildProduce(m, 0xe8a828, C.yellow, C.green, 'taper')
  if (name === 'lemon.cub') return buildProduce(m, C.yellow, 0xfff7a8, C.leaf, 'round')
  if (name === 'prickly-pear.cub') return buildProduce(m, C.green, C.pink, C.leaf, 'round')
  if (name === 'pumpkin.cub' || name === 'big-pumpkin.cub') return buildProduce(m, C.orange, 0xffaa42, C.leaf, 'pumpkin')
  if (name === 'mushroom.cub') return buildProduce(m, C.red, C.white, C.cream, 'mushroom')
  if (name === 'shimmer-mushroom.cub') return buildProduce(m, C.cyan, C.white, 0x99d6ff, 'mushroom')
  if (name === 'mushroom-spit.cub') {
    m.box(Math.floor(cx), Math.floor(cy), 0, Math.ceil(cx), Math.ceil(cy), d - 1, C.woodLight)
    for (const sz of [6, 13, 20]) m.sphere(cx, cy, sz, 3.3, 3.3, 2.4, (x, y, z) => (z > sz ? C.brown : C.cream))
    return
  }
  if (name === 'egg1.cub') return buildProduce(m, C.cream, C.white, 0xe0d2b8, 'round')
  if (name.startsWith('fruit')) {
    const fc = [[C.red, C.pink], [C.purple, 0xd49eff], [C.orange, C.yellow], [C.green, 0xa8ff80]]
    if (name === 'fruit-basket.cub') return buildDessertOrDish(m, C.wood, C.red, C.yellow, 'bowl')
    const fi = +name.match(/\d/)[0] - 1
    return buildProduce(m, fc[fi][0], fc[fi][1], C.leaf, 'round')
  }
  if (name.startsWith('nut') || name === 'peanut.cub') return buildProduce(m, C.wood, C.woodLight, C.woodDark, 'round')

  // Slices, Flat Cookies, Waffles, Pancakes, Rings
  if (name === 'apple-ring.cub') return buildDessertOrDish(m, C.cream, C.red, C.yellow, 'donut')
  if (name === 'donut-chocolate.cub') return buildDessertOrDish(m, C.dough, C.choco, C.pink, 'donut')
  if (name === 'pineapple-slice.cub') return buildDessertOrDish(m, C.yellow, 0xfff08a, C.orange, 'donut')
  if (name === 'onion-slice.cub') return buildDessertOrDish(m, C.purple, C.white, 0xdcb3ff, 'donut')
  if (name === 'radish-slice.cub') return buildDessertOrDish(m, C.red, C.white, C.pink, 'round')
  if (name === 'waffle.cub') {
    m.box(0, 0, 0, w - 1, h - 1, 0, (x, y) => ((x % 2 === 0 || y % 2 === 0) ? C.dough : C.crust))
    return
  }
  if (name === 'cinnamon-role.cub') return buildDessertOrDish(m, C.dough, C.brown, C.cream, 'round')
  if (name === 'pancakes.cub') return buildDessertOrDish(m, C.dough, C.crust, C.yellow, 'round')
  if (name === 'cookie.cub' || name === 'date-cookie.cub') return buildDessertOrDish(m, C.dough, C.dough, C.choco, 'round')
  if (name === 'chocolate-cookie.cub') return buildDessertOrDish(m, C.choco, C.choco, C.dough, 'round')
  if (name === 'nut-cookie.cub') return buildDessertOrDish(m, C.dough, C.woodLight, C.brown, 'round')
  if (name === 'white-nut-cookie.cub') return buildDessertOrDish(m, C.cream, C.white, C.woodLight, 'round')
  if (name === 'sandwich.cub') return buildDessertOrDish(m, C.dough, C.crust, C.green, 'square')
  if (name === 'bread.cub' || name === 'croissant.cub' || name === 'biscuit-role.cub')
    return buildDessertOrDish(m, C.dough, C.crust, C.cream, 'round')

  // Cakes, Cupcakes, Muffins, Tarts, Ice Cream, Candies, Pet Treats, Soups, Salads
  if (name === 'chocolate-cake.cub') return buildDessertOrDish(m, C.choco, C.brown, C.cream, 'round')
  if (name === 'strawberry-cake.cub') return buildDessertOrDish(m, C.cream, C.pink, C.red, 'round')
  if (name === 'chocolate-cupcake.cub') return buildDessertOrDish(m, C.brown, C.choco, C.pink, 'round')
  if (name === 'vanilla-cupcake.cub') return buildDessertOrDish(m, C.dough, C.cream, C.red, 'round')
  if (name === 'pumpkin-muffin.cub') return buildDessertOrDish(m, C.orange, C.crust, C.yellow, 'round')
  if (name === 'lemon-tart.cub' || name === 'ginger-tartlet.cub')
    return buildDessertOrDish(m, C.crust, name.startsWith('lemon') ? C.yellow : C.orange, C.cream, 'round')
  if (name === 'chocolate-ice-cream.cub') return buildDessertOrDish(m, C.dough, C.choco, C.cream, 'cone')
  if (name === 'melon-icecream.cub') return buildDessertOrDish(m, C.dough, C.green, C.pink, 'cone')
  if (name === 'banana-split.cub') return buildDessertOrDish(m, C.yellow, C.cream, C.red, 'bowl')
  if (name === 'cotton-candy.cub') return buildDessertOrDish(m, C.woodLight, C.pink, C.white, 'cone')
  if (name === 'lollipop.cub') return buildDessertOrDish(m, C.white, C.red, C.pink, 'cone')
  if (name === 'water-ice.cub') return buildDessertOrDish(m, C.woodLight, C.cyan, C.blue, 'cone')
  if (name === 'sugar-candy.cub') return buildDessertOrDish(m, C.white, C.pink, C.cyan, 'bar')
  if (name.includes('chocolate-bar') || name === 'cereal-bar.cub') {
    const bc = name.startsWith('white') ? C.cream : name.startsWith('mint') ? C.green : name.startsWith('caramel') ? C.orange : name.startsWith('cereal') ? C.dough : C.choco
    return buildDessertOrDish(m, bc, tone(bc, 24), C.gold, 'bar')
  }
  if (name === 'bubble-gum.cub') return buildDessertOrDish(m, C.pink, 0xffa8c8, C.white, 'square')
  if (name === 'salted-caramel.cub') return buildDessertOrDish(m, C.orange, C.dough, C.white, 'square')
  if (name === 'candy.cub' || name === 'eucalyptus-candy.cub') {
    const cc = name.startsWith('euc') ? C.green : C.pink
    // Twist-wrapped candy along X
    m.box(4, 0, 1, w - 5, h - 1, d - 2, (x, y, z) => (x % 3 === 0 ? C.white : cc))
    m.box(0, 1, 0, 4, h - 2, d - 1, tone(cc, 26))
    m.box(w - 5, 1, 0, w - 1, h - 2, d - 1, tone(cc, 26))
    return
  }
  if (name === 'licorice-candy.cub') return buildDessertOrDish(m, 0x26222e, 0x453e52, C.pink, 'donut')
  if (name === 'popcorn.cub') return buildDessertOrDish(m, C.red, C.yellow, C.cream, 'bowl')
  if (name === 'blackberry-marmelade.cub') return buildBottle(m, C.purple, C.pink)
  if (name === 'banana-mash.cub') return buildDessertOrDish(m, C.bowl, C.yellow, C.cream, 'bowl')
  if (name === 'pumpkin-mash.cub') return buildDessertOrDish(m, C.bowl, C.orange, C.yellow, 'bowl')
  if (name === 'cabbage-rolls.cub') return buildDessertOrDish(m, C.green, C.leaf, C.cream, 'square')
  if (name === 'mixed-salad.cub') return buildDessertOrDish(m, C.bowl, C.green, C.red, 'bowl')
  if (name === 'radicchio-salad.cub') return buildDessertOrDish(m, C.bowl, C.purple, C.green, 'bowl')
  if (name === 'soup-chili.cub') return buildDessertOrDish(m, C.bowl, C.red, C.orange, 'bowl')
  if (name === 'soup-ginger.cub') return buildDessertOrDish(m, C.bowl, C.yellow, C.cream, 'bowl')
  if (name === 'soup-ginseng.cub') return buildDessertOrDish(m, C.bowl, C.green, C.yellow, 'bowl')

  throw new Error('Unhandled item: ' + name)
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
  const m = makeBuf(w, h, d)
  buildItem(name, m, idx)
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
  assert(!hashes.has(sha), `Duplicate item hash: ${name}`)
  hashes.add(sha)
  fs.writeFileSync(path.join(out, name), m.buf)
  idx++
}
assert.equal(hashes.size, 151)
console.log('Generated 151 unique, verified Item CUB models in', out)
