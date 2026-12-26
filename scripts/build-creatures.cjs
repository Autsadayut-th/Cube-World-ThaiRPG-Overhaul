const fs=require('fs'),path=require('path')
const [src,out]=process.argv.slice(2)
const names='cat cow collie wolf sheep alpaca pig raccoon turtle chicken shepherd-dog squirrel bat hornet ogre troll cyclops werewolf yeti golem imp minotaur skeleton-dog lizard'.split(' ')
// Bounds in each species' local grid, leaving the head and limb sockets alone.
const boxes=[
[8,15,8,0],[10,13,9,0],[8,15,8,0],[8,13,8,0],[12,11,9,0],[8,15,8,0],
[10,16,9,0],[12,17,12,0],[17,20,11,0],[6,9,6,0],[8,15,8,5],[12,17,12,0],
[11,10,15,0],[11,11,15,0],[12,12,12,0],[14,9,16,4],[12,9,16,4],[10,8,10,0],
[14,9,16,4],[14,11,16,4],[10,8,8,0],[14,9,13,1],[8,15,9,1],[10,11,10,0]]
const colors=[0x815046,0x493c39,0xbd7141,0x53667a,0xe2ceb2,0xd5af83,0xe48381,0x645968,0x47946c,0xf3d79d,0x91603c,0xbb602c,0x433355,0xd18a29,0x91604c,0x507468,0x795f85,0x424663,0xb9d9ee,0x536172,0xa13654,0x5c3331,0xded4b7,0x4d8956]
const palettes=[
 [0x143c43,0x227c73,0x54d6a7,0xffdc84,0xcbffdc],
 [0x451f36,0x982f42,0xe35a33,0xffae49,0xfff492],
 [0x262750,0x514eaa,0x9274e9,0x67d8fe,0xe1fcff]]
const all=new Set()
for(const [i,name] of names.entries()){
 const file=name+'-body.cub'
 const original=fs.readFileSync(path.join(src,file))
 const [w,h,l]=[0,4,8].map(k=>original.readUInt32LE(k))
 const [W,H,L,z0]=boxes[i],cx=(w-1)/2,cy=(h-1)/2+(i===23?-1.5:i===3?.75:0)
 if(w*h*l*3+12!==original.length||L+z0>l)throw Error(file)
 const pet=i<12||i===22,fly=i===12||i===13
 for(let style=0;style<3;style++){
  const [ink,base,tint,rim,light]=palettes[style]
  const b=Buffer.alloc(original.length)
  ;[w,h,l].forEach((n,k)=>b.writeUInt32LE(n,4*k))
  const vox=new Set()
  for(let z=0;z<l;z++)for(let y=0;y<h;y++)for(let x=0;x<w;x++){
   const X=Math.abs(x-cx)*2/W,Y=(y-cy)*2/H,Z=(z-z0+.5)*2/L-1
   if(Z<=-1||Z>=1)continue
   const A=Math.abs(Y),u=pet?Y:Z,v=pet?Z:Y
   const taper=fly?.79+.24*u:pet?1-.12*Math.abs(u):.85+.19*u
   const shell=i===8,fluff=[4,5,18].includes(i)
   const p=shell?2.1:fluff?3.7:2.9
   const r=(X/taper)**p+Math.abs(v)**p+Math.abs(u)**p
   let c=r<1?colors[i]:0
   if(c && (pet?Z<-.45:Z<-.68))c=fluff?0xffeed4:ink
   const belt=Math.abs(u+.45)<1.2/(pet?H:L)
   const face=pet?Z>-.34:Z>-.5
   if(c && face){
    if(style===0){
     // Leaf scale mantle with a brass border and split central vine.
     const band=Math.floor((u+1)*5+X*2)
     c=band%3===0?base:band%3===1?tint:ink
     if(u<-.55)c=colors[i]
     if(X<.19)c=rim
    }else if(style===1){
     const stripe=Math.abs(u+.12)-.65*X
     c=stripe<-.18?ink:stripe<.06?rim:stripe<.32?tint:base
     if(u<-.58)c=colors[i]
    }else{
     c=Math.abs(u)+X<.54?tint:Math.abs(u)+X<.74?rim:base
     if(u<-.58)c=ink
     if(X<.18 && Math.abs(u)<.26)c=light
    }
   }
   if(c && belt)c=rim
   if(c && fly && Z<-.3)c=(z%3===0)?rim:ink
   // Distinct silhouettes: layered leaves, raised ridge, paired crystal fins.
   if(pet){
    if(style===0 && Z>.05 && Z<.63 && X<1.19 && A<.62 && (y+i)%4!==0)c=X>.9?rim:base
    if(style===1 && X<.25 && Z>.4 && Z<1 && A<.77 && (y+i)%3!==0)c=Z>.76?light:tint
    if(style===2 && Z>.24 && X<.95 && X>.26 && A<.5 && Z+X*.45+A*.7<1.33)c=Z>.72?light:tint
    if(X<.32 && A<.21 && Z>.5 && c)c=light
   }else{
    const shoulder=fly?.17:.46
    if(style===0 && Math.abs(Z-shoulder)<.25 && X<1.13 && A<.59)c=Z>shoulder?rim:base
    if(style===1 && X<1.18 && X>.51 && A<.42 && Z>.04 && Z<.97-X*.23)c=Z>.51?tint:ink
    if(style===2 && X>.33 && X<1.04 && A<.56 && Z>.08 && Z<.97-Math.abs(X-.7)*1.4)c=Z>.63?light:tint
    const jewel=X+Math.abs(Z-.12)
    if(c && A>.36 && jewel<.59)c=jewel<.26?light:jewel<.39?rim:ink
   }
   if(c){const n=x+w*(y+h*z);b.writeUIntBE(c,12+3*n,3);vox.add(n)}
  }
  // Only keep the connected torso, including all face-adjacent plates.
  const sizes=[]
  while(vox.size){
   const q=[vox.values().next().value];vox.delete(q[0])
   for(const k of q)for(const j of [k-1,k+1,k-w,k+w,k-w*h,k+w*h]){
    if(!vox.has(j)||Math.abs(k%w-j%w)+Math.abs(Math.floor(k/w)%h-Math.floor(j/w)%h)+Math.abs(Math.floor(k/w/h)-Math.floor(j/w/h))!==1)continue
    vox.delete(j);q.push(j)
   }
   sizes.push(q)
  }
  sizes.sort((a,b)=>b.length-a.length)
  if(sizes[0].length<W*H*L*.25)throw Error(file)
  for(const group of sizes.slice(1))for(const n of group)b.writeUIntBE(0,12+3*n,3)
  all.add(b.toString('base64'))
  const dir=path.join(out,['Jade','Ember','Frost'][style])
  fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,file),b)
 }
}
if(all.size!==72)throw Error('duplicate')
console.log(all.size+' distinct connected bodies')
