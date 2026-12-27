const slots=require('./wild-slots.json')
const fs=require('fs'),path=require('path')
const dir=path.resolve(__dirname,'../mod/models/wild-breeds')
const palettes=[
 [0x181631,0x392862,0x9259d1,0xe6ceff,0x5dffd9,0xffcd65],
 [0x301e32,0x813c38,0xd06e42,0xffebbd,0xffaf12,0xf5be52],
 [0x291c32,0x62263a,0xbd4226,0xffefaa,0xff6518,0xffc035],
 [0x122748,0x23508a,0x5caeef,0xe0ffff,0x21fff5,0x95eaff]]
for(const [id,parts] of [[7,{a:'spike-chest5',b:'spike-shoulder1',h:'2h',f:'2f',t:'2t'}],[8,{a:'spike-chest3',b:'spike-chest4',f:'1f'}]]){
 const p=id===7?0:2
 const [ink,base,mid,white,eye,gold]=palettes[p+1]
 for(const [code,src] of Object.entries(parts)){
  const b=fs.readFileSync(path.join(dir,(slots[src]||src)+'.cub'))
  const [w,h,l]=[0,4,8].map(i=>b.readUInt32LE(i))
  for(let i=12;i<b.length;i+=3){
   const n=palettes[p].indexOf(b.readUIntBE(i,3))
   if(n>=0)b.writeUIntBE(palettes[p+1][n],i,3)
  }
  function box(x1,x2,y1,y2,z1,z2,c){
   for(let x=x1;x<=x2;x++)for(let y=y1;y<=y2;y++)for(let z=z1;z<=z2;z++)
    b.writeUIntBE(c,12+3*(x+w*(y+h*z)),3)
  }
  if(id===7 && code==='a'){
   box(1,12,11,12,4,7,ink)
   box(3,10,13,13,4,7,eye);box(4,9,13,13,3,8,gold)
   box(6,7,13,13,4,7,0x100f20);box(5,6,13,13,7,7,white)
   for(const x of [2,10])box(x,x+1,5,7,9,11,white)
  }
  if(id===8 && code==='b'){
   for(const x of [4,10,16]){
    box(x-1,x+1,8,12,9,12,mid);box(x,x,9,11,12,13,white)
   }
   box(9,11,9,11,13,13,eye)
  }
  const vox=new Set()
  for(let i=12;i<b.length;i+=3)if(b.readUIntBE(i,3))vox.add((i-12)/3)
  const todo=[vox.values().next().value];vox.delete(todo[0])
  for(const n of todo)for(const d of [-1,1,-w,w,-w*h,w*h]){
   const m=n+d
   if(vox.has(m)&&Math.abs(n%w-m%w)+Math.abs(Math.floor(n/w)%h-Math.floor(m/w)%h)+Math.abs(Math.floor(n/w/h)-Math.floor(m/w/h))===1){vox.delete(m);todo.push(m)}
  }
  if(vox.size)throw Error(src+' disconnected '+vox.size)
  fs.writeFileSync(path.join(dir,slots[id+code]+'.cub'),b)
 }
}
