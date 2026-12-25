const fs = require('fs');
const path = require('path');

const fipPath = 'c:\\Program Files (x86)\\Steam\\steamapps\\common\\Cube World\\CubeWorldRetouch.fip';
const outPath = 'C:\\Users\\Pc\\.gemini\\antigravity\\scratch\\CubeWorld-Thai-Mod\\scripts\\retouch_strings.txt';
const buf = fs.readFileSync(fipPath);

// Parse PE sections to scan ONLY .rdata
const peOff = buf.readInt32LE(0x3C);
const numSec = buf.readUInt16LE(peOff + 6);
const optSize = buf.readUInt16LE(peOff + 20);
const secTable = peOff + 24 + optSize;
let rdataStart = 0, rdataSize = 0;
for (let i = 0; i < numSec; i++) {
  const o = secTable + i * 40;
  const name = buf.slice(o, o + 8).toString('ascii').replace(/\0+$/, '');
  if (name === '.rdata') {
    rdataStart = buf.readUInt32LE(o + 20);
    rdataSize = buf.readUInt32LE(o + 16);
  }
}
console.log(`.rdata raw=0x${rdataStart.toString(16)} size=0x${rdataSize.toString(16)}`);
const rdata = buf.slice(rdataStart, rdataStart + rdataSize);

const skipRe = /^(api-ms|ext-ms|__crt|std::|bad |invalid |generic|system|iostream|unknown|not |\.|_|[a-z]+-[a-z]+-[a-z]+|.*[\\\/]|.*\.ini$|.*\.txt$|.*\.dll$|.*\.fip$|.*\.exe$|.*\.dat$|.*\.cfg$|.*\.cwb$|.*%\d|Kill credit|Quests:|Map:|Hotbar:|Menu bar:|Fourth skill:|Skill raised:|PvP:|Loaded |Error|Cannot |Failed |Missing |Warning|Copyright|Microsoft|Visual|Windows|CRT|Locale|Jan|Feb|Mar|Apr|May|Jun|Jul|Aug|Sep|Oct|Nov|Dec|Sun|Mon|Tue|Wed|Thu|Fri|Sat)/i;

// Extract UTF-16LE strings
const wSet = new Set();
let i = 0;
while (i + 3 < rdata.length) {
  let j = i;
  while (j + 1 < rdata.length) {
    const c = rdata.readUInt16LE(j);
    if (c >= 0x20 && c <= 0x7E) j += 2;
    else break;
  }
  const len = (j - i) / 2;
  if (len >= 2 && len <= 120 && j + 1 < rdata.length && rdata.readUInt16LE(j) === 0) {
    const s = rdata.slice(i, j).toString('utf16le');
    if (/[A-Za-z]{2,}/.test(s) && !skipRe.test(s) && !/^[a-z0-9_:\-]+$/.test(s)) {
      wSet.add(s);
    }
    i = j + 2;
  } else {
    i += 2;
  }
}

// Extract ASCII strings (looking for Retouch UI/Skill/Quest strings!)
const aSet = new Set();
i = 0;
while (i < rdata.length) {
  let j = i;
  while (j < rdata.length && rdata[j] >= 0x20 && rdata[j] <= 0x7E) j++;
  const len = j - i;
  if (len >= 3 && len <= 140 && j < rdata.length && rdata[j] === 0) {
    const s = rdata.slice(i, j).toString('ascii');
    if (/[A-Za-z]{2,}/.test(s) &&
        !skipRe.test(s) &&
        !/^[a-z0-9_:\-\.\/]+$/.test(s) &&
        !/^\?\??[A-Za-z]/.test(s) &&
        !/^([A-Z]{2,}[0-9]+|0x)/.test(s) &&
        !/\[[0-9a-zA-Z:]+\]/.test(s) &&
        !/^[A-Z][a-z]+([A-Z][a-z]+){2,}$/.test(s) &&
        (/ /.test(s) || /^[A-Z][A-Z0-9 !?]+$/.test(s) || /^[A-Z][a-z]{2,}$/.test(s))) {
      aSet.add(s);
    }
    i = j + 1;
  } else {
    i++;
  }
}

const out = [
  `=== UTF-16LE (${wSet.size}) ===`,
  ...[...wSet],
  '',
  `=== ASCII (${aSet.size}) ===`,
  ...[...aSet]
];
fs.writeFileSync(outPath, out.join('\n'), 'utf8');
console.log(`UTF-16LE: ${wSet.size}, ASCII: ${aSet.size}`);
