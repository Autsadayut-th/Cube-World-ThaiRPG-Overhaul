const fs=require('fs'),path=require('path'),assert=require('assert/strict')
const dir=process.argv[2],out=process.argv[3]
const rows=fs.readFileSync(path.join(__dirname,'../mod/models/character-slots.csv'),'utf8').trim().split(/\r?\n/).slice(1)
const models=new Map()
for(const row of rows){
 const [name,W,H,D]=row.split(','),w=+W,h=+H,d=+D
 const b=fs.readFileSync(path.join(dir,name)),vox=new Map()
 assert.deepEqual([0,4,8].map(i=>b.readUInt32LE(i)),[w,h,d],name)
 for(let z=0;z<d;z++)for(let y=0;y<h;y++)for(let x=0;x<w;x++){
   let color=b.readUIntBE(12+3*(x+w*(y+h*z)),3)
   if(color)vox.set(x-w/2+12+24*(y-Math.floor(h/2)+12+24*(z-Math.floor(d/2)+12)),color)
 }
 models.set(name,vox)
}
assert.equal(models.size,185)
let pairs=0
if(out)fs.mkdirSync(out,{recursive:true})
for(const r of ['human','elf','dwarf','orc','goblin','frogman','lizard','undead'])for(const sex of ['m','f']){
 let heads=[...models.keys()].filter(n=>n.startsWith(r+'-head-'+sex))
 let hairs=[...models.keys()].filter(n=>n.startsWith(r+'-hair-'+(r==='lizard'?'m':sex)))
 assert(heads.length&&hairs.length)
 const shapes=new Set(hairs.map(n=>Array.from(models.get(n).keys()).join(",")))
 assert.equal(shapes.size,hairs.length,r+" "+sex+" duplicate cut")
 for(const hn of heads)for(const sn of hairs){
   let a=models.get(hn),b=models.get(sn),touch=false
   for(const k of b.keys()){
     assert(!a.has(k),[hn,sn,k%24-12,Math.floor(k/24)%24-12,Math.floor(k/576)-12].join(' '))
     if(!touch)touch=[1,-1,24,-24,576,-576].some(d=>a.has(k+d))
   }
   assert(touch,hn+' detached '+sn)
   pairs++
 }
 if(out){
   const mesh=Buffer.alloc(12+24**3*3)
   for(let i=0;i<12;i+=4)mesh.writeUInt32LE(24,i)
   for(const n of [heads[sex==='f'?1:0],hairs[sex==='f'?(r==='lizard'?3:2):0]])
     for(const [k,c] of models.get(n))mesh.writeUIntBE(c,12+3*k,3)
   fs.writeFileSync(path.join(out,r+'-'+sex+'.cub'),mesh)
 }
}
assert.equal(pairs,570)
console.log('PASS',pairs,'head/hair pairs across 16 race/sex combinations')
