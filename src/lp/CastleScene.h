#pragma once
// Original stepped silhouettes rendered directly into the story surface.
static void bellShape(HDC d,int x,int y,int phase){
    int sway=(int)(8*sin(phase*.003));
    box(d,x-4,y-10,8,14,GOLD);
    for(int k=0;k<13;k++){
        int r=12+k/2+(k>8?(k-8)*3:0),cx=x+sway*k/12;
        box(d,cx-r,y+4*k,2*r,4,RGB(135,65,33));
        box(d,cx-r+3,y+4*k,2*r-10,4,k==4||k==11?GOLD:RGB(215,133,50));
        box(d,cx-r+6,y+4*k,4,4,RGB(255,228,126));
    }
    box(d,x+sway-29,y+52,58,5,GOLD);
    box(d,x+sway*2-4,y+57,8,7,RGB(255,180,64));
}
static void castleFrame(HDC d,unsigned scene,unsigned ms){
    static const wchar_t *titles[]={L"เสียงจากหอร้าง",L"ชื่อใต้คราบเขม่า",L"รุ่งเช้าของคนเฝ้าหอ"};
    static const wchar_t *lines[][3]={
        {L"แม่ของนิล  “หอระฆังถล่มไปสิบปีแล้ว ข้ายังจำเสียงมันได้”",
         L"“เมื่อคืนมันเรียกชื่อลูกข้า พอรุ่งเช้า นิลก็หายไป”",
         L"“พวกที่ออกล่าตอนมืดห้อยเศษระฆังไว้ที่คอ ช่วยเก็บมาให้ครบสามชิ้นที”"},
        {L"ช่างตีเหล็ก  “เห็นรอยขีดนี่ไหม ลายมือของนิล ข้าจำได้”",
         L"“เขาสลักไว้ว่า ข้ายังอยู่ในหอ อย่าตีระฆังจนกว่าผู้คุมจะล้ม”",
         L"“ข้าหลอมให้แล้ว จงตามหาบอสที่สวมคำสาป แล้วนำระฆังกลับบ้าน”"},
        {L"แม่ของนิล  “มือข้าสั่นเหลือเกิน เจ้าช่วยตีระฆังแทนข้าที”",
         L"เสียงกังวานข้ามหุบเขา ประตูหอเปิดออกเป็นครั้งแรกในรอบสิบปี",
         L"นิล  “แม่ ข้ากลับมาแล้ว ... แต่ใครเป็นคนตีระฆังใบที่สอง?”"}
    };
    int day=scene==3,page=min(2u,ms/4000u),t=(int)ms;
    SetBkMode(d,TRANSPARENT);
    box(d,0,0,660,300,RGB(9,13,27));
    vGrad(d,0,37,660,185,day?RGB(59,103,151):RGB(17,18,48),
        day?RGB(255,201,115):scene==2?RGB(168,62,34):RGB(125,68,114));
    COLORREF dark=RGB(17,22,41),stone=day?RGB(67,60,78):RGB(39,32,62);
    if(scene!=2){
        int mx=day?153:479,my=day?174-t/150:94;
        for(int j=-12;j<=12;j++){
            int w=(int)sqrt(152-j*j)*3;
            box(d,mx-w,my+j*3,2*w,3,day?RGB(255,237,161):RGB(251,224,204));
        }
        for(int j=0;j<60;j++){
            unsigned a=wgHash2D(j,8,755);
            int x=8+a%641,y=43+(a>>15)%82;
            if(!day && abs(mx-x)>38)box(d,x,y,2,2,((a+t/600)&3)?MUTE:WHITE);
        }
        for(int k=0;k<2;k++)for(int x=0;x<660;x+=4){
            int y=148+26*k+(int)(17*sin((x+t*.002)*.024)+9*cos(.057*x+k));
            box(d,x,y,4,222-y,k?RGB(48,49,74):RGB(84,71,107));
        }
        int cx=315-t/490;
        box(d,cx-142,158,284,53,stone);
        for(int j=-140;j<140;j+=14)box(d,cx+j,151,8,9,stone);
        for(int j=-2;j<=2;j++){
            int x=cx+j*60,y=abs(j)==2?126:abs(j)==1?100:68,r=j?19:31;
            box(d,x-r,y,2*r,209-y,stone);box(d,x-r,y,7,209-y,dark);
            box(d,x-r-4,y,2*r+8,8,dark);
            if(j){
                for(int n=0;n<10;n++)box(d,x-2*n,y-40+4*n,4*n+2,4,dark);
                box(d,x,y-47,2,12,INK);box(d,x+2,y-47,14+(t/350)%5,6,day?GOLD:CORAL);
                for(int a=y+16;a<194;a+=23)box(d,x-3,a,6,11,(a+t/700)%4?GOLD:ALPHA_OR);
            }else{
                for(int a=-3;a<4;a++)box(d,x+9*a,y-4-abs(a)*3,6,16,stone);
                box(d,x-21,83,42,39,dark);
                if(day && page>0)box(d,x-14,91,28,28,GOLD);
                box(d,x-18,161,36,49,dark);box(d,x-12,155,24,9,dark);
                if(day && page>0)box(d,x-13,162,26,48,RGB(255,210,117));
            }
        }
        for(int x=0;x<660;x+=3){
            int y=201+(int)(7*sin(x*.019));
            box(d,x,y,3,222-y,dark);
        }
        for(int j=0;j<28;j++){
            unsigned a=wgHash2D(j,1,22);
            int x=(int)(a%725)-t/180;
            if(abs(x-cx)<154)continue;
            for(int k=0;k<11;k++)box(d,x-k*2,205-(int)(a%24)-55+5*k,4*k+1,6,dark);
            box(d,x-3,181,6,41,dark);
        }
        if(day && page==2){
            int x=cx+t/100-80;
            box(d,x-6,178,12,12,INK);box(d,x-8,190,16,15,RGB(153,52,46));
            box(d,x-5,205,4,7,INK);box(d,x+2,205,4,7,INK);
        }
        if(!day)for(int j=0;j<74;j++){
            int x=(int)((j*127u+ms/17)%654),y=40+(j*47+t/6)%171;
            box(d,x,y,1,6,RGB(142,147,192));
        }
    }else{
        for(int i=0;i<10;i++)for(int x=-34;x<660;x+=68){
            int a=x+34*(i%2);
            if(a<184 || a>420)box(d,a,38+i*18,65,16,RGB(55+i*3,30,39));
        }
        for(int i=0;i<48;i++){
            unsigned h=wgHash2D(i,4,99);
            int y=214-(int)((h+ms/10)%160);
            box(d,220+h%214,y,2,4,i%3?GOLD:CORAL);
        }
        int y=76+(int)(-29*cos(t*.006));
        if(page<2){
            box(d,324,y,126,10,RGB(119,64,32));box(d,292,y-14,60,40,EDGE_DK);
            box(d,292,y-14,60,6,MUTE);box(d,292,y+22,60,6,INK);
            for(int j=0;j<3;j++)box(d,286+j*30,145-j*3,26,13+j*3,j==1?GOLD:ALPHA_OR);
            for(int i=0;i<22;i++){
                float u=fmodf(t*.006f+3.14159f,6.28318f);
                if(u<2.f)box(d,323+(int)(u*(i-11)*6),146-(int)(u*(i%5+4)*10-22*u*u),3,3,GOLD);
            }
        }else bellShape(d,330,88,t);
        box(d,239,158,181,18,EDGE_DK);box(d,239,158,181,4,WHITE);
        box(d,286,176,92,34,dark);box(d,261,203,142,19,INK);
    }
    wchar_t title[100];swprintf(title,100,L"คำสาปปราสาทร้าง    /    %u   %ls",scene,titles[scene-1]);
    SelectObject(d,getFont(FONT_NORMAL));label(d,16,5,504,26,title,GOLD,DT_LEFT);
    label(d,536,5,108,26,L"ข้าม [F6]",MUTE,DT_RIGHT);
    SelectObject(d,getFont(FONT_TITLE));label(d,5,232,650,44,lines[scene-1][page],WHITE,DT_CENTER);
    box(d,0,296,660*t/12000,4,GOLD);
}