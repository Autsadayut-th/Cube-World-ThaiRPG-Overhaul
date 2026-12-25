const fs = require('fs');

function checksum(buf) {
  let sum = 0;
  for (let i = 0; i < buf.length; i += 4) sum = (sum + buf.readUInt32BE(i)) >>> 0;
  return sum;
}

function parseFont(buf) {
  const u16 = i => buf.readUInt16BE(i);
  const i16 = i => buf.readInt16BE(i);
  const u32 = i => buf.readUInt32BE(i);
  const numTables = u16(4);
  const tables = {};
  const order = [];
  for (let i = 12; i < 12 + numTables * 16; i += 16) {
    const tag = buf.toString('ascii', i, i + 4);
    const off = u32(i + 8);
    const len = u32(i + 12);
    tables[tag] = Buffer.from(buf.subarray(off, off + len));
    order.push(tag);
  }
  return { tables, order, header: Buffer.from(buf.subarray(0, 12 + numTables * 16)) };
}

function findGlyphId(cmap, cp) {
  const numSub = cmap.readUInt16BE(2);
  let fmt4 = -1;
  for (let j = 4; j < 4 + numSub * 8; j += 8) {
    const off = cmap.readUInt32BE(j + 4);
    if (cmap.readUInt16BE(off) === 4) { fmt4 = off; break; }
  }
  if (fmt4 < 0) throw new Error('cmap format 4 not found');
  const segCount = cmap.readUInt16BE(fmt4 + 6) / 2;
  const endBase = fmt4 + 14;
  const startBase = endBase + 2 * segCount + 2;
  const deltaBase = startBase + 2 * segCount;
  const rangeBase = deltaBase + 2 * segCount;
  for (let i = 0; i < segCount; i++) {
    const end = cmap.readUInt16BE(endBase + i * 2);
    const start = cmap.readUInt16BE(startBase + i * 2);
    if (cp >= start && cp <= end) {
      const ro = cmap.readUInt16BE(rangeBase + i * 2);
      const delta = cmap.readInt16BE(deltaBase + i * 2);
      if (ro === 0) return (cp + delta) & 0xFFFF;
      const g = cmap.readUInt16BE(rangeBase + i * 2 + ro + 2 * (cp - start));
      return g ? (g + delta) & 0xFFFF : 0;
    }
  }
  return 0;
}

function decodeSimpleGlyph(raw) {
  const nC = raw.readInt16BE(0);
  if (nC <= 0) throw new Error('Expected simple glyph, got nContours=' + nC);
  const endPts = [];
  for (let i = 0; i < nC; i++) endPts.push(raw.readUInt16BE(10 + i * 2));
  const instrLen = raw.readUInt16BE(10 + nC * 2);
  const instr = Buffer.from(raw.subarray(12 + nC * 2, 12 + nC * 2 + instrLen));
  let p = 12 + nC * 2 + instrLen;
  const numPts = endPts[nC - 1] + 1;
  const flags = [];
  while (flags.length < numPts) {
    const f = raw[p++];
    flags.push(f);
    if (f & 8) {
      const rep = raw[p++];
      for (let r = 0; r < rep; r++) flags.push(f);
    }
  }
  const xs = [], ys = [];
  let x = 0, y = 0;
  for (let i = 0; i < numPts; i++) {
    const f = flags[i];
    if (f & 2) { const dx = raw[p++]; x += (f & 16) ? dx : -dx; }
    else if (!(f & 16)) { x += raw.readInt16BE(p); p += 2; }
    xs.push(x);
  }
  for (let i = 0; i < numPts; i++) {
    const f = flags[i];
    if (f & 4) { const dy = raw[p++]; y += (f & 32) ? dy : -dy; }
    else if (!(f & 32)) { y += raw.readInt16BE(p); p += 2; }
    ys.push(y);
  }
  return { nC, endPts, instr, onCurve: flags.map(f => f & 1), xs, ys };
}

