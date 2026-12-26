// Generate new local voxel meshes. +Y faces the muzzle, +Z points up.
const fs=require('fs'),path=require('path'),out=process.argv[2]
fs.mkdirSync(out,{recursive:true})
const slots=['chest1','chest2','chest3','chest4','chest5','shoulder1','shoulder2','shoulder3','shoulder4','shoulder5','foot1','foot2']
const dims=[[14,15,12,14,16,8],[14,15,12,21,21,14],[14,15,12,14,16,8],[14,14,12,14,16,8],[18,16,20,14,12,14],[18,16,20,16,11,20]]
const palettes=[
 [0x284870,0x538eb7,0xbef2fb,0xfff8da,0x41e5eb,0xf2af51],
 [0x341c30,0x693040,0xa7452a,0xffeba5,0xff5e19,0xffb629],
 [0x201937,0x422966,0x8252ac,0xffe3b8,0x44ffc3,0xe7a6ff],
 [0x211b2b,0x514255,0xa9927f,0xffefd0,0xff3650,0xb3293d],
 [0x3b2531,0x793d35,0xb85a3a,0xffe1a3,0xff981e,0xe0ab46],
 [0x1c3659,0x336698,0x77bceb,0xe2feff,0x39fff8,0x91eefa]]
const black=0x100f20
const ids=new Set(),icons=[]
for(let i=0;i<6;i++)for(let body=0;body<=1;body++){
 const [w,h,l]=dims[i].slice(body*3),b=Buffer.alloc(12+w*h*l*3)
 ;[w,h,l].forEach((v,j)=>b.writeUInt32LE(v,4*j))
 const [ink,base,mid,ivory,eye,gold]=palettes[i]
 function put(x,y,z,c){
   x=Math.round(x+(w-1)/2);y=Math.round(y);z=Math.round(z)
   if(x>=0&&x<w&&y>=0&&y<h&&z>=0&&z<l)b.writeUIntBE(c,12+3*(x+w*(y+h*z)),3)
 }
 function box(x,r,y,t,z,u,c){
   for(let a=Math.ceil(x+(w-1)/2);a<=r+(w-1)/2;a++)
    for(let j=y;j<=t;j++)for(let k=z;k<=u;k++)put(a-(w-1)/2,j,k,c)
 }
 function pair(a,d,y,t,z,u,c){box(a,d,y,t,z,u,c);box(-d,-a,y,t,z,u,c)}
 function core(cx,cy,cz,rx,ry,rz,color,p=3){
  for(let x=-(w-1)/2;x<w/2;x++)for(let y=0;y<h;y++)for(let z=0;z<l;z++){
   let a=Math.abs(x-cx)/rx,v=Math.abs(y-cy)/ry,q=Math.abs(z-cz)/rz
   if(a**p+v**p+q**p<=1)put(x,y,z,typeof color==='function'?color(Math.abs(x),y,z):color)
  }
 }
 if(!body && (i===0||i===2||i===3)){
  const skull=i===3,cat=i===2
  core(0,5,4,5.8,5.6,4.3,(x,y,z)=>z<2?base:skull&&y>6?ivory:z>6?mid:base)
  pair(4,6,4,7,2,5,skull?ink:mid)
  pair(4,5,4,7,6,9,ink);pair(3,4,4,6,8,10,ink)
  pair(4,5,5,6,10,11,skull?mid:cat?gold:ivory)
  pair(4,5,8,8,6,8,cat?gold:mid)
  if(!cat)core(0,10,3,3.2,4,2.2,skull?ivory:0xffedcc)
  else box(-2,2,10,11,2,4,mid)
  pair(2,4,9,10,4,6,black)
  pair(2,3,11,11,4,5,eye)
  pair(3,4,10,10,6,6,skull?mid:ink)
  if(skull){
   pair(1,4,8,9,7,7,ivory);box(-1,1,9,11,5,7,ivory)
   pair(2,3,11,12,1,3,ivory);pair(1,2,12,13,1,1,black)
   pair(4,6,7,8,2,3,ivory)
  }else if(cat){
   pair(4,6,9,9,3,3,gold);pair(5,6,8,9,1,1,mid)
   box(-1,1,9,10,6,7,gold);box(-1,1,10,10,7,7,ivory)
   pair(1,2,9,9,7,8,ivory)
  }else{
   box(-1,1,8,10,5,7,ivory);pair(5,6,2,6,5,6,eye)
   pair(5,6,1,4,6,7,ivory);pair(4,5,9,9,2,3,ivory)
  }
  box(-1,1,cat?12:13,cat?12:13,3,4,black)
 }else if(!body && i===1){
  core(0,6,4.5,6,6.8,4.5,(x,y,z)=>z<3?mid:z<6?base:ink)
  box(-4,4,10,13,2,5,base);box(-3,3,13,14,2,3,gold)
  pair(3,5,9,11,5,7,black);pair(3,4,12,12,5,6,eye)
  pair(1,2,13,13,5,5,ink)
  for(let k=0;k<4;k++)pair(k,k+2,6,10-k,7+k,8+k,k===3?gold:eye)
  pair(5,6,4,8,4,6,mid);pair(5,6,5,6,6,7,gold)
 }else if(!body && i===4){
  core(0,7,8,7,6.8,7.3,(x,y,z)=>z>12?ink:z<6?base:mid)
  box(-5,5,10,14,3,6,base);box(-4,4,15,15,5,5,ink)
  box(-4,4,13,14,8,12,ink);box(-3,3,14,15,9,11,eye)
  box(-1,1,15,15,9,11,black);box(-1,1,15,15,11,11,ivory)
  pair(3,4,14,15,5,7,ivory)
  pair(6,8,4,8,10,13,gold);pair(7,8,3,6,14,16,ivory)
  box(-2,2,3,10,14,16,gold);box(-1,1,5,9,17,18,eye)
 }else if(!body){
  core(0,7,8,7.8,6,6.8,(x,y,z)=>z<5?ink:z>11?mid:base,4)
  box(-6,6,12,13,6,11,ink);pair(1,5,14,14,8,9,eye)
  pair(3,6,13,14,10,11,ivory);pair(4,6,12,13,4,6,mid)
  for(let k=0;k<4;k++)box(-3+k,3-k,12,14,5-k,5-k,k===0?eye:mid)
  for(let x of [-6,-3,0,3,6]){
   let a=18-Math.abs(x)*.7
   box(x-1.5,x+1.5,5,9,12,Math.floor(a),mid)
   box(x-1,x+1,6,8,Math.floor(a),Math.floor(a)+1,ivory)
  }
 }else if(i===1){
  core(0,10,4,9.3,10,4.3,base)
  core(0,10,4,10.2,10.4,7.8,(x,y,z)=>{
   const d=Math.abs(y-10)
   if(z<4)return base
   if(z===4)return gold
   return (Math.abs(x-4)+d*.36<1.4||Math.abs(d-5)<.75||x===0)?eye:ink
  })
  box(-2,2,8,12,10,11,mid);box(-1,1,9,11,12,12,eye);put(0,10,13,gold)
 }else if(i<4){
  core(0,7.5,3.5,4.2,7.6,4.2,(x,y,z)=>{
   if(y===12||y===11)return gold
   if(z<2)return i===0?ivory:ink
   if(i===3)return y%3===0 && z>2?ivory:ink
   if(i===2)return z>4&&Math.abs(y-6)+x<4?mid:ink
   return z>5?mid:base
  })
  if(i===0){pair(4,6,4,9,4,5,ivory);pair(5,6,2,5,5,6,eye)}
  if(i===2){pair(3,4,6,8,3,5,gold);pair(4,5,7,7,4,4,eye)}
  if(i===3){
   // Broaden Skull.Wolf shoulder & hip guards so wolf-hand/wolf-foot legs seat flush without sticking out
   const slate=0x44556a;
   pair(3,5,2,5,2,5,slate); pair(3,5,10,13,2,5,slate);
   pair(3,4,9,13,5,6,gold); pair(3,4,2,5,5,6,ink);
   box(-1,1,2,11,6,7,ivory);
  }
 }else{
  const o=i===5?4:0
  core(0,5,o+7,6.2,5.1,7.6,(x,y,z)=>z<o+4?ink:z===o+4?gold:base)
  for(let k=0;k<4;k++){
   pair(k,k+2,9,10,o+6+k,o+7+k,k===0?eye:gold)
   pair(5,6+k%2,2,8,o+8+k,o+9+k,k===0?ink:k===3?ivory:mid)
  }
  box(-1,1,10,10,o+7,o+9,eye)
  if(i===5)pair(5,7,4,7,16,18,ivory)
 }
 const file='spike-'+slots[2*i+body]+'.cub'
 const vox=new Set()
 for(let j=12;j<b.length;j+=3)if(b.readUIntBE(j,3))vox.add((j-12)/3)
 let groups=[]
 while(vox.size){
   const q=[vox.values().next().value];vox.delete(q[0])
   for(let n of q)for(let m of [n-1,n+1,n-w,n+w,n-w*h,n+w*h]){
    if(!vox.has(m)||Math.abs(n%w-m%w)+Math.abs(Math.floor(n/w)%h-Math.floor(m/w)%h)+Math.abs(Math.floor(n/w/h)-Math.floor(m/w/h))!==1)continue
    vox.delete(m);q.push(m)
   }
   groups.push(q.length)
 }
 if(groups.length!==1)throw Error(file+' disconnected '+groups)
 if(!body){let pixels=[];for(let z=l-1;z>=0;z--)for(let x=0;x<w;x++){let c=0;for(let y=h-1;y>=0&&!c;y--)c=b.readUIntBE(12+3*(x+w*(y+h*z)),3);pixels.push('0x'+c.toString(16))}icons.push('{'+w+','+l+',{'+pixels.join(',')+'}}')}
 ids.add(b.toString('base64'));fs.writeFileSync(path.join(out,file),b)
}
if(ids.size!==12)throw Error('duplicate')
console.log('12 distinct connected models')
fs.writeFileSync(path.join(__dirname,'../src/lp/WildPortraits.h'),'// Generated by build-wild-models.cjs\nstatic const struct {int w,h; unsigned rgb[360];} portraits[6]={\n'+icons.join(',\n')+'\n};\n')
