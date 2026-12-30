#pragma once
// Shared source for the game and the offscreen D3D11 smoke test.
static const char combatFxSource[]=R"hlsl(
cbuffer Fx:register(b0){float4 col;float4 p;}
struct V{float4 pos:SV_Position;float2 uv:TEXCOORD;};
float band(float d,float width){return saturate(1-abs(d)/width);}
float2 turn(float2 q,float a){
    float s,c;sincos(a,s,c);
    return float2(c*q.x-s*q.y,s*q.x+c*q.y);
}
// col.w = aspect. p.w packs the class and a fractional pulse cycle.
float4 fxPixel(V v):SV_Target{
    float2 q=(v.uv-.5)*float2(col.w,1);
    float2 edge=abs(v.uv*2-1);
    float phase=frac(p.w);
    float rim=saturate((max(edge.x,edge.y)-.80)*5);
    float alpha=rim*rim*p.y*(.35+.09*cos(phase*6.283185));
    if(p.x<=.001)return float4(col.rgb,alpha);
    float d=length(q);
    float radius=.062+.69*p.z*(2-p.z);
    float r=d-radius;
    if(abs(r)>.12 || d<.038)return float4(col.rgb,alpha);
    float2 n=q/max(d,.001);
    float2 a=abs(n);
    float trail=band(r,.042)*.19;
    float core=band(r,.006);
    int style=(int)p.w;
    if(style==1){ // punched, riveted plate
        float facet=max(max(a.x,a.y),.7071*(a.x+a.y));
        float plate=d*facet-radius;
        core=band(plate,.009)+.52*band(plate+.024,.004);
        core+=band(min(min(a.x,a.y),abs(a.x-a.y)),.042)*band(plate,.049);
    }else if(style==2){ // paired arrowheads
        float tip=min(a.x,a.y);
        core=.28*core+band(r+tip*.18,.008)*saturate(1-tip*3);
        core+=.72*band(r+.033+tip*.18,.005)*saturate(1-tip*4);
    }else if(style==3){ // rotating arcane seal
        float2 b=abs(turn(n,p.z*.86));
        float rune=min(min(b.x,b.y),abs(b.x-b.y)*.7071);
        core=.67*core+.52*band(r+.054,.004)+band(abs(r+.027)+rune*.29-.018,.005);
    }else if(style==4){ // opposing crescent slashes
        float cut=abs(dot(n,float2(.8,.6)));
        core=saturate((cut-.38)*2)*(band(r,.006+.012*cut)+.62*band(r+.037*cut,.005));
    }else{ // ascending gold stars
        float spoke=abs(n.x*n.y)*(abs(a.x-a.y));
        core=.66*core+band(spoke,.023)*band(r,.079);
    }
    return float4(lerp(col.rgb,1,saturate(core)*.42),saturate(alpha+(trail+.82*core)*p.x));
}
// A small target-centered viewport. col.x = mask, y = age, z = intensity.
float4 impactPixel(V v):SV_Target{
    uint mask=(uint)col.x;
    float t=col.y;
    float2 q=v.uv*2-1;
    float r=length(q);
    float2 n=q/max(.001,r);
    float a=.17+.68*t*(2-t);
    float3 light=0;
    if(mask&1){ // fire: hot cores and rising embers
        [unroll]for(int i=0;i<7;i++){
            float2 b=turn(float2(0,-1),i*2.39996)*a*(.56+.06*(i%3));
            b.y-=.29*t;
            float2 f=abs(q-b);
            float ember=saturate(1-(f.x+f.y*.57)/(.091-.05*t));
            light+=float3(1,.24,.035)*ember*1.7+float3(1,.68,.18)*ember*ember;
        }
        light+=float3(.94,.21,.02)*band(r-a*.61,.11)*.48;
    }
    if(mask&2){ // ice: six tapered shards
        float2 b=abs(q);
        float axis=min(b.x,abs(.5*b.x-.866025*b.y));
        float shard=saturate(1-(axis+abs(r-a*.93)*.24)/.054);
        light+=float3(.39,.87,1)*(shard*1.75+.36*band(r-a*.76,.024));
    }
    if(mask&4){ // wind: spiral ribbons
        float2 b=turn(n,-t*5+r*3);
        light+=float3(.22,1,.58)*band(b.x,.19)*band(r-a*.7,.31)*1.55;
        light+=float3(.71,1,.78)*band(b.y,.09)*band(r-a*.83,.2);
    }
    if(mask&8){ // shadow: contracting violet diamonds
        float2 b=abs(turn(q,t*.64));
        float d=b.x+b.y;
        light+=float3(.72,.30,1)*(band(d-(.87-.57*t),.058)+.67*band(d-(.65-.53*t),.037));
    }
    if(mask&16){ // crit: gold cross with diagonal sparks
        float2 b=abs(turn(q,-.26));
        float d=min(b.x,b.y)+.095*max(b.x,b.y);
        float star=saturate(1-d/(.099-.04*t))*smoothstep(.04,.21,r);
        float sparks=band(abs(b.x-b.y),.046)*band(r-a*.85,.18);
        light+=float3(1,.63,.12)*(star*2.3+sparks*1.7)+float3(1,.94,.5)*star*star;
    }
    float peak=max(light.r,max(light.g,light.b));
    return float4(saturate(light/max(peak,.01)),saturate(peak)*col.z*(1-smoothstep(.38,1,t))*(1-smoothstep(.89,1,r)));
}
// col = RGB and opacity, p = kind, progress, projected axis/tilt.
float4 motionPixel(V v):SV_Target{
    float2 q=2*v.uv-1;
    float t=p.y;
    float core=0,halo=0;
    if(p.x<33.5){
        float2 b=float2(dot(q,p.zw),dot(q,float2(-p.w,p.z)));
        float along=saturate(.5+.61*b.x);
        float taper=saturate(1.0-pow(abs(b.x)*1.11,6));
        if(p.x<32.5){
            float spark=band(b.x-(1.6*t-.8),.14)*band(b.y,.36);
            core=band(b.y,.055)*taper*.82+spark;
            halo=band(b.y,.34)*taper*(.48+.14*cos(t*6.28318));
        }else{
            core=band(b.y,.027)*along*taper+band(b.x-.78,.16)*band(b.y,.093);
            halo=(band(b.y,.12)+.55*band(abs(b.y)-.067*(1-along),.016))*along*taper;
        }
    }else if(p.x<34.5){
        q.x*=p.z;
        float2 b=turn(q,1.35-2.65*t);
        float r=length(b*float2(1,1.38));
        float blade=saturate(.5+1.45*b.x)*saturate(.76-b.y);
        core=(band(r-.74,.078)+.53*band(r-.61,.019))*blade*1.7;
        halo=band(r-.71,.21)*blade;
        float fade=1-smoothstep(.41,1,t);
        core*=fade;halo*=fade;
    }else{
        q.y/=max(.20,p.z);
        float r=length(q);
        float2 a=abs(q)/max(.001,r);
        float ticks=band(min(min(a.x,a.y),abs(a.x-a.y)),.049)*band(r-.84,.13);
        float closing=band(r-(.83-.68*t),.038);
        core=band(r-.84,.033)+ticks+closing*.84;
        halo=band(r-.82,.12)*.66+step(r,.82)*(.14+.26*t);

        return float4(lerp(col.rgb,float3(1,.88,.34),saturate(core)*(.28+.56*t)),
                      saturate(halo+core)*col.w*(.76+.24*t));
    }
    return float4(lerp(col.rgb,1,saturate(core)*.77),saturate(core+halo)*col.w);
}
)hlsl";
