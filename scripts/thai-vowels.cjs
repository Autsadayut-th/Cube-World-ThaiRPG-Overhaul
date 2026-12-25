const fs=require('fs');function parse(f){let b=fs.readFileSync(f),u=i=>b.readUInt16BE(i),l=i=>b.readUInt32BE(i),t={},dirs={};for(let i=12;i<12+16*u(4);i+=16){let k=b.toString('ascii',i,i+4);dirs[k]=i;t[k]=l(i+8)}let c=t.cmap,ids=new Set;for(let j=c+4;j<c+4+8*u(c+2);j+=8){let p=c+l(j+4);if(u(p)==4){let n=u(p+6)/2;for(let i=0;i<n;i++){let e=p+14+i*2,a=e+2*n+2,d=a+2*n,r=d+2*n;if(u(a)<=177&&u(e)>=177)ids.add(((u(r)?u(r+u(r)+2*(177-u(a))):177)+u(d))&65535)}}}let off=i=>u(t.head+50)?l(t.loca+i*4):2*u(t.loca+i*2),g=[...ids][0];return {b,t,dirs,u,l,ids,g,off}};function check(b){let n=0;for(let i=0;i<b.length;i+=4)n=(n+b.readUInt32BE(i))>>>0;return n}
// Game text draws individual glyphs without Thai mark positioning.
// Keep x coordinates, advances and the star unchanged. Rescale only simple outlines.
function patch(f){
let {b,t,dirs,u,l,off}=parse(f);
if(require('crypto').createHash('sha256').update(b).digest('hex')!=='ac2422feb94452dda3af529272623ae0c647d059279c253eff3ed76be7797e17')throw Error('Expected original starred Chakra Petch Bold');
function resize(raw,low,high){
 const s=i=>raw.readInt16BE(i), r=i=>raw.readUInt16BE(i);
 const count=s(0), end=10+2*count, n=r(end-2)+1;
 if(count<=0)throw Error('Expected simple glyph');
 let p=end+2+r(end), flags=[];
 while(flags.length<n){
   let flag=raw[p++], repeat=(flag&8)?raw[p++]:0;
   for(let j=0;j<=repeat;j++)flags.push(flag);
 }
 const result=Buffer.alloc((end+2+5*n+3)&~3);
 raw.copy(result,0,0,end);
 result.writeInt16BE(low,4);result.writeInt16BE(high,8);
 flags.forEach((flag,i)=>result[end+2+i]=flag&1);
 for(let axis=0;axis<2;axis++){
   let v=0,last=0;
   flags.forEach((flag,i)=>{
     const positive=flag&(16<<axis);
     if(flag&(2<<axis))v+=raw[p++]*(positive?1:-1);
     else if(!positive){v+=s(p);p+=2}
     let pos=axis?low+Math.round((v-s(4))*(high-low)/(s(8)-s(4))):v;
     result.writeInt16BE(pos-last,end+2+n+2*(axis*n+i));last=pos;
   });
 }
 return result;
}
let tables={},offset=12+Object.keys(t).length*16;for(let k in t)tables[k]=Buffer.from(b.subarray(t[k],t[k]+l(dirs[k]+12)));
const pieces=[];let size=0;
for(let id=0;id<=u(t.maxp+4);id++){
 if(u(t.head+50))tables.loca.writeUInt32BE(size,id*4);else tables.loca.writeUInt16BE(size/2,id*2);
 if(id===u(t.maxp+4))break;
 let raw=tables.glyf.subarray(off(id),off(id+1));
 if([729,748,750,752,754,756].includes(id))raw=resize(raw,600,id===748||id===729?750:784);
 if([731,734,737,740,742].includes(id))raw=resize(raw,834,id===731?1000:1054);
 if([763,765].includes(id))raw=resize(raw,-302,-48);
 pieces.push(raw);size+=raw.length;
}
tables.glyf=Buffer.concat(pieces);tables.head.writeUInt32BE(0,8);
let hdr=Buffer.from(b.subarray(0,offset)),parts=[hdr],head;for(let k in t){let v=tables[k],buf=Buffer.alloc((v.length+3)&~3);v.copy(buf);let d=dirs[k];hdr.writeUInt32BE(check(buf),d+4);hdr.writeUInt32BE(offset,d+8);hdr.writeUInt32BE(v.length,d+12);if(k==='head')head=offset;offset+=buf.length;parts.push(buf)}
let out=Buffer.concat(parts);out.writeUInt32BE((0xb1b0afba-check(out))>>>0,head+8);if(check(out)!==0xb1b0afba)throw Error('checksum');return out}
fs.writeFileSync(process.argv[3],patch(process.argv[2]));

