// Generate new local voxel meshes. +Y faces the muzzle, +Z points up.
const fs=require('fs'),path=require('path'),out=process.argv[2]
fs.mkdirSync(out,{recursive:true})
const slots=['chest1','chest2','chest3','chest4','chest5','shoulder1','shoulder2','shoulder3','shoulder4','shoulder5','foot1','foot2']
const dims=[[14,15,12,14,16,8],[14,15,12,21,21,14],[14,15,12,14,16,8],[14,14,12,14,16,8],[18,16,20,14,12,14],[18,16,20,16,11,20]]
const palettes=[
 [0x182e53,0x366696,0x83caef,0xf3fbff,0x43e4ef,0xffb54b],
 [0x291c32,0x62263a,0xbd4226,0xffefaa,0xff6518,0xffc035],
 [0x181631,0x392862,0x9259d1,0xe6ceff,0x5dffd9,0xffcd65],
 [0x17182a,0x35354c,0x777692,0xffefd2,0xff3148,0xb72845],
 [0x301e32,0x813c38,0xd06e42,0xffebbd,0xffaf12,0xf5be52],
 [0x122748,0x23508a,0x5caeef,0xe0ffff,0x21fff5,0x95eaff]]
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
 if(i===0 && !body){
  // Northern collie: tapered ears, split mask, white blaze and amber eyes.
  core(0,5,4,5.9,5.6,4.6,(x,y,z)=>z<3?ivory:x<1&&y>=5?ivory:z>6?mid:base,3.2)
  for(let k=0;k<5;k++){
   pair(1.5+k*.85,5.5,3,6,7+k,7+k,ink)
   if(k<4)pair(2.5+k*.6,4.5,6,6,7+k,7+k,mid)
  }
  pair(4.5,6.5,3,7,2,4,ivory)
  pair(5.5,6.5,2,5,4,5,mid)
  pair(3.5,5.5,7,9,2,3,ivory)
  pair(1.5,4.5,8,10,4,6,ink)
  pair(2.5,4.5,11,11,4,6,black)
  pair(3.5,4.5,11,11,4,5,gold)
  pair(3.5,3.5,11,11,6,6,ivory)
  pair(2.5,4.5,9,10,7,7,mid)
  box(-.5,.5,8,11,4,7,ivory)
  core(0,10.5,2.6,3.2,3.6,2.1,ivory)
  box(-1.5,1.5,13,14,3,4,black)
  box(-.5,.5,14,14,2,2,ink)
 }else if(i===0){
  core(0,7.5,3.5,4.9,7.9,4.3,(x,y,z)=>
   z<2||y>=12?ivory:z>=6&&x<2?mid:z<4?ink:base)
  for(let k=0;k<3;k++){
   pair(3.5,5.5,9+k,12,2+k,4+k,ivory)
   pair(4.5,5.5,6+k,8+k,3+k,3+k,mid)
  }
  core(0,12,4,5.6,1.15,4.1,ink,4)
  box(-1.5,1.5,13,14,1,3,gold)
  box(-.5,.5,14,15,2,3,eye)
 }else if(i===1 && !body){
  // Basalt brow and a hooked, sunlit beak.
  core(0,6,5,6.3,6.6,5.2,(x,y,z)=>z<3?mid:z<7?base:ink)
  box(-4,4,10,13,2,4,mid);box(-3,3,13,14,3,4,gold)
  box(-1,1,14,14,2,3,ivory)
  pair(2,5,10,11,5,7,ink);pair(3,5,12,13,5,6,gold)
  pair(3,4,13,13,6,6,ivory);pair(2,6,9,11,7,8,mid)
  for(let k=0;k<3;k++)box(k-3,3-k,4+k,9-k,9+k,9+k,k===2?gold:eye)
  pair(5,7,4,7,4,6,mid);pair(6,7,5,6,5,5,eye)
 }else if(i===1){
  core(0,10,4,10.4,10.4,4.2,(x,y,z)=>z<3?mid:z===4?gold:ink)
  core(0,10,5,9.6,9.6,7.1,(x,y,z)=>{
   const r=Math.max(x,Math.abs(y-10),.68*(x+Math.abs(y-10)))
   if(z<5)return base
   if(r===4||r===8||r>4&&(x===0||y===10||x===Math.abs(y-10)))return eye
   return r<4?mid:z>9?base:ink
  })
  box(-2,2,8,12,11,12,eye);box(-1,1,9,11,13,13,gold)
 }else if(i===2 && !body){
  core(0,6,4,6.3,5.7,4.7,(x,y,z)=>z<2?mid:z>6?base:ink)
  for(let k=0;k<5;k++){
   pair(1.5+k,6.5,4,7,7+k,7+k,base)
   if(k<4)pair(2.5+k,5.5,7,7,7+k,7+k,mid)
  }
  pair(1,5,10,11,4,6,ink);pair(2,5,12,12,4,5,eye)
  pair(3,4,12,12,4,5,black);pair(4,5,12,12,6,6,eye)
  pair(4,7,9,11,2,3,mid);pair(5,7,10,11,3,3,ivory)
  box(-2,2,11,12,2,3,base);box(-1,1,13,13,3,3,gold)
  pair(1,3,10,11,7,8,gold);box(-1,1,10,11,6,7,gold)
 }else if(i===2){
  core(0,7.5,3.5,4.2,7.9,4.2,(x,y,z)=>y===12?gold:z<3?base:z>4&&Math.abs(y-6)+x<4?mid:ink)
  for(let k=0;k<3;k++)pair(3,5,3+3*k,4+3*k,4,5,mid)
  pair(4,5,11,12,3,5,gold);pair(5,6,12,12,4,4,eye)
 }else if(i===3 && !body){
  core(0,5,4,6,5.9,4.6,(x,y,z)=>y>6?ivory:base)
  for(let k=0;k<4;k++)pair(2+k,6,2,5,8+k,8+k,k===3?mid:ink)
  pair(1,5,9,10,4,7,ink);pair(2,5,11,11,5,5,eye)
  pair(3,5,9,11,7,7,ivory);box(-1,1,9,11,4,8,ivory)
  box(-3,3,9,12,2,4,ivory);box(-2,2,12,13,3,4,ink)
  pair(2,3,11,12,0,2,ivory);pair(4,6,5,8,2,4,mid)
  box(-1,1,5,9,8,8,eye)
 }else if(i===3){
  core(0,7.5,3.5,4.6,7.9,4.2,(x,y,z)=>z<2?base:y===12?gold:ink)
  box(-1,1,1,13,6,7,ivory)
  for(let y of [3,6,9]){
   pair(1,4,y,y,5,6,ivory);pair(4,5,y,y+1,3,5,ivory)
  }
  pair(3,6,10,12,3,6,gold);pair(5,6,11,11,4,5,eye)
 }else if(i===4 && !body){
  core(0,7,8,7.4,7.5,7.6,(x,y,z)=>z>12?ink:z<5?base:mid)
  box(-5,5,11,14,3,6,base);box(-4,4,14,15,5,5,ink)
  pair(3,4,14,15,5,7,ivory)
  box(-5,5,12,14,7,13,ink);box(-4,4,15,15,8,12,eye)
  box(-2,2,15,15,7,13,gold);box(-1,1,15,15,8,12,black)
  box(-2,0,15,15,11,12,ivory)
  for(let k=0;k<4;k++)pair(5+k,7+k,5,9,10+k*2,12+k*2,k>1?ivory:gold)
  box(-2,2,4,10,14,16,base);box(-1,1,6,8,17,18,mid)
 }else if(i===4){
  core(0,5,7,6.8,5.9,7.2,(x,y,z)=>z<4?ink:z===4?gold:z>10?base:mid)
  for(let k=0;k<10;k++)box(k-6,k-4,9,10,k+3,k+4,base)
  box(-2,2,10,11,3,5,gold);box(-1,1,11,11,4,4,eye)
  pair(4,7,2,8,9,12,ink);pair(5,7,2,8,12,13,gold)
 }else if(!body){
  core(0,7,8,8.1,6.5,7.2,(x,y,z)=>z<5?ink:z>11?mid:base,4)
  box(-7,7,12,13,6,11,ink);pair(1,6,14,14,8,9,eye)
  pair(3,7,13,14,10,11,ivory);pair(4,7,12,13,4,6,mid)
  for(let x of [-6,-3,0,3,6]){
   let a=18-Math.floor(Math.abs(x)*.7)
   box(x-1.5,x+1.5,5,10,12,a,mid)
   box(x-1,x+1,6,9,a,a+1,ivory)
  }
  box(-1,1,11,14,11,14,eye)
 }else{
  core(0,5,11,7.2,5.7,8.7,(x,y,z)=>z<7?ink:z===7?mid:base)
  for(let k=0;k<5;k++){
   const r=5-Math.abs(k-2)*1.5
   box(-r,r,9,10,9+2*k,10+2*k,ink)
   box(1-r,r-1,10,10,9+2*k,10+2*k,k===2?ivory:eye)
  }
  pair(5,8,2,8,13,17,mid);pair(6,8,3,7,17,19,ivory)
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
