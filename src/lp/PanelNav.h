#pragma once
enum { NAV_WIDTH=164, NAV_ROWS=7, NAV_FOOTER=30 };
typedef struct {
    int mode,cmd,icon;
    const wchar_t *name,*hint;
} NavEntry;
static const NavEntry navItems[NAV_ROWS]={
    {PANEL_STATUS,CMD_TAB_STATUS,IC_SWORD,L"ตัวละคร",L"จัดแต้มสเตตัส สกิล และรูน"},
    {PANEL_QUESTS,CMD_TAB_QUESTS,IC_CROWN,L"เควสต์",L"เลื่อนรายการงานด้วยล้อเมาส์ • /track เลือกงาน"},
    {PANEL_FORGE,CMD_TAB_FORGE,IC_SHIELD,L"โรงตีเหล็ก",L"เลือกอุปกรณ์เพื่อดูต้นทุนและโอกาสสำเร็จ"},
    {PANEL_STASH,CMD_TAB_STASH,IC_CHEST,L"คลังกลาง",L"ชี้คลังหรือกระเป๋าแล้วหมุนล้อเพื่อเปลี่ยนหน้า"},
    {PANEL_ADVENTURE,CMD_TAB_ADVENTURE,IC_BOOTS,L"ผจญภัย",L"ทักษะเดินทาง ตะเกียง และสัตว์เลี้ยง"},
    {PANEL_SETTINGS,CMD_TAB_SETTINGS,IC_GEM,L"ตั้งค่า",L"กด Enter เพื่อบันทึกก่อนเปลี่ยนหน้า"},
    {PANEL_JOURNAL,CMD_TAB_JOURNAL,IC_NECK,L"บันทึก",L"/journal • หมุด เควสต์ รอบล่า เซ็ต และสัญญา"}
};
static int panelRailFor(int mode,int width){
    return mode!=PANEL_WORLDS && width>=W+NAV_WIDTH+24?NAV_WIDTH:0;
}
static int panelRail(HWND h,int mode){
    RECT rc;
    return h && GetClientRect(h,&rc)?panelRailFor(mode,rc.right-rc.left):0;
}
static int navHit(int x,int y){
    if(x<8 || x>=148 || y<68)return 0;
    int i=(y-68)/54;
    return i<NAV_ROWS && (y-68)%54<48?navItems[i].cmd:0;
}
static const wchar_t *panelHint(const Panel *p,int mode){
    int c=p->hover;
    if(c==J_SAVE)return L"เก็บพิกัดที่ยืนอยู่ • คลิกซ้ำเมื่อต้องการเขียนทับ";
    if(c==J_SHOW)return L"ชี้ทางบนมินิแมพโดยไม่ย้ายตัวละคร";
    if(c==J_NAME)return L"พิมพ์ชื่อได้ 24 ตัวอักษร • Enter บันทึก • Esc ยกเลิก";
    if(c==J_DELETE)return L"ลบพิกัดและชื่อออกจากช่องที่เลือก";
    if(c==J_CLEAR)return L"ล้างหมุดที่แสดงโดยเก็บข้อมูลในช่องไว้";
    if(c==J_TRACK)return L"ย้ายงานที่เลือกขึ้นอันดับแรกและบันทึกลำดับ";
    if(c==J_HUD)return L"แสดงยอดล่าแทนข้อความหาชาวบ้านบน HUD";
    if(c==J_RESET)return L"เริ่มจับเวลาใหม่โดยไม่ล้างสถิติสะสม";
    if(c==CMD_TAB_FORGE && !p->draft.nearSmith)return L"เข้าใกล้ช่างตีเหล็กเพื่อเปิดโรงตีเหล็ก";
    if(retouch && (c==CMD_TAB_ADVENTURE || c==CMD_TAB_STASH))return L"เปิดใช้ได้ในโหมด ThaiRPG ปกติ";
    if(c==CMD_GUARD)return L"ใช้หินเฉพาะเมื่อป้องกันการลดขั้นหรือแตกร้าว";
    if(c==CMD_TEMPER)return L"คลิกเพื่อยืนยันการตีหรือซ่อมหนึ่งครั้ง";
    if(c==CMD_SPIRIT_FIRE)return L"ฝังวิญญาณอัคคี (Fire): โจมตี/เวท +1.2% ต่อก้อน + เสริมพลังระเบิดสกิล";
    if(c==CMD_SPIRIT_ICE)return L"ฝังวิญญาณเหมันต์ (Ice): เลือด/เกราะ/ต้านทานเพิ่ม + แช่แข็ง/สโลว์ศัตรู";
    if(c==CMD_SPIRIT_WIND)return L"ฝังวิญญาณวายุ (Wind): คริ/เร็วตีเพิ่ม + เร่งความเร็ว Swiftness";
    if(c==CMD_SPIRIT_UNHOLY)return L"ฝังวิญญาณทมิฬ (Unholy): โจมตี/ฟื้นเลือดเพิ่ม + ดูดเลือดเมื่อสังหาร";
    if(c==CMD_SPIRIT_CLEAR)return L"ล้างก้อนวิญญาณธาตุทั้งหมดออกจากอาวุธชิ้นนี้ (ฟรี)";
    if(c==CMD_CFG_SAVE)return L"บันทึกค่าที่เปลี่ยนแล้วปิดหน้าต่าง";
    if(c==CMD_CFG_HUD)return L"เปลี่ยนลำดับปุ่มสกิล • กด Enter เพื่อบันทึก";
    if(c==CMD_CFG_TRACKER)return L"เปิดหรือซ่อนตัวติดตามเควสต์บน HUD";
    if(c==CMD_CFG_OPEN_WORLDS)return L"เปิดหน้าจัดการโลก • บันทึกการตั้งค่าก่อนออก";
    if(c==CMD_CFG_FLOAT_TEXT)return L"แสดงคริซุ่มโจมตี ธาตุ EXP ทอง และบอสคลั่งเหนือเป้าหมาย";
    if(c==CMD_CFG_NATIVE_UI)return L"สลับหน้าตาเมนูระหว่าง Native UI 4.2.2 กับแบบเดิม 4.2.1";
    if(c==CMD_CFG_DIFFICULTY)return L"เปลี่ยนระดับความยาก (ปกติ / ยาก / โหดมาก / นรก) • พิมพ์ /diff ได้ทันที";
    if(c==CMD_BAG_NEXT || c==CMD_BAG_PREV)return L"เลื่อนหน้ากระเป๋าโดยไม่ย้ายไอเทม";
    if(c==CMD_STASH_PAGE_0 || c==CMD_STASH_PAGE_1)return L"เลือกหน้าคลังกลาง • หน้าละ 12 ช่อง";
    if(c==CMD_RECIPE_SCAN)return L"ค้นหาสูตรคราฟต์ในกระเป๋าเพื่อเก็บไว้ใช้ข้ามโลก";
    if(c==CMD_RECIPE_RESTORE)return L"เรียกคืนสูตรที่บันทึกไว้ลงกระเป๋า";
    if(c==CMD_LANTERN_UPGRADE)return L"ใช้ทองเพิ่มระดับและรัศมีแสงตะเกียง";
    if(c==CMD_LANTERN_TOGGLE)return L"เปิดหรือปิดแสงตะเกียง";
    if(c>=CMD_STEP_1 && c<=CMD_STEP_MAX)return L"เลือกจำนวนแต้มที่จัดสรรต่อคลิก";
    if(c>=CMD_RUNE_0 && c<=CMD_RUNE_2)return L"เลือกรูนแล้วดูผลต่อสกิลก่อนยืนยัน";
    if(c>=CMD_FORGE_BASE && c<CMD_FORGE_BASE+FORGE_SLOTS)return L"เลือกช่องเพื่อดูค่าตีบวกและผลของขั้นถัดไป";
    if(c>=CMD_TRAVEL_BUY_BASE && c<CMD_TRAVEL_BUY_BASE+TRAVEL_COUNT)return L"ซื้ออุปกรณ์ใกล้ช่าง • ตรวจราคาก่อนคลิก";
    if(c==CMD_NQ_ACCEPT)return L"รับข้อเสนอจากชาวบ้าน • กด Y";
    if(c==CMD_NQ_DECLINE)return L"พักข้อเสนอไว้ก่อน • กด N";
    if(c==CMD_JOB_PREV || c==CMD_JOB_NEXT)return L"เปลี่ยนหน้ารายการ • ลำดับติดตามยังเหมือนเดิม";
    if(c>=CMD_STASH_DEPOSIT_BASE && c<CMD_STASH_DEPOSIT_BASE+p->bagCount)return L"คลิกเพื่อย้ายอุปกรณ์ชิ้นนี้เข้าคลังกลาง";
    if(c>=CMD_STASH_WITHDRAW_BASE && c<CMD_STASH_WITHDRAW_BASE+12)return L"คลิกช่องที่มีของเพื่อถอนเข้ากระเป๋า";
    if(c>=CMD_PET_SPEC_BASE && c<CMD_PET_SPEC_BASE+3)return L"ชี้เพื่อเทียบโบนัส • คลิกเพื่อเปลี่ยนสาย";
    if(c>=CMD_ADV_UP_BASE && c<CMD_ADV_UP_BASE+ADV_COUNT)return L"คลิกเพื่อใช้ทองอัปหนึ่งขั้น • /adv ดูงบทั้งหมด";
    if(mode==PANEL_STATUS && c>=1 && c<=STAT_COUNT)return L"คลิกซ้ายเพิ่มแต้ม • คลิกขวาลดแต้ม";
    for(int i=0;i<NAV_ROWS;i++)if(c==navItems[i].cmd)return navItems[i].hint;
    for(int i=0;i<NAV_ROWS;i++)if(mode==navItems[i].mode)return navItems[i].hint;
    return L"";
}
static void drawNavigation(HDC d,const Panel *p,int height){
    int nat=uiIsNative();
    box(d,0,0,NAV_WIDTH,height,VOID_BG);
    alphaFrame(d,0,0,156,height,EDGE,CW_GLASS);
    vGrad(d,nat?5:6,nat?5:6,144+(nat?2:0),54,nat?NAT_HDR_TOP:RGB(36,72,103),nat?NAT_HDR_BOT:RGB(16,30,45));
    if(nat)box(d,5,59,146,1,NAT_SUB_DIV);
    SelectObject(d,getFont(FONT_TITLE));
    label(d,12,10,132,24,L"ThaiRPG",GOLD,DT_CENTER);
    SelectObject(d,getFont(FONT_TINY));
    label(d,12,34,132,20,nat?(L"v" THAIRPG_VERSION_W):L"เมนูหลัก",CYAN,DT_CENTER);
    for(int i=0;i<NAV_ROWS;i++){
        const NavEntry *n=navItems+i;
        int y=68+i*54,on=p->mode==n->mode,hot=p->hover==n->cmd,down=(hot && p->pressed==n->cmd);
        int off=!on && ((n->mode==PANEL_FORGE && !p->draft.nearSmith) ||
                       (retouch && (n->mode==PANEL_STASH || n->mode==PANEL_ADVENTURE || n->mode==PANEL_JOURNAL)));
        COLORREF accent=off?MUTE:hot?GOLD:on?MINT:EDGE;
        insetTray(d,8,y,140,48,accent);
        if(nat && !off){
            if(down)vGrad(d,10,y+2,136,44,NAT_BTN_DOWN_T,NAT_BTN_DOWN_B);
            else if(on)vGrad(d,10,y+2,136,44,RGB(26,54,88),RGB(16,34,60));
            else if(hot)vGrad(d,10,y+2,136,44,RGB(48,54,64),RGB(32,36,44));
        }
        if(on)box(d,8,y+3,4,42,MINT);
        alphaTile(d,16,y+8+(down?1:0),32,n->icon,on?RGB(224,140,28):RGB(54,116,184),on?RGB(134,74,12):RGB(24,52,86),hot,off,0,0,NULL,NULL);
        SelectObject(d,getFont(FONT_SMALL));
        label(d,54,y+10+(down?1:0),91,28,n->name,off?(nat?NAT_TEXT_DIS:MUTE):hot?GOLD:on?MINT:WHITE,DT_LEFT);
    }
    SelectObject(d,getFont(FONT_TINY));
    box(d,14,height-78,128,1,uiChromeEdge(EDGE));
    label(d,8,height-68,140,22,L"/help  คู่มือเกม",CYAN,DT_CENTER);
    label(d,8,height-40,140,22,L"Esc  ปิดหน้าต่าง",MUTE,DT_CENTER);
}
