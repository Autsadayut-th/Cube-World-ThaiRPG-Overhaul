const fs=require('fs'),path=require('path')
const [src,out]=process.argv.slice(2)
fs.mkdirSync(out,{recursive:true})
const types=['iron-dagger','iron-sword','iron-greatsword','iron-longsword','iron-axe','wood-bow','wood-staff','wood-wand']
let count=0
for(const type of types)for(let level=1;level<=5;level++)for(const [style,slot] of [2,8,10].entries()){
 const file=type+level+'-random'+slot+'.cub',filePath=path.join(src,file)
 if(!fs.existsSync(filePath))continue
 // Match the slot dimensions. Design every voxel from scratch.
 const header=fs.readFileSync(filePath).subarray(0,12)
 const [w,h,l]=[0,4,8].map(i=>header.readUInt32LE(i))
 if(w*h*l*3+12!==fs.statSync(filePath).size)throw Error(file)
 const b=Buffer.alloc(12+3*w*h*l)
 header.copy(b)
 const dark=[0x223450,0x4a2130,0x33244d][style],edge=[0xc8fafa,0xffdb9a,0xe6dafa][style]
 const gem=[0x16dfcd,0xff572f,0xba75ff][style],gold=0xe9ac51,grip=0x623c37
 const mid=Math.floor(h/2),cx=Math.floor(w/2)
 function put(y,z,c,thick=0){
   if(y<0||y>=h||z<0||z>=l)throw Error([file,y,z])
   for(let x=Math.max(0,cx-thick);x<=Math.min(w-1,cx+thick);x++)
     b.writeUIntBE(c,12+3*(x+w*(y+h*z)),3)
 }
 for(let z=0;z<l;z++){
   if(type==='wood-bow'){
     const a=Math.abs(2*z/(l-1)-1),tip=a>.8
     const y=1+Math.round((h-4)*(1-a*a)*(style===1?.8:1)+(style===2?Math.sin(a*8):0))
     put(1,z,edge)
     for(let j=0;j<=(tip?2:1);j++)put(y+j,z,tip?gold:a<.19?grip:j?dark:gem,a<.19?1:0)
     if(a>.42 && a<.66)put(y+2,z,level>=3?gold:edge)
     continue
   }
   const guard=type==='iron-greatsword'?8:type==='iron-longsword'?7:6
   if(type.startsWith('wood-')){
     const d=l-1-z,r=Math.min(mid-1,3)
     if(d>2*r)put(mid,z,z%7===0?gold:dark,1)
     else{
       let span=style===0?r-Math.abs(d-r):style===1?Math.min(r,2*r-d):Math.round(Math.sqrt(r*r-(d-r)**2))
       for(let j=-span;j<=span;j++){
         if(span && Math.abs(j)===span)put(mid+j,z,gold)
         else if(Math.abs(j)>=Math.min(d,2*r-d) || Math.abs(j)===span-1)put(mid+j,z,dark)
         else if(!j || style===1 && d%2===0)put(mid+j,z,gem,1)
       }
     }
     continue
   }
   if(type==='iron-axe'){
     put(mid,z,z%5===0?gold:grip,1)
     let d=Math.abs(l-7-z)
     for(let j=-7;j<=7;j++){
       const radius=style===0?3+Math.floor(Math.abs(j)/3):style===1?(j<0?1:Math.ceil(j*.75)):5-Math.floor(Math.abs(j)/2)
       if(d<=radius)put(mid+j,z,Math.abs(j)===7?edge:d===radius?gold:j===0?gem:dark,Math.abs(j)<4?1:0)
     }
     continue
   }
   if(z<guard){put(mid,z,!z?gem:z%3?grip:gold,1);continue}
   if(z===guard){
     for(let j=1-mid;j<mid;j++){
       put(mid+j,z,j?gold:gem,1)
       if(Math.abs(j)===mid-1)put(mid+j,z+(style===1?-1:1),gem)
     }
     continue
   }
   const t=(z-guard)/(l-1-guard),d=l-1-z
   const bend=style===1?Math.round(2*t*t):0
   let radius=Math.min(d,mid-1-bend,style===0?1+Number(t<.24):style===1?1:1+Number(t>.54&&t<.87))
   if(type==='iron-greatsword')radius=Math.min(radius+1,d)
   for(let j=-radius;j<=radius;j++)
     put(mid+bend+j,z,Math.abs(j)===radius?edge:!j && (z%5===0||style===2)?gem:dark,!j&&d>1?1:0)
 }
 // Tier markings and progressively deeper fittings.
 if(type==='wood-bow'){
   for(let n=0;n<level;n++)put(h-3,Math.floor(l/2)-2+n,gold,1)
 }else{
   for(let n=0;n<level;n++)put(mid,n+1,n%2?gem:gold,1)
   if(level>=3)for(let j of [-1,1])put(mid+j,1,dark)
   if(level===5)for(let j of [-1,1])put(mid+j,2,gem)
 }
 fs.writeFileSync(path.join(out,file),b)
 count++
}
console.log(count+' models')