function encodeSimpleGlyph({ nC, endPts, instr, onCurve, xs, ys }) {
  const numPts = xs.length;
  const xMin = Math.min(...xs), xMax = Math.max(...xs);
  const yMin = Math.min(...ys), yMax = Math.max(...ys);

  const flags = [];
  const xBytes = [];
  const yBytes = [];
  let px = 0, py = 0;
  for (let i = 0; i < numPts; i++) {
    const dx = xs[i] - px; px = xs[i];
    const dy = ys[i] - py; py = ys[i];
    let f = onCurve[i] ? 1 : 0;
    if (dx === 0) {
      f |= 16;
    } else if (dx >= -255 && dx <= 255) {
      f |= 2 | (dx > 0 ? 16 : 0);
      xBytes.push(Math.abs(dx));
    } else {
      xBytes.push((dx >> 8) & 0xFF, dx & 0xFF);
    }
    if (dy === 0) {
      f |= 32;
    } else if (dy >= -255 && dy <= 255) {
      f |= 4 | (dy > 0 ? 32 : 0);
      yBytes.push(Math.abs(dy));
    } else {
      yBytes.push((dy >> 8) & 0xFF, dy & 0xFF);
    }
    flags.push(f);
  }

  const bodyLen = 10 + nC * 2 + 2 + instr.length + flags.length + xBytes.length + yBytes.length;
  const padded = (bodyLen + 3) & ~3;
  const out = Buffer.alloc(padded);
  out.writeInt16BE(nC, 0);
  out.writeInt16BE(xMin, 2);
  out.writeInt16BE(yMin, 4);
  out.writeInt16BE(xMax, 6);
  out.writeInt16BE(yMax, 8);
  for (let i = 0; i < nC; i++) out.writeUInt16BE(endPts[i], 10 + i * 2);
  out.writeUInt16BE(instr.length, 10 + nC * 2);
  instr.copy(out, 12 + nC * 2);
  let p = 12 + nC * 2 + instr.length;
  for (const f of flags) out[p++] = f;
  for (const b of xBytes) out[p++] = b;
  for (const b of yBytes) out[p++] = b;
  return out;
}

