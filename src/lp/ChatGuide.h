#pragma once

typedef struct {
    unsigned page;
    const wchar_t *name,*summary,*example;
} GuideTopic;

static const GuideTopic guideTopics[]={
    {0,L"warp",L"วาร์ปในโลกเดียวกัน • /warp save 1 บันทึก • /warp 1 ไป • /warp back กลับ",
     L"/warp home | death | wp | smith | npc | boss | wild | X Y • ใช้ช่อง 1–9 ร่วมกับ /wp"},
    {1,L"map",L"แผนที่ย่อ • F10 เปิด/ปิด • Ctrl+F10 ปรับความโปร่งใส",
     L"/map zoom 2 • /map circle • /map north • /map native สลับแผนที่ย่อเดิม"},
    {1,L"wp",L"ปักหมุด F11 • Ctrl+F11 ล้าง • /wp home ชี้ทางบ้าน • /wp death จุดตาย",
     L"/wp save 1 เก็บจุดที่ยืน • /wp show 1 ชี้ทาง • /wp delete 1 ลบช่อง • ใช้เลข 1–9"},
    {1,L"world",L"เปิดเมนูเลือกโลก • ใช้ /worlds ได้ด้วย",L"ในโหมด Retouch ให้ใช้เมนูเลือกโลกของ Retouch"},
    {1,L"zone",L"ดูโซน เลเวลแนะนำ และระยะจากเขตเกิด",NULL},
    {1,L"travel",L"เปิดหน้าผจญภัย ร้านเดินทาง และทักษะ",L"ชี้ปุ่มอัปเพื่อดูค่าขั้นถัดไปและทองที่เหลือก่อนซื้อ"},
    {2,L"stats",L"ดูเลเวล ทอง อัญมณี และสถิติการล่าสะสม",NULL},
    {2,L"hunt",L"ดูรอบล่า จำนวนมอน และ EXP ต่อนาที",L"/hunt reset สรุปรอบเดิมแล้วเริ่มใหม่ สถิติสะสมยังอยู่"},
    {2,L"quests",L"ดูความคืบหน้าเควสต์และชาวบ้านใกล้ตัว",L"[L] เปิดหน้าเควสต์ • [Y] รับงาน • [N] ไว้ทีหลัง"},
    {2,L"track",L"ดูงาน NPC และเลือกเควสต์ที่ติดตาม",L"/track 2 ย้ายงานที่สองขึ้นอันดับแรก ดูหมายเลขใหม่ด้วย /track"},
    {2,L"ready",L"ดูสถานะสัญญาณคูลดาวน์สกิล",L"/ready on เปิด • /ready off ปิด • กรอบมิ้นต์ขึ้นเมื่อคูลดาวน์หมด"},
    {3,L"stash",L"เปิดคลังกลาง • ปุ่ม < > ฝั่งกระเป๋าใช้เปลี่ยนหน้าฝากของ",NULL},
    {3,L"recipes",L"เปิดหน้าคลังกลางเพื่อจัดการสูตรคราฟต์ถาวร",NULL},
    {3,L"sets",L"ดูโบนัสเซ็ตอุปกรณ์และจำนวนที่ยังขาด",L"ระดับสี 4/6/8 ชิ้น • วัสดุ 2/4 ชิ้น • ตีบวก +5/+8/+10 • [U] โรงตีเหล็ก"},
    {3,L"adv",L"คำนวณทองอัปทักษะผจญภัย",L"/adv 6 5 ดูงบดำน้ำขั้น 5 • กด U นอกระยะช่างเพื่ออัปทักษะ"},
    {3,L"lantern",L"เปิดหน้าผจญภัยเพื่อจัดการตะเกียง",NULL},
    {4,L"pet",L"ดูเลเวลสัตว์เลี้ยงและโบนัสสายใย",L"ชี้ปุ่มพิทักษ์ จู่โจม หรือวายุเพื่อเทียบโบนัสก่อนเปลี่ยนสาย"},
    {4,L"journal",L"เปิดบันทึกการเดินทาง",L"จัดการพิกัด ติดตามงาน ดูรอบล่า ตรวจโบนัสเซ็ต และสัญญาล่า 24 งาน"},
    {4,L"wild",L"ตรวจหาสัตว์ป่าสายพันธุ์พิเศษในระยะ 85 บล็อก",NULL},
    {4,L"mooncat",L"คืนโมเดลแมวเงาจันทร์ให้แมวที่เรียกอยู่",L"เรียกแมวที่ต้องการก่อน รอสักครู่แล้วใช้ /mooncat"},
    {4,L"help",L"ค้นคู่มือด้วยชื่อคำสั่งหรือคำไทย",L"/help หมุด • /help /wp • /help 1 ถึง /help 5"},
    {5,L"spirit",L"ฝังวิญญาณธาตุลงอาวุธ",L"/spirit fire หรือ /spirit ice left"},
    {5,L"awaken",L"ปรับเอฟเฟกต์ปลุกพลัง",L"/awaken on หรือ /awaken off"},
    {5,L"elixir",L"ซื้อน้ำยา 50 ทองใกล้ช่าง",L"/elixir heat | cold | plague | power | mana | spirit"},
    {5,L"shrine",L"ใช้พรจากการปราบบอส",L"/shrine cold • เก็บได้ 3 ครั้งในชีวิตและโลกปัจจุบัน"},
    {5,L"diff",L"ดูความยาก • กด G ค้างเพื่อย่องและซุ่มโจมตี",L"ระดับยากขึ้นไปมีภัยร้อน หนาว และพิษ ใช้ /elixir หรือ /shrine"},
};

