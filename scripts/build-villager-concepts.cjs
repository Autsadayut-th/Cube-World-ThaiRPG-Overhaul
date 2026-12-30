/* Standalone design maquettes, not replacement sprite names. */
const fs=require('node:fs'),path=require('node:path')
const out=process.argv[2]
fs.mkdirSync(out,{recursive:true})
const roles=[
 ['innkeeper','เจ้าของโรงเตี๊ยม','924034','fbe2af','633c28','f5b679'],
 ['smith','ช่างตีเหล็ก','34495a','a74b26','322635','bf7748'],
 ['carpenter','ช่างไม้','3e837a','be793d','793e21','ecaa69'],
 ['tailor','ช่างตัดเสื้อ','724393','ef8bb2','372338','cc8658'],
 ['weapons','พ่อค้าอาวุธ','8c303e','d6a458','432e2b','df9059'],
 ['armor','แม่ค้าเกราะ','32528a','a8c7d8','e5ceb0','ae633d'],
 ['herbalist','หมอยา','337052','a3d269','46273d','f7b77d'],
 ['farmer','ชาวไร่','466883','ffbc44','843c29','bd7648']
]
const gold='ffc75a',ink='221f32',leather='69432f',white='fff0cb',steel='9db8cd',wood='af6535',green='62b254'
for(const [i,[role,title,coat,accent,hair,skin]] of roles.entries()){
 const w=34,h=22,d=38,b=Buffer.alloc(12+3*w*h*d)
 ;[w,h,d].forEach((n,j)=>b.writeUInt32LE(n,j*4))
 function box(x,y,z,W,H,D,c){
   x+=16;y+=10
   if(x<0||x+W>w||y<0||y+H>h||z<0||z+D>d)throw Error(role)
   for(let k=z;k<z+D;k++)for(let j=y;j<y+H;j++)for(let a=x;a<x+W;a++)
     b.writeUIntBE(parseInt(c,16),12+3*(a+w*(j+h*k)),3)
 }
 const trim=(z,c)=>box(-5,-4,z,11,9,1,c)
 for(const s of [-1,1]){
   box(3*s-2,-3,1,5,7,6,ink)
   box(3*s-2,-5,0,5,9,3,leather)
   box(3*s-2,-5,0,5,9,1,ink)
   box(3*s-2,-4,3,5,8,1,accent)
   box(s*7-2,-3,11,5,7,6,coat)
   box(s*7-2,-4,10,5,8,2,accent)
   box(s*7-2,-4,7,5,6,3,skin)
 }
 box(-5,-4,5,11,9,13,coat)
 trim(5,accent);trim(9,leather);box(-1,-5,9,3,1,2,gold)
 for(let z=12;z<17;z+=2)box(0,-5,z,1,1,1,gold)
 box(-3,-4,17,7,8,2,skin)
 box(-6,-5,18,13,11,10,skin)
 box(-6,-5,26,13,11,3,hair)
 box(-6,4,19,13,3,9,hair)
 for(const s of [-1,1]){
   box(6*s-1,-3,22,3,8,6,hair)
   box(s*7,-2,20,1,3,2,skin)
   box(s*3,-6,21,1,1,2,ink)
   box(s*3-1,-6,24,3,1,1,hair)
   box(s*4-1,-6,20,2,1,1,'e58161')
 }
 if([0,3,4,7].includes(i)){
   box(-1,-6,18,3,1,1,'913d37')
   for(const x of [-2,2])box(x,-6,19,1,1,1,'913d37')
 }else box(-1,-6,19,3,1,1,'913d37')
 if(i===2||i===5)box(-2,-6,20,5,1,1,skin)
 if(i===1||i===4)for(const x of [-2,2])box(x,-6,23,1,1,1,hair)
 if(i===6)for(const x of [-4,4])box(x,-6,22,1,1,1,ink)
 box(-5,-6,25,3+i%4,1,2,hair)
 if([0,1,2,7].includes(i)){
   box(-4,-5,5,9,1,5,accent);box(-3,-5,10,7,1,6,accent)
   for(const s of [-1,1])box(3*s,-5,15,1,1,3,accent)
   box(-3,-6,6,5,1,2,i===0?wood:leather)
 }
 switch(i){
 case 0: // cream bonnet and foaming tankard
   box(-7,-4,27,15,10,3,white);box(-5,-3,30,11,8,2,white)
   box(-7,-5,27,15,1,1,coat);box(5,-6,26,3,2,3,gold)
   box(6,-9,7,5,5,6,wood);box(6,-9,8,5,5,1,gold);box(6,-9,12,5,5,2,white)
   box(11,-8,8,2,2,4,gold);box(5,-10,12,2,1,1,white);break
 case 1: // goggles, soot beard and forge hammer
   box(-6,-6,17,13,2,3,hair);box(-4,-6,15,9,2,3,hair)
   box(-2,-7,17,5,1,1,accent);box(-7,-6,26,15,2,2,leather)
   for(const x of [-5,1]){box(x,-7,25,5,2,4,gold);box(x+1,-8,26,3,1,2,'427080')}
   box(9,-6,6,2,2,14,wood);box(6,-7,18,9,5,5,'51627a');box(12,-7,18,3,5,5,steel);break
 case 2: // wool cap, pencil and plank
   box(-7,-5,26,15,12,4,coat);box(-7,-6,26,15,12,1,accent);box(-5,-4,30,11,9,1,coat)
   box(7,-4,21,1,1,6,gold);box(7,-4,27,1,1,1,ink)
   box(7,-7,3,5,3,19,wood);box(8,-8,3,3,1,19,'e2aa62')
   for(const z of [5,18])box(9,-9,z,1,1,2,leather)
   box(-2,-6,12,4,1,1,gold);break
 case 3: // high bun, measuring tape and spool
   box(-3,0,29,7,6,4,hair);box(-4,-1,29,9,7,1,gold);box(-5,1,31,11,1,1,accent)
   box(-4,-5,16,9,2,2,accent);box(-4,-6,7,2,1,11,gold)
   for(let z=8;z<18;z+=2)box(-4,-7,z,1,1,1,ink)
   box(6,-9,7,5,5,8,accent)
   for(const z of [7,14])box(5,-9,z,7,5,1,white)
   box(9,-7,15,1,1,5,steel);box(9,-7,20,1,1,1,gold);break
 case 4: // feather cap and sample blade
   box(-7,-5,26,15,11,3,coat);box(-6,-4,29,9,9,2,coat)
   box(-7,-6,26,15,1,1,gold)
   for(let n=0;n<5;n++)box(5+n,-5,27+n,2,2,3,white)
   for(let n=0;n<10;n++)box(n-5,-5,7+n,2,1,2,leather)
   box(10,-5,5,2,2,9,leather);box(7,-6,12,8,3,2,gold)
   box(9,-6,14,4,2,13,steel);box(9,-6,14,1,2,13,white);box(10,-6,27,2,2,2,white);break
 case 5: // silver bob and kite shield
   for(const x of [-7,6])box(x,-4,16,2,7,10,hair)
   box(-6,-6,25,13,1,1,gold);box(-1,-7,24,3,1,3,coat)
   for(const z of [11,14,17])box(-5,-5,z,11,1,1,accent)
   for(let n=0;n<13;n++){
     let r=Math.min(5,n+1)
     box(8-r,-8,4+n,2*r+1,4,1,steel)
     if(n>0&&n<12)box(9-r,-9,4+n,2*r-1,1,1,coat)
   }
   box(8,-10,7,1,1,8,gold);box(5,-10,12,7,1,1,gold);break
 case 6: // leaf hood and elixir
   box(-7,-5,26,15,12,4,coat);box(-5,-3,30,11,9,2,coat)
   for(const x of [-7,6])box(x,-5,17,2,11,10,coat)
   for(let n=0;n<4;n++)box(3+n,-6,26+n,3,1,2,accent)
   box(4,-7,25,3,2,3,'ff8792');box(5,-8,26,1,1,1,gold)
   box(-5,-5,15,11,2,3,accent);box(-2,-6,11,3,1,5,accent)
   box(5,-9,7,7,5,6,'5ce6ce');box(6,-9,13,5,5,1,white);box(7,-8,14,3,3,3,steel)
   box(7,-8,17,3,3,1,wood);box(6,-10,10,1,1,2,white);break
 case 7: // wide straw hat and carrot
   box(-10,-8,26,21,16,1,'ebb651');box(-7,-5,27,15,11,3,gold)
   box(-7,-5,27,15,11,1,coat);box(-5,-4,30,11,9,2,'e6ad50')
   for(let n=0;n<3;n++)box(8-n,-7,5+n*3,1+2*n,3,3,'f97d29')
   box(8,-6,14,2,2,6,green);box(6,-7,14,2,2,4,'438e45');box(10,-6,15,2,2,3,green);break
 }
 fs.writeFileSync(path.join(out,role+'.cub'),b)
}
fs.writeFileSync(path.join(out,'roles.json'),JSON.stringify(roles,null,2))