function patchThaiVowels(inPath, outPath) {
  const buf = fs.readFileSync(inPath);
  const { tables, order, header } = parseFont(buf);
  const upem = tables.head.readUInt16BE(18);
  const desc = tables.hhea.readInt16BE(6);
  const indexToLocFormat = tables.head.readInt16BE(50);
  const numGlyphs = tables.maxp.readUInt16BE(4);
  const getLoc = g => indexToLocFormat ? tables.loca.readUInt32BE(g * 4) : tables.loca.readUInt16BE(g * 2) * 2;
  const sc = v => Math.round(v * upem / 1000);

  // Extract all glyphs
  const glyphBufs = [];
  for (let g = 0; g < numGlyphs; g++) {
    glyphBufs.push(Buffer.from(tables.glyf.subarray(getLoc(g), getLoc(g + 1))));
  }

  // Target vertical bands scaled to font UPEM (1000-unit baseline) so upper vowels, Sara Am ring, tone marks, and lower vowels never collide or clip:
  const lowMin = Math.max(desc + sc(6), sc(-302));
  const lowMax = sc(-48);
  const rules = [
    [0x0E31, sc(600), sc(750)],
    [0x0E34, sc(600), sc(750)],
    [0x0E35, sc(600), sc(784)],
    [0x0E36, sc(600), sc(784)],
    [0x0E37, sc(600), sc(784)],
    [0x0E4D, sc(600), sc(784)],
    [0x0E48, sc(834), sc(1000)],
    [0x0E49, sc(834), sc(1054)],
    [0x0E4A, sc(834), sc(1054)],
    [0x0E4B, sc(834), sc(1054)],
    [0x0E4C, sc(834), sc(1054)],
    [0x0E38, lowMin,  lowMax],
    [0x0E39, lowMin,  lowMax],
  ];

  for (const [cp, dstMin, dstMax] of rules) {
    const g = findGlyphId(tables.cmap, cp);
    if (!g || glyphBufs[g].length === 0) continue;
    if (glyphBufs[g].readInt16BE(0) <= 0) continue; // skip composite
    const dec = decodeSimpleGlyph(glyphBufs[g]);
    const curMin = Math.min(...dec.ys), curMax = Math.max(...dec.ys);
    if (curMin === dstMin && curMax === dstMax) continue;
    const span = Math.max(1, curMax - curMin);
    dec.ys = dec.ys.map(y => Math.round(dstMin + (y - curMin) * (dstMax - dstMin) / span));
    glyphBufs[g] = encodeSimpleGlyph(dec);
  }

  // Patch Sara Am (U+0E33 ำ): if simple glyph, rescale ONLY upper ring contours to [600, 784] scaled to UPEM
  // (If composite, it already references U+0E4D which was rescaled above.)
  const gAm = findGlyphId(tables.cmap, 0x0E33);
  if (gAm && glyphBufs[gAm].length > 0 && glyphBufs[gAm].readInt16BE(0) > 0) {
    const dec = decodeSimpleGlyph(glyphBufs[gAm]);
    let start = 0;
    const ringIndices = [];
    const thresh = sc(560);
    for (let c = 0; c < dec.nC; c++) {
      const end = dec.endPts[c];
      const cyMin = Math.min(...dec.ys.slice(start, end + 1));
      if (cyMin >= thresh) {
        for (let i = start; i <= end; i++) ringIndices.push(i);
      }
      start = end + 1;
    }
    if (ringIndices.length > 0) {
      const rMin = Math.min(...ringIndices.map(i => dec.ys[i]));
      const rMax = Math.max(...ringIndices.map(i => dec.ys[i]));
      const tMin = sc(600), tMax = sc(784);
      if (rMin !== tMin || rMax !== tMax) {
        const span = Math.max(1, rMax - rMin);
        for (const i of ringIndices) {
          dec.ys[i] = Math.round(tMin + (dec.ys[i] - rMin) * (tMax - tMin) / span);
        }
        glyphBufs[gAm] = encodeSimpleGlyph(dec);
      }
    }
  }

  // Rebuild glyf + loca
  const glyfParts = [];
  const newLoca = Buffer.alloc(indexToLocFormat ? (numGlyphs + 1) * 4 : (numGlyphs + 1) * 2);
  let cursor = 0;
  for (let g = 0; g < numGlyphs; g++) {
    if (indexToLocFormat) newLoca.writeUInt32BE(cursor, g * 4);
    else newLoca.writeUInt16BE(cursor / 2, g * 2);
    let gb = glyphBufs[g];
    if (gb.length % 4 !== 0) {
      const pad = Buffer.alloc((gb.length + 3) & ~3);
      gb.copy(pad);
      gb = pad;
    }
    glyfParts.push(gb);
    cursor += gb.length;
  }
  if (indexToLocFormat) newLoca.writeUInt32BE(cursor, numGlyphs * 4);
  else newLoca.writeUInt16BE(cursor / 2, numGlyphs * 2);

  tables.glyf = Buffer.concat(glyfParts);
  tables.loca = newLoca;
  tables.head.writeUInt32BE(0, 8); // clear checkSumAdjustment

  const outHeader = Buffer.from(header);
  const parts = [outHeader];
  let offset = outHeader.length;
  let headOffset = 0;
  for (let idx = 0; idx < order.length; idx++) {
    const tag = order[idx];
    const data = tables[tag];
    const padded = Buffer.alloc((data.length + 3) & ~3);
    data.copy(padded);
    const dirOff = 12 + idx * 16;
    outHeader.writeUInt32BE(checksum(padded), dirOff + 4);
    outHeader.writeUInt32BE(offset, dirOff + 8);
    outHeader.writeUInt32BE(data.length, dirOff + 12);
    if (tag === 'head') headOffset = offset;
    offset += padded.length;
    parts.push(padded);
  }
  const out = Buffer.concat(parts);
  out.writeUInt32BE((0xB1B0AFBA - checksum(out)) >>> 0, headOffset + 8);
  if (checksum(out) !== 0xB1B0AFBA) throw new Error('Font checksum mismatch');
  fs.writeFileSync(outPath, out);
  console.log(`Patched ${outPath} (${out.length} bytes, checksum=0x${checksum(out).toString(16)})`);
}

if (process.argv.length < 4) {
  console.error('Usage: node fix-thai-vowels.cjs <input.ttf> <output.ttf>');
  process.exit(1);
}
patchThaiVowels(process.argv[2], process.argv[3]);
