const fs = require('fs');
const path = require('path');

const modRoot = path.resolve(__dirname, '..');
const origPath = path.join(modRoot, 'backup', 'dict_en.xml');
const outPath = path.join(modRoot, 'mod', 'dict_en.xml');
const thDir = path.join(modRoot, 'chunks_th');

function extractElements(xmlBody) {
  const re = /<(name|speech|macro)\b([^>]*)>([\s\S]*?)<\/\1>/g;
  const elems = [];
  let m;
  while ((m = re.exec(xmlBody)) !== null) {
    const type = m[1];
    const attrs = m[2].trim();
    const idMatch = attrs.match(/id="([^"]*)"/);
    const tagsMatch = attrs.match(/tags="([^"]*)"/);
    elems.push({
      type,
      attrs,
      id: idMatch ? idMatch[1] : null,
      tags: tagsMatch ? tagsMatch[1] : null,
      text: m[3],
      raw: m[0]
    });
  }
  return elems;
}

function multiset(arr) {
  const map = new Map();
  for (const x of arr) map.set(x, (map.get(x) || 0) + 1);
  return map;
}

function extractTokens(text, re) {
  return [...text.matchAll(re)].map(m => m[0]).sort();
}

function checkBalance(text) {
  let curly = 0, square = 0;
  for (const ch of text) {
    if (ch === '{') curly++;
    else if (ch === '}') curly--;
    else if (ch === '[') square++;
    else if (ch === ']') square--;
    if (curly < 0 || square < 0) return { ok: false, curly, square };
  }
  return { ok: curly === 0 && square === 0, curly, square };
}

function checkSetDiff(label, origArr, thArr) {
  const oSet = new Set(origArr);
  const tSet = new Set(thArr);
  const missing = [...oSet].filter(x => !tSet.has(x));
  const extra = [...tSet].filter(x => !oSet.has(x));
  return { label, missing, extra };
}

// 1. Load original
const origRaw = fs.readFileSync(origPath, 'utf8').replace(/^\uFEFF/, '');
const origBody = origRaw.match(/<root>([\s\S]*)<\/root>/)[1];
const origElems = extractElements(origBody);

// 2. Load translated chunks
const chunks = [];
for (let i = 1; i <= 6; i++) {
  const p = path.join(thDir, `chunk_${i}.xml`);
  if (!fs.existsSync(p)) {
    throw new Error(`Missing chunk: ${p}`);
  }
  chunks.push(fs.readFileSync(p, 'utf8').replace(/^\uFEFF/, '').trim());
}

const mergedBody = '\r\n\r\n  ' + chunks.join('\r\n\r\n  ').replace(/\r?\n/g, '\r\n') + '\r\n\r\n';
const finalXml = '\uFEFF<?xml version="1.0" encoding="utf-8"?>\r\n\r\n<root>' + mergedBody + '</root>\r\n';
fs.writeFileSync(outPath, finalXml, 'utf8');

// 3. Validate merged XML structure against original
const thElems = extractElements(mergedBody);
console.log(`Original elements: ${origElems.length}`);
console.log(`Translated elements: ${thElems.length}`);

let issues = [];
const maxLen = Math.max(origElems.length, thElems.length);
if (origElems.length !== thElems.length) {
  issues.push(`COUNT MISMATCH: orig=${origElems.length}, th=${thElems.length}`);
}

const checkCount = Math.min(origElems.length, thElems.length);
let thaiElemCount = 0;
let tokenWarnings = [];
let braceErrors = [];
let idMismatches = [];

for (let i = 0; i < checkCount; i++) {
  const o = origElems[i];
  const t = thElems[i];
  if (o.type !== t.type || o.id !== t.id || o.tags !== t.tags) {
    idMismatches.push(`[${i}] orig=<${o.type} ${o.attrs}> vs th=<${t.type} ${t.attrs}>`);
    continue;
  }
  if (/[\u0E00-\u0E7F]/.test(t.text)) thaiElemCount++;

  const bal = checkBalance(t.text);
  if (!bal.ok) {
    braceErrors.push(`<${t.type} id="${t.id}"> curly=${bal.curly} square=${bal.square}`);
  }

  for (const [label, re] of [
    ['#tag', /#[a-zA-Z0-9_]+/g],
    ['$tag', /\$[a-zA-Z0-9_]+/g],
    ['*macro', /\*[a-zA-Z0-9_]+/g],
    ['@func', /@[a-zA-Z0-9_]+(?:\([^)]*\))?/g],
  ]) {
    const d = checkSetDiff(label, extractTokens(o.text, re), extractTokens(t.text, re));
    if (d.missing.length || d.extra.length) {
      tokenWarnings.push(`<${t.type} id="${t.id}"> ${label} missing=[${d.missing}] extra=[${d.extra}]`);
    }
  }

  // Check '%' line break count (ignore '%' immediately after digits like 25%)
  const oPct = (o.text.match(/(?<!\d)%/g) || []).length;
  const tPct = (t.text.match(/(?<!\d)%/g) || []).length;
  if (oPct !== tPct) {
    tokenWarnings.push(`<${t.type} id="${t.id}"> % count orig=${oPct} th=${tPct}`);
  }
}

console.log(`Elements containing Thai chars: ${thaiElemCount}/${checkCount}`);
console.log(`ID/attr mismatches: ${idMismatches.length}`);
if (idMismatches.length) console.log(idMismatches.slice(0, 20).join('\n'));
console.log(`Brace balance errors: ${braceErrors.length}`);
if (braceErrors.length) console.log(braceErrors.slice(0, 30).join('\n'));
console.log(`Token warnings: ${tokenWarnings.length}`);
if (tokenWarnings.length) console.log(tokenWarnings.slice(0, 50).join('\n'));

if (issues.length) {
  console.log('FATAL:', issues.join('\n'));
  process.exit(1);
}
console.log(`Wrote ${outPath} (${Buffer.byteLength(finalXml, 'utf8')} bytes)`);
