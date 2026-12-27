// Original voxel meshes. The slot table contains dimensions only.
const fs=require('fs'), path=require('path'), crypto=require('crypto');
const dir=process.argv[2];
if(!dir) throw Error('node scripts/build-expansion.cjs <output directory>');
const palettes=[
 [0x193145,0x267b99,0x83e9ff,0xf6d277,0x81fff0],
 [0x35192c,0x982d34,0xff7042,0xffc465,0xfff599],
 [0x231e44,0x5942a1,0xc493ff,0xedacd5,0x60faff],
 [0x103a36,0x268458,0x91ea88,0xe8c469,0xeaffac],
 [0x392838,0x955941,0xffcb88,0xffedbc,0xff69a1]
];
const bodies={
 angel:[0,0],anubis:[4,1],archdruid:[3,2],biter:[1,3],crawler:[3,4],
 'dark-cultist':[2,2],'dark-jester':[1,5],djinn:[0,2],'ghost-preacher':[0,5],
 horus:[4,0],iceling:[0,4],insectoid:[3,3],'mana-mech':[0,1],
 monstrosity:[1,4],seeker:[2,0],'skeleton-knight':[4,1],slater:[2,3],wizard:[2,5]
};
const hashes=new Set();
for(const row of fs.readFileSync(path.join(__dirname,'expansion-slots.csv'),'utf8').trim().split(/\r?\n/).slice(1)){
 const [name,...dims]=row.split(','),[w,h,d]=dims.map(Number);
 const body=bodies[name.split('-body')[0]];
 const [family,variant]=body||name.match(/\d+/g).map((v,i)=>i?(+v-1)/2:+v-1);
 const [dark,mid,light,gold,gem]=palettes[family];
 const b=Buffer.alloc(12+w*h*d*3);
 [w,h,d].forEach((n,i)=>b.writeUInt32LE(n,4*i));
 const index=(x,y,z)=>x+w*(y+h*z);
 const put=(x,y,z,c)=>b.writeUIntBE(c,12+3*index(x,y,z),3);
 const cx=Math.floor(w/2),cy=Math.floor(h/2);
 for(let z=0;z<d;z++)for(let y=0;y<h;y++)for(let x=0;x<w;x++){
   let c=0;
   if(body){
     const a=Math.abs(2*x+1-w)/w,t=Math.abs(2*y+1-h)/h,u=z/(d-1);
     const shell=variant===3||variant===4,robe=variant===2||variant===5;
     const radius=shell?1.05-1.35*(u-.5)**2:robe?.98-.28*u:.67+.31*Math.sin(u*2.35);
     const q=a*a+t*t;
     if(q<=radius*radius){
       c=q<.23?dark:mid;
       if(shell)c=(Math.floor(y/3)%2 && u>.45)?light:mid;
       if(robe && (Math.abs(a-.6*(1-u))<.12 || z===1))c=gold;
       if(!shell && !robe && (u>.72 || a>.64))c=light;
       if(z===Math.floor(d*.3)||z===d-2)c=gold;
       if(a<.18)c=u>.38 && u<.81?gem:dark;
       if(Math.abs(a-Math.abs(u-.61)*1.5)<.1 && u>.36)c=gold;
       if(variant===5 && (Math.floor(x/3)+Math.floor(z/3))%2 && a>.32)c=dark;
     }
     if(shell && a<.16 && y%4<2 && u>.62 && t<.73)c=light;
     if(variant===0 && u>.57 && u<.9 && a>.53 && t<.34)c=z%3?gold:light;
     if(c){
       if(name.startsWith('horus-')){
         if(u>.32 && a>.18)c=(z+Math.floor(a*4))%3?0x247cac:0xf6bb45;
         if(a<.18)c=u>.47?0x4bf9ff:0x196595;
       }
       if(name.startsWith('skeleton-knight-')){
         if(u>.35 && a>.16)c=z%2?0xece1bb:0x53637c;
         if(u<.35)c=z===1?0xbdbfd6:0x424464;
       }
       if(name.startsWith('anubis-') && a>.15)c=(z+Math.floor(a*4))%4?0x25354c:gold;
       if(name.startsWith('mana-mech-') && (a>.58 || t>.6)){
         c=(x%4===0 || z%5===0)?dark:mid;
         if(Math.abs(u-.58)+a<.24)c=gem;
       }
     }
   }else{
     const a=Math.abs(x-cx),t=Math.abs(y-cy),r=Math.max(a,t);
     const axe=name.includes('axe'),rod=name.startsWith('wood'),small=name.includes('dagger');
     const guard=small?5:name.includes('great')?11:7;
     if(!a&&!t)c=z===0?gem:z%3?0x925744:gold;
     if(!a && t===1 && z>=2 && z<guard)c=z%3?0x643b35:gold;
     if(z===1 && a+t<=1)c=gold;
     if(rod){
       const v=z-(d-6),size=cy-1;
       if(z>=guard && z<d-8 && a+t<=1)c=(z+variant)%5?mid:gold;
       if(Math.abs(v)<=4 && a<=1 && t<=Math.max(0,size-Math.floor(Math.abs(v)*.6))){
         c=t===size||Math.abs(v)===4?gold:t<=1?gem:mid;
         if(variant===1 && y<cy && t>1)c=0;
       }
       if(!a && t===size && v>=-2 && v<=variant)c=light;
       if(r===1 && z===d-11)c=gold;
     }else if(axe){
       const q=z-d+7,span=Math.floor(3+t*(.25+variant*.06));
       if(z<d-8 && a+t<=1)c=z%5?0x935844:gold;
       if(Math.abs(q)<=span && (y>=cy || variant%2===0 || t<=3) && a<=+(t<4))
         c=t>=cy-1?light:Math.abs(q)===span?gold:t<2&&Math.abs(q)<2?gem:(t+q+variant)%4?mid:dark;
     }else{
       const v=z-guard,len=d-guard;
       let width=Math.min(cy-1,Math.floor((d-z-1)*.64),1+Math.floor((len>23?2:1)*Math.abs(Math.sin((variant+1)*v/len*Math.PI))));
       if(v>=0 && t<=width && a<=+(t===0 && v<len-2))c=t===width?light:t===0?(v%5===variant?gem:gold):mid;
       if(v>=1 && t===0 && a===1)c=v%5===variant?gem:mid;
       if(!a && v>=0 && v<=Math.floor(t*(variant%3)*.45) && t<=cy)c=gold;
       if(r<=1 && Math.abs(v)<=1)c=a?gem:gold;
     }
   }
   if(c)put(x,y,z,c);
 }
 // Keep the main six-connected solid and reject empty or duplicate output.
 const seen=new Set(),groups=[];
 for(let n=0;n<w*h*d;n++){
   if(seen.has(n)||!b.readUIntBE(12+3*n,3))continue;
   const q=[n];seen.add(n);groups.push(q);
   for(const k of q){
     let x=k%w,y=Math.floor(k/w)%h,z=Math.floor(k/(w*h));
     for(const m of [x?k-1:-1,x+1<w?k+1:-1,y?k-w:-1,y+1<h?k+w:-1,z?k-w*h:-1,z+1<d?k+w*h:-1]){
       if(m>=0&&!seen.has(m)&&b.readUIntBE(12+3*m,3)){seen.add(m);q.push(m);}
     }
   }
 }
 groups.sort((a,b)=>b.length-a.length);
 if(!groups.length||groups[0].length<d)throw Error(name);
 for(const g of groups.slice(1))for(const k of g)b.writeUIntBE(0,12+3*k,3);
 const hash=crypto.createHash('sha256').update(b).digest('hex');
 if(hashes.has(hash))throw Error('duplicate '+name);
 hashes.add(hash);
 const dest=path.join(dir,body?'creatures':'weapons');
 fs.mkdirSync(dest,{recursive:true});fs.writeFileSync(path.join(dest,name),b);
}
console.log('Unique meshes:',hashes.size);
