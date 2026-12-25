const fs = require('fs');
const path = require('path');

const modRoot = 'C:\\Users\\Pc\\.gemini\\antigravity\\scratch\\CubeWorld-Thai-Mod';
const srcPath = path.join(modRoot, 'backup', 'dict_en.xml');
const raw = fs.readFileSync(srcPath, 'utf8').replace(/^\uFEFF/, '');

// Find line ranges of major parts
const lines = raw.split(/\r?\n/);
const tagStarts = {};
for (let i = 0; i < lines.length; i++) {
  const m = lines[i].match(/^\s*<(name|speech|macro)\b/);
  if (m) {
    const t = m[1];
    if (!tagStarts[t]) tagStarts[t] = { first: i + 1, last: i + 1, count: 0 };
    tagStarts[t].last = i + 1;
    tagStarts[t].count++;
  }
}
console.log('Tag line ranges:', tagStarts);

// Split raw into ordered chunks of ~950 lines each (always splitting at blank lines between top-level elements)
const outDir = path.join(modRoot, 'chunks_en');
fs.mkdirSync(outDir, { recursive: true });

// Extract exact top-level element blocks using regex keeping comments and root wrapper info
const bodyMatch = raw.match(/<root>([\s\S]*)<\/root>/);
if (!bodyMatch) throw new Error('Could not find <root>');
const body = bodyMatch[1];

const tokenRe = /<!--[\s\S]*?-->|<(name|speech|macro)\b[^>]*>[\s\S]*?<\/\1>/g;
const blocks = [];
let m;
while ((m = tokenRe.exec(body)) !== null) {
  blocks.push(m[0]);
}
console.log('Total blocks (incl comments):', blocks.length);

// Group into 4 balanced chunks by character count
const totalChars = blocks.reduce((s, b) => s + b.length, 0);
console.log('Total body chars:', totalChars);

const target = Math.ceil(totalChars / 6);
const chunks = [];
let cur = [];
let curLen = 0;
for (const b of blocks) {
  if (cur.length > 0 && curLen + b.length > target && chunks.length < 5) {
    chunks.push(cur);
    cur = [];
    curLen = 0;
  }
  cur.push(b);
  curLen += b.length;
}
if (cur.length > 0) chunks.push(cur);

chunks.forEach((c, idx) => {
  const fn = path.join(outDir, `chunk_${idx + 1}.xml`);
  const content = c.join('\r\n\r\n') + '\r\n';
  fs.writeFileSync(fn, content, 'utf8');
  console.log(`chunk_${idx + 1}.xml: ${c.length} blocks, ${content.length} chars, ${(content.split(/\r?\n/)).length} lines`);
});
