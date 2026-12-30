// Reapply the 4.5.1.2 details to a flat, extracted set of project models.
// Only emit changed files. Never resize a native slot or move a weapon grip.
const fs=require('node:fs'), path=require('node:path')
const [source,dest]=process.argv.slice(2)
if(!source || !dest || path.resolve(source)===path.resolve(dest))
  throw Error('node scripts/model-polish.cjs <extracted models> <separate output>')
fs.mkdirSync(dest,{recursive:true})
function edit(name,paint){
  name+='.cub'
  const original=fs.readFileSync(path.join(source,name)), b=Buffer.from(original)
  const [w,h,d]=[0,4,8].map(i=>b.readUInt32LE(i))
  if(b.length!==12+3*w*h*d)throw Error(name)
  function offset(x,y,z){
    if(x<0||x>=w||y<0||y>=h||z<0||z>=d)throw Error(name+' outside native slot')
    return 12+3*(x+w*(y+h*z))
  }
  const get=(...p)=>b.readUIntBE(offset(...p),3)
  function put(x,y,z,c){if(!c)throw Error(name+' missing anchor');b.writeUIntBE(c,offset(x,y,z),3)}
  paint({w,h,d,get,put})
  if(!original.equals(b))fs.writeFileSync(path.join(dest,name),b)
}

// Bridge loose details with their own adjacent pigment.
edit('cow-head',({get,put})=>{for(const x of [1,18])put(x,6,7,get(x,6,8))})
edit('demon-marauder-head2',({get,put})=>{for(const x of [3,22])put(x,7,3,get(x,7,4))})
edit('plant-creature-head',({get,put})=>{
  put(3,5,13,get(3,5,14));put(5,5,13,get(5,5,12))
})
edit('witch-head',({get,put})=>put(7,9,24,get(7,9,25)))
edit('hornet-foot',({get,put})=>{
  // Join the two leg roots only, keeping both tips separate.
  for(let y=2;y<=4;y++)put(0,y,0,get(0,1,0))
})
for(const [name,tint] of [['hornet-hand',0xb4e1f2],['insect-guard-wing',0x995b38]]){
  edit(name,({put})=>{
    for(const x of [1,6])for(const y of [2,8])put(x,y,0,tint)
    for(const x of [2,5])for(const y of [1,9])put(x,y,0,tint)
    for(const x of [3,4])put(x,10,0,tint)
  })
}

// Tier II maces: four mirrored raised studs on the head and a two-tone collar.
for(const [name,z,accent,edge] of [
  ['iron-greatmace2-random10',26,0x9458ec,0xffedac],
  ['iron-mace2-random10',20,0x9458ec,0xffedac],
  ['iron-mace2-random2',20,0x139da8,0xe3fff4],
  ['iron-mace2-random8',20,0xe84018,0xffed95]
]){
  edit(name,({w,h,get,put})=>{
    const cx=w>>1,cy=h>>1
    for(const [dx,dy] of [[1,0],[-1,0],[0,1],[0,-1]]){
      for(let k=-1;k<=1;k++){
        let r=0
        while(r<cx && get(cx+dx*(r+1),cy+dy*(r+1),z+k))r++
        put(cx+dx*r,cy+dy*r,z+k,accent)
        if(r<cx)put(cx+dx*(r+1),cy+dy*(r+1),z+k,k?accent:edge)
      }
      put(cx+dx,cy+dy,z-4,edge)
    }
  })
}
// Carve a contrasting lozenge into both sides of the upper bracelet rim.
for(const metal of ['gold','silver']){
  edit(metal+'-bracelet5-random4',({w,h,d,get,put})=>{
    for(let x=0;x<w;x++)for(let y=0;y<h;y++)for(let z=0;z<d;z++){
      const dist=Math.abs(x-5.5)+Math.abs(y-2)
      if(get(x,y,z) && (z>=9 || z<3) && dist<=2.5)
        put(x,y,z,dist<1?0xffffff:dist<2?(metal==='gold'?0xff6542:0x65dcff):0x291c40)
    }
  })
}
for(const [name,edge,gem] of [
  ['wood-staff2-random4',0xffe294,0x7effe6],
  ['wood-wand2-random4',0xffe294,0x7effe6],
  ['wood-wand5-random6',0xfff199,0xff6939]
]){
  edit(name,({w,h,d,get,put})=>{
    for(let z=d-8;z<d;z++)for(let x=0;x<w;x++)for(let y=0;y<h;y++){
      if(!get(x,y,z))continue
      if(z===d-8 || z===d-6)put(x,y,z,edge)
      if(z>=d-4 && Math.abs(x-(w>>1))+Math.abs(z-(d-3))<=1)
        put(x,y,z,z===d-3 && x===(w>>1)?0xffffff:gem)
    }
  })
}
