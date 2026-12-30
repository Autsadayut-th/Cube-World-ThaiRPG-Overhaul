const finishArmor = require('./armor-finish.cjs')
/* Original voxel designs. Only the slot names and bounding dimensions are
   inputs. X across the body, Y depth, Z up. Shoulders share one paired slot. */
const fs=require('node:fs'), path=require('node:path'), assert=require('node:assert/strict')
const out=process.argv[2]
fs.mkdirSync(out,{recursive:true})
const colors={
  // base, lining, accent, gem, five enamel colors
  iron:   '687b91 28384d c6deed 65edff 354a68 78394a 346358 583b69 355a86',
  linen:  '885634 493023 d6a061 a7ff86 506b39 39694f 7d592e 385e61 694432',
  cotton: '31314a 14182a 9894b6 ff5578 883249 623984 295477 35706f 953d21',
  silk:   '543b99 292351 b8a2ff 67fbff 296abc 963d95 377c9a 7156bc 33439a'
}
function tone(rgb,amount){
  return [16,8,0].reduce((v,s)=>v*256+Math.max(1,Math.min(255,((rgb>>s)&255)+amount)),0)
}
const seen=new Set()
for(const line of fs.readFileSync(path.join(__dirname,'armor-slots.csv'),'utf8').trim().split(/\r?\n/).slice(1)){
  const [name,...dims]=line.split(','), [w,h,d]=dims.map(Number)
  const [,kind,part,level,variant]=/^(iron|linen|cotton|silk)-(chest|shoulder|hand|foot)([1-5])(?:-random([1-4]))?\.cub$/.exec(name)
  assert(!seen.has(name));seen.add(name)
  const t=+level,v=Number(variant||0)
  const [base,dark,edge,gem,...dyes]=colors[kind].split(' ').map(c=>parseInt(c,16))
  const dye=dyes[v],trim=[0,dark,tone(edge,-46),edge,0xe3ac58,0xffdb78][t]
  const metal=kind==='iron',mage=kind==='silk',scout=kind==='linen'
  const b=Buffer.alloc(12+3*w*h*d)
  ;[w,h,d].forEach((n,i)=>b.writeUInt32LE(n,4*i))
  for(let z=0;z<d;z++)for(let y=0;y<h;y++)for(let x=0;x<w;x++){
    const X=x-(w-1)/2,a=Math.floor(Math.abs(X)),Y=Math.floor(Math.abs(y-(h-1)/2))
    let c=base
    if(part==='chest'){
      const k=z-(mage?1:0),r=Math.floor(Math.abs(y-3.5))
      if(k<0||k>9||r>3||a>4+(mage&&k<3?1:0))continue
      // Chamfered cuirass, waist and open collar.
      if(a+r>5+(metal&&k>=5?1:0)+(mage&&k<=2?1:0)||k===9&&(a<2||a===4||r>2))continue
      if(t===1 && k===9)continue
      if(metal){
        if(k===5-a||k===8-a)c=dark
        if(k>=6&&a>=3)c=dye
        if(k===7-a&&t>=2)c=trim
      }else if(scout){
        c=k<4?base:dye
        const strap=Math.round((v%2?X:-X)+4)
        if(Math.abs(k-strap)<=1)c=base
        if(k===strap+1&&t>=2)c=trim
        if(a===3&&k<=3)c=dark
      }else if(mage){
        if(a===0||a===3||k===1)c=dye
        if(k===0||k===6+a||t>=3&&a===1&&k<4)c=trim
      }else{
        if(k===7-a||k===7+a-3)c=dye
        if(a>=3||k===5-a)c=dark
        if(t>=2&&k===8-a)c=trim
      }
      if(k===3)c=a===0?trim:dark
      if(k===8&&a<=1)c=dye
      if(t>=3&&Math.abs(k-6)+a<=(t===5?1:0))c=gem
      if(t>=4&&a===3&&k===7)c=trim
      if(t===5&&k===1&&a===2)c=gem
    }else if(part==='shoulder'){
      const k=z-Math.max(0,Math.floor(d/2)-1),u=Math.abs(a-4)
      if(t<=2 && (a>4+t || Y>2))continue
      if(a<2||a>(metal?7:6)||k<0||u+Y>4||Y>3)continue
      const cap=(metal?3:2)+(t>=4?1:0)-Math.floor((u+Y)/2)
      const crest=t>=3&&a===5&&Y<=1&&k<=Math.min(5,cap+t-2)
      if(k>cap&&!crest)continue
      if(v===1&&Y===3||v===2&&u===2&&Y===2||v===3&&a===2&&Y>=1||v===4&&a>=6&&Y>=2)continue
      c=k===0?trim:k===1?dye:base
      if(t>=2&&k===cap&&Y+u>=2)c=trim
      if(crest&&k>=cap)c=mage||t===5?gem:trim
    }else if(part==='hand'){
      const k=Math.min(z,3-z)
      if(t===1 && a+Y>2)continue
      if(a+Y>3||k===0&&a+Y>2)continue
      c=y===1?trim:y<3?dye:base
      if(t>=3&&a===0&&y===3)c=gem
      if(t>=4&&a===1&&y===4)c=trim
      if(t===5&&y===0)c=gem
    }else{
      const j=y-(h-8)/2
      if(t===1 && z===3)continue
      if(j<0||j>7||a===2&&(j===0||j===7)||z===3&&(j<3||a===2))continue
      c=z===0?dark:j<2?base:dye
      if(j===2||z===3)c=trim
      if(t>=3&&a===0&&j===3)c=gem
      if(t>=4&&a===1&&j===1)c=trim
      if(t===5&&j===6&&z>0)c=gem
    }
    const light=Math.round(22*z/(d-1))-12-a
    b.writeUIntBE(tone(c,light),12+3*(x+w*(y+h*z)),3)
  }
  finishArmor(b,part,t,base,v)
  fs.writeFileSync(path.join(out,name),b)
}
assert.equal(seen.size,400)
