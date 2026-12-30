// Original voxel portraits. No game artwork is read by this generator.
// All coordinates refer to the center of the slot, not to a specific hairstyle.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const out=process.argv[2]
fs.mkdirSync(out,{recursive:true})
const races={
 // complexion, shadow, eye, hair, accent
 human: 'ecac78 b7654a 318aac 673829 fbc362',
 elf: 'ffd5a4 c87f68 20967e edbd63 27bba3',
 dwarf:'d98c55 914336 349bc5 a64824 ffcd5b',
 orc:'8eb761 41643f e87d21 312941 e6b46b',
 goblin:'9fcc60 427351 f6be39 713a58 f6a038',
 frogman:'5ec8a3 20756e f5ab2c 236085 f7da60',
 lizard:'57afa0 1d6368 f8b549 226597 ff8655',
 undead:'d7d3bd 918e8b 43dfef 524667 c58cff'
}
const ink=0x201e30,ivory=0xffefd1
const tone=(c,n)=>[16,8,0].reduce((a,k)=>a*256+Math.max(1,Math.min(255,((c>>k)&255)+n)),0)
const mix=(a,b)=>((a&0xfefefe)+(b&0xfefefe))>>1
const rows=fs.readFileSync(path.join(__dirname,'../mod/models/character-slots.csv'),'utf8').trim().split(/\r?\n/).slice(1)
assert.equal(rows.length,185)
for(const row of rows){
 const [name,W,H,D]=row.split(','),w=+W,h=+H,d=+D
 const [,race,part,sex,num]=/^(\w+)-(head|hair)-([mf])(\d\d)\.cub$/.exec(name)
 const f=sex==='f',i=+num-1,orc=race==='orc',elf=race==='elf',gob=race==='goblin',
       frog=race==='frogman',liz=race==='lizard',dead=race==='undead',dwarf=race==='dwarf'
 const [base,shade,iris,mane,jewel]=races[race].split(' ').map(x=>parseInt(x,16))
 const skin=tone(base,[0,-21,12,-44,-9,5][i%6]+(f?4:0))
 const eye=i===0?iris:mix(iris,[0,0x68b5ff,0x61ec85,0xff8662,0xc58aff,0xffdf67][i%6])
 const hair=tone(mane,[0,15,-12,28,-18,7][i%6]+(f?7:0))
 const b=Buffer.alloc(12+3*w*h*d)
 ;[w,h,d].forEach((n,j)=>b.writeUInt32LE(n,4*j))
 function put(x,y,z,c){
    const X=x+w/2,Y=h-1-(y+Math.floor(h/2)),Z=z+Math.floor(d/2)
    assert(X>=0&&X<w&&Y>=0&&Y<h&&Z>=0&&Z<d,name+' '+[x,y,z])
    b.writeUIntBE(c,12+3*(X+w*(Y+h*Z)),3)
 }
 const R=liz?5:orc||frog?6:5,Y=liz?6:frog?4:5,top=frog?0:2,low=frog?-5:dwarf||orc?-7:-6
 const sides=[-1,1],sx=(s,a)=>s>0?a:-1-a
 if(part==='head'){
    // Cut jaw corners, a shaded temple and a narrow cheek highlight.
    for(let x=-R;x<R;x++)for(let y=-Y;y<Y;y++)for(let z=low;z<=top;z++){
        let a=Math.floor(Math.abs(x+.5)),r=Math.floor(Math.abs(y+.5))
        if(a===R-1&&(r===Y-1||z===low&&(!orc||f)))continue
        let c=tone(skin,z===low?-24:z===top?10:r===Y-1?0:-10)
        if(dead&&z<=low+1)c=shade
        if(dwarf&&!f&&z<=-4)c=tone(mane,a%2*14)
        if((gob||liz||frog)&&z<=low+1)c=mix(skin,ivory)
        put(x,y,z,c)
    }
    for(const s of sides){
        function dot(a,y,z,c){put(sx(s,a),y,z,c)}
        const E=frog?3:2,Z=frog?-1:-2
        if(frog)for(let a=2;a<=4;a++)for(let y=-4;y<=-2;y++)for(let z=1;z<=2;z++)dot(a,y,z,skin)
        if(dead||frog)for(let a=E-1;a<=E+1;a++)for(let z=Z-1;z<=Z+1;z++)dot(a,-Y,z,ink)
        dot(E,-Y,Z,eye);if(i%2===0&&!frog)dot(E-1,-Y,Z,ivory);dot(E,-Y,Z+1,dead?tone(eye,40):ink)
        dot(E+1,-Y,Z,dead?ink:ivory);dot(E+1,-Y,Z+1,f?ink:ivory)
        if(frog||liz||dead)dot(E-1,-Y,Z,eye)
        for(let a=E-1;a<=E+1;a++)dot(a,-Y,Z+2+(i%3===1&&a===E-1?-1:0),orc||dead?shade:tone(mane,-13))
        if(f)dot(E+1,-Y,Z-1,mix(skin,0xff677b))
        if(!dead&&!frog&&!liz&&!orc){
            // Tapered elf ears, swept goblin ears, or small rounded ears.
            const span=elf||gob?4:1
            for(let j=0;j<span;j++)for(let z=-3+j;z<=0;z++)for(let y=-1;y<=1;y++)
                dot(R+j,y,z,y===-1&&z<0?shade:skin)
            if(f||i===2)dot(R,-1,-3,jewel)
        }
        if(orc){
            for(let a=R;a<=8;a++)for(let y=0;y<3;y++)for(let z=-3+a-R;z<=0;z++)dot(a,y,z,skin)
            for(let z=-5;z<=(f?-4:-3);z++)dot(2,-Y-1,z,ivory)
            dot(0,-Y-1,-3,shade)
        }
        if(liz){
            for(let a=0;a<3;a++)for(let y=-8;y< -Y;y++)for(let z=-5;z<=-3;z++)dot(a,y,z,mix(skin,ivory))
            dot(1,-8,-3,shade)
            // There is no numbered female hair bank. Integrate paired side fins
            // in the female face; the crown stays clear for all six crests.
            if(f)for(let y=-3;y<=3;y++)for(let z=0;z<=2+((y+i+3)%3);z++)
                dot(4,y,z,z>=2?jewel:shade)
        }
        if(dead){
            dot(0,-Y,-3,ink)
            for(let a=0;a<=2;a++)dot(a,-Y,-5,a%2?shade:ivory)
        }else{
            let width=frog?4:orc?2:1
            for(let a=0;a<=width;a++)dot(a,liz?-8:-Y,frog?-4:i%3===2?-5:-4,shade)
            if((f||i%2)&&!liz)dot(width,-Y,-3,shade)
        }
        if(gob){dot(0,-Y-1,-2,skin);dot(0,-Y-1,-3,shade)}
        if(dwarf&&!f)for(let z=-7;z<=-4;z++)for(let a=1;a<=3;a++)
            dot(a,-6,z,z===-6&&a===2?jewel:tone(mane,12*a))
        if(i===3||i===5)dot(3,-Y,-3,jewel)
    }
 }else{
    const style=i%5,cap=top+1,front=frog?-1:-Y
    // Raised central spines leave the lizard's temple fins and eyes clear.
    if(liz){
        for(let y=-5;y<6;y++){
            const width=i%2?3:2
            for(let x=-width;x<width;x++){
                let peak=1+((y+5+i)%4)+(i>=4?1:0)
                for(let z=0;z<=Math.max(0,peak-Math.floor(Math.abs(x+.5)));z++)
                    put(x,y,cap+z,z===peak?jewel:tone(hair,z*12))
            }
        }
    }else{
        for(let x=-R;x<R;x++)for(let y=front;y<Y;y++){
            const a=Math.floor(Math.abs(x+.5))
            if(a===R-1&&(y===front||y===Y-1))continue
            let height=1
            if(style===0)height+=x<0&&y<2?1:0
            if(style===1)height+=a<2?2:0
            if(style===2)height+=Math.abs(x+2)<2||x===3?1:0
            if(style===3)height+=y>=1?1:0
            if(style===4)height+=a===3?2:0
            if(orc&&!f&&style===1&&a>=2)height=0
            if(orc&&!f&&style===0)height=a===0?3:a===1?2:0
            if(gob&&style===0)height=1+(x>=0?Math.floor(x/2):0)
            if(dead&&style===0)height=a===2?2:0
            if(frog)height=style===4?(a===0?4:1):(a<=1?2:1)
            if(f&&style===2){
                if(elf)height=y>=0&&a<=2?4:1
                else if(dwarf||orc)height=a<=1?3:1
                else if(dead)height=y>=1?3:0
                else if(gob)height=x<0&&a>=2?3:1
                else if(a>=2&&y>=0)height=3
            }
            for(let k=0;k<=height;k++){
                let c=tone(hair,k*15-9+((x+10+i)%3)*4)
                if(k===0&&y===front&&(f||i>=5))c=jewel
                put(x,y,cap+k,c)
            }
        }
        // Forelocks in front of the forehead, always above the eye line.
        if(!frog)for(let x=-R+1;x<R-1;x++){
            const length=orc&&!f?1:style===0?1+Math.floor((x+R)*3/(2*R)):
                style===1?1+Math.floor(Math.abs(x+.5)/2):
                style===2?1+(x<0?1:0):1+((x+17+i*2+(f?1:0))%4)
            for(let k=0;k<length;k++)put(x,-Y-1,cap-k,tone(hair,12-k*7))
        }
        if(f&&!frog){
            for(const s of sides){
                const len=style===2?(elf||dwarf?10:orc?4:8):4+i%4
                for(let k=0;k<=len;k++)for(let y=-Y-1;y< -Y+1;y++)
                    put(sx(s,R-1),y,cap-k,k===len-1?jewel:tone(hair,-5+3*(k%3)))
            }
        }
        if(f&&style===2&&!frog)for(const s of sides){
           for(let x=0;x<3;x++)put(sx(s,x),-Y-1,cap,x===0?jewel:tone(hair,35))
        }
        const depth=f?4+i%4:1+i%3
        for(let x=-R+1;x<R-1;x++)for(let k=0;k<=depth;k++)
            put(x,Y,cap-k,tone(hair,-10+((x+9)%2)*12))
        if(f||i>=5){
            for(const s of sides){
                let drop=f?4+i%4:2+i%2
                if(style===3&&s<0)drop=2
                for(let k=0;k<=drop;k++)for(let y=front+1;y<=front+2;y++)
                    put(sx(s,R),y,cap-k,k===drop-1?jewel:tone(hair,5-k*3))
            }
        }
        if(frog)for(const s of sides)for(let k=0;k<2+i%3;k++)
            put(sx(s,3),0,cap+k,tone(jewel,10*k))
        if(style===3||i>=8){
            let height=Math.min(Math.ceil(d/2)-1-cap,3+(i%3))
            for(let x=-2;x<2;x++)for(let y=1;y<4;y++)for(let z=1;z<=height;z++)
                put(x,y,cap+z,z===2?jewel:hair)
        }
    }
 }
 fs.writeFileSync(path.join(out,name),b)
}