static int guideContains(const wchar_t *text,const wchar_t *query){
    size_t n=wcslen(query);
    for(;text && *text;text++)if(!_wcsnicmp(text,query,n))return 1;
    return 0;
}

static void guideSearch(const wchar_t *query){
    while(*query==L' ')query++;
    if(*query==L'/')query++;
    if(!_wcsicmp(query,L"worlds"))query=L"world";
    unsigned page=(*query>=L'1' && *query<=L'5' && !query[1])?*query-L'0':0;
    wchar_t line[198],names[160]={0};
    const GuideTopic *one=NULL;
    unsigned count=0;
    for(size_t i=0;i<sizeof guideTopics/sizeof *guideTopics;i++){
        const GuideTopic *t=&guideTopics[i];
        if(page){
            if(t->page!=page)continue;
            swprintf(line,198,L"/%ls • %ls",t->name,t->summary);
            queueChat(line,.6f,.93f,1.f);
        }else if(*query){
            if(!_wcsicmp(t->name,query)){one=t;count=1;break;}
            if(!guideContains(t->name,query) && !guideContains(t->summary,query) &&
               (!wcscmp(t->name,L"help") || !guideContains(t->example,query)))continue;
            one=t;count++;
            size_t used=wcslen(names);
            if(used+wcslen(t->name)+3<160)swprintf(names+used,160-used,L" /%ls",t->name);
        }
    }
    if(page)queueChat(L"ดูวิธีใช้ด้วย /help ตามด้วยชื่อคำสั่ง เช่น /help wp",1.f,.86f,.42f);
    else if(count==1){
        swprintf(line,198,L"/%ls • %ls",one->name,one->summary);
        queueChat(line,.6f,.93f,1.f);
        if(one->example)queueChat(one->example,1.f,.86f,.42f);
    }else if(count){
        swprintf(line,198,L"[คำสั่งที่พบ]%ls",names);
        queueChat(line,.6f,.93f,1.f);
        queueChat(L"ดูรายละเอียดด้วย /help ตามด้วยชื่อคำสั่ง",1.f,.86f,.42f);
    }else queueChat(L"ไม่พบหัวข้อนี้ • พิมพ์ /help ดูหมวด หรือค้นด้วย /help สัตว์",1.f,.8f,.4f);
}
