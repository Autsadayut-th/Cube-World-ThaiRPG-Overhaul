// Validate the actual installed CUBs in the temporary fixture from models.ps1.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {createHash}=require('node:crypto')
const root=path.join(__dirname,'..'),dir=process.argv[2]
const read=name=>fs.readFileSync(path.join(root,name),'utf8').trim()
const manifest=read('mod/models/manifest.csv').split(/\r?\n/).slice(1)
const dimensions=new Map(read('scripts/expansion-slots.csv').split(/\r?\n/).slice(1)
  .map(row=>{const [name,...dims]=row.split(',');return [name,dims.map(Number)]}))
const armor=new Map(read('scripts/armor-slots.csv').split(/\r?\n/).slice(1)
  .map(row=>{const [name,...dims]=row.split(',');return [name,dims.map(Number)]}))
assert.equal(armor.size,400)
const adventure=new Map(read('mod/models/adventure-slots.csv').split(/\r?\n/).slice(1)
  .map(row=>{const [name,w,h,d]=row.split(',');return [name,[+w,+h,+d]]}))
assert.equal(adventure.size,33)
const armorExtra=new Map(read('mod/models/armor-extra-slots.csv').split(/\r?\n/).slice(1)
  .map(row=>{const [name,w,h,d]=row.split(',');return [name,[+w,+h,+d]]}))
assert.equal(armorExtra.size,201)
const weaponsExtra=new Map(read('mod/models/weapons-extra-slots.csv').split(/\r?\n/).slice(1)
  .map(row=>{const [name,w,h,d]=row.split(',');return [name,[+w,+h,+d]]}))
assert.equal(weaponsExtra.size,426)
const jewelry=new Map(read('mod/models/jewelry-slots.csv').split(/\r?\n/).slice(1)
  .map(row=>{const [name,w,h,d]=row.split(',');return [name,[+w,+h,+d]]}))
assert.equal(jewelry.size,102)
const items=new Map(read('mod/models/items-slots.csv').split(/\r?\n/).slice(1)
  .map(row=>{const [name,w,h,d]=row.split(',');return [name,[+w,+h,+d]]}))
assert.equal(items.size,151)
const village=Array.from(read('src/lp/VillageSlots.inc').matchAll(/"([a-z0-9-]+\.cub)", (\d+), (\d+)u/g))
assert.equal(village.length,40)
const hashes=new Set(),wild=new Set(),packs=new Set()
for(const line of manifest){
  const [group,pack,name,expected]=line.replaceAll('"','').split(',')
  const b=fs.readFileSync(path.join(dir,name))
  const sha=createHash('sha256').update(b).digest('hex')
  assert.equal(sha,expected.toLowerCase(),name)
  assert(!hashes.has(sha),'duplicate mesh: '+name)
  hashes.add(sha);packs.add(pack)
  if(group==='wild-breeds')wild.add(name)
  const [w,h,d]=[0,4,8].map(i=>b.readUInt32LE(i))
  assert(w && h && d && b.length===12+3*w*h*d,'invalid dimensions: '+name)
  if(pack.endsWith('/astral.zip')){
    assert.deepEqual([w,h,d],dimensions.get(name),name)
    dimensions.delete(name)
  }
  if(group==='village'){
    const index=village.findIndex(m=>m[1]===name)
    assert(index>=0,name)
    assert.equal(pack,'village/life.zip')
    let hash=2166136261
    for(const byte of b)hash=Math.imul(hash^byte,16777619)>>>0
    assert.equal(hash,+village[index][3],name)
    assert.equal(b.length,+village[index][2],name)
    assert.deepEqual([w,h,d],[[18,16,16],[18,16,16],[9,10,4],[5,8,4],[14,12,10]][index%5],name)
  }
  const paired=(group==='armor'||group==='armor-extra')&&name.includes('-shoulder')
  if(group==='armor'){
    assert.equal(pack,'armor/remastered.zip')
    assert.deepEqual([w,h,d],armor.get(name),name)
    armor.delete(name)
  }
  if(group==='armor-extra'){
    assert.equal(pack,'armor/materials.zip')
    assert.deepEqual([w,h,d],armorExtra.get(name),name)
    armorExtra.delete(name)
  }
  if(group==='weapons-extra'){
    assert.equal(pack,'weapons/extra.zip')
    assert.deepEqual([w,h,d],weaponsExtra.get(name),name)
    weaponsExtra.delete(name)
  }
  if(group==='jewelry'){
    assert.equal(pack,'jewelry/remastered.zip')
    assert.deepEqual([w,h,d],jewelry.get(name),name)
    jewelry.delete(name)
  }
  if(group==='items'){
    assert.equal(pack,'items/remastered.zip')
    assert.deepEqual([w,h,d],items.get(name),name)
    items.delete(name)
  }
  if(group==='adventure'){
    assert.equal(pack,'adventure/remastered.zip')
    assert.deepEqual([w,h,d],adventure.get(name),name)
    adventure.delete(name)
  }
  const n=w*h*d,alive=new Uint8Array(n),queue=new Uint32Array(n)
  let count=0,tail=0
  for(let i=0;i<n;i++)if(b.readUIntBE(12+3*i,3)){alive[i]=1;count++}
  assert(count,'empty mesh: '+name)
  function visit(i){if(alive[i]){alive[i]=0;queue[tail++]=i}}
  visit(alive.indexOf(1))
  for(let j=0;j<tail;j++){
    const i=queue[j],x=i%w,y=Math.floor(i/w)%h
    if(x)visit(i-1)
    if(x+1<w)visit(i+1)
    if(y)visit(i-w)
    if(y+1<h)visit(i+w)
    if(i>=w*h)visit(i-w*h)
    if(i+w*h<n)visit(i+w*h)
  }
  if(paired){
    // A centered gap and mirrored colors guarantee a second matching island.
    for(let i=0;i<n;i++){
      const x=i%w
      if(x>=w/2-2&&x<w/2+2)assert.equal(b.readUIntBE(12+3*i,3),0,name)
      assert.equal(b.readUIntBE(12+3*i,3),b.readUIntBE(12+3*(i+w-1-2*x),3),name)
    }
    assert.equal(tail*2,count,name)
  }else assert.equal(tail,count,'detached voxels: '+name)
}
assert.equal(armor.size,0);assert.equal(armorExtra.size,0);assert.equal(weaponsExtra.size,0);assert.equal(jewelry.size,0);assert.equal(items.size,0);assert.equal(adventure.size,0);assert.equal(hashes.size,2263);assert.equal(packs.size,15);assert.equal(dimensions.size,0)
const slots=['chest','shoulder','foot'].flatMap(part=>
  Array.from({length:part==='foot'?2:5},(_,i)=>'spike-'+part+(i+1)))
slots.push(...Object.values(require('../scripts/wild-slots.json')))
assert.equal(slots.length,36)
assert.deepEqual(wild,new Set(slots.map(x=>x+'.cub')))
console.log('PASS 2263 unique CUBs, 911 weapons, 601 armor, 102 jewelry, 151 items, 40 Village Life parts, 185 character parts, 33 adventure items, 15 packs, 168 Astral dimensions, 36 Wild slot names')
