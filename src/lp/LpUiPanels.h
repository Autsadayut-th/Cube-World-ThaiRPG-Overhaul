#pragma once
static void render(HDC d,Panel *p){
    HFONT normal=getFont(FONT_NORMAL),small=getFont(FONT_SMALL),tiny=getFont(FONT_TINY);
    HGDIOBJ old=SelectObject(d,normal);SetBkMode(d,TRANSPARENT);
    wchar_t buf[200], buf2[96], r1[48], r2[48], num[24];
    int hover=p->hover;
    int step=(p->step>0)?p->step:1;
    unsigned sFree=available(&p->draft);
    unsigned kFree=skillBudget(&p->draft)>skillUsed(&p->draft)?skillBudget(&p->draft)-skillUsed(&p->draft):0;
    unsigned cls=p->draft.cls, spec=p->draft.spec, race=p->draft.race;

    box(d,0,0,W,H,VOID_BG);
    alphaFrame(d,0,0,368,H,EDGE,CW_GLASS);

    // Gradient Header Band
    swprintf(buf,200,L"สเตตัส & สกิล • Lv.%u",p->draft.level);
    swprintf(buf2,96,L"%ls (%ls) • %ls",classLabel(cls),specTitle(cls,spec),raceLabel(race));
    swprintf(r1,48,L"สเตตัสเหลือ: %u",sFree);
    swprintf(r2,48,L"สกิลเหลือ: %u",kFree);
    drawPanelHeader(d,368,specIconId(cls,spec),RGB(58,150,236),RGB(22,72,138),buf,buf2,r1,sFree?MINT:MUTE,r2,kFree?CYAN:MUTE);
    drawTopTabs(d,p,PANEL_STATUS);

    // 2 Side-by-Side Specialization Showcase Cards (y=98..170)
    COLORREF spT0=(cls==CLS_WARRIOR)?RGB(222,88,52):(cls==CLS_RANGER)?RGB(64,178,92):(cls==CLS_MAGE)?RGB(226,84,48):RGB(198,52,76);
    COLORREF spB0=(cls==CLS_WARRIOR)?RGB(118,34,18):(cls==CLS_RANGER)?RGB(24,88,44):(cls==CLS_MAGE)?RGB(118,32,16):RGB(98,20,36);
    COLORREF spT1=(cls==CLS_WARRIOR)?RGB(62,148,232):(cls==CLS_RANGER)?RGB(52,188,208):(cls==CLS_MAGE)?RGB(56,162,242):RGB(52,158,234);
    COLORREF spB1=(cls==CLS_WARRIOR)?RGB(24,68,136):(cls==CLS_RANGER)?RGB(20,92,114):(cls==CLS_MAGE)?RGB(22,78,146):RGB(22,76,138);
    for(unsigned si=0;si<2;si++){
        int cx=si?188:12, cy=98, cw=168, ch=72;
        int isOn=(spec==si), isHot=(hover==(si?CMD_SPEC_1:CMD_SPEC_0));
        COLORREF cEdge=isHot?GOLD:isOn?CYAN:EDGE_DK;
        insetTray(d,cx,cy,cw,ch,cEdge);
        if(isOn)vGrad(d,cx+2,cy+2,cw-4,ch-4,RGB(22,44,72),RGB(12,24,40));
        alphaTile(d,cx+7,cy+8,56,specIconId(cls,si),si?spT1:spT0,si?spB1:spB0,isHot,0,isOn,!isOn,NULL,NULL);
        SelectObject(d,small);
        label(d,cx+68,cy+10,cw-74,20,specTitle(cls,si),isOn?CYAN:WHITE,DT_LEFT);
        SelectObject(d,tiny);
        label(d,cx+68,cy+30,cw-74,16,isOn?L"★ กำลังใช้งาน":L"คลิกเพื่อสลับ",isOn?MINT:MUTE,DT_LEFT);
        // Short bonus indicator
        const wchar_t *shortTag=L"2 โบนัสสาย";
        if(cls==CLS_WARRIOR)shortTag=si?L"HP+10 เกราะ+10":L"โจมตี+8 เร็ว+8";
        else if(cls==CLS_RANGER)shortTag=si?L"เร็ว+10 มานา+12":L"โจมตี+8 คริ+5";
        else if(cls==CLS_MAGE)shortTag=si?L"ฟื้น+12 มานา+12":L"เวท+8 คริ+5";
        else if(cls==CLS_ROGUE)shortTag=si?L"เร็ว+10 เกราะ+8":L"คริ+5 ดูดเลือด+4";
        label(d,cx+68,cy+48,cw-74,16,shortTag,isOn?GOLD:MUTE,DT_LEFT);
    }

    // Bulk Step Multiplier Bar + AUTO (y=178..204)
    SelectObject(d,tiny);
    uiBtn(d,p,12,178,46,26,L"x1",  CMD_STEP_1,  step==1,   0,0);
    uiBtn(d,p,62,178,46,26,L"x5",  CMD_STEP_5,  step==5,   0,0);
    uiBtn(d,p,112,178,50,26,L"x10",CMD_STEP_10, step==10,  0,0);
    uiBtn(d,p,166,178,50,26,L"x50",CMD_STEP_50, step==50,  0,0);
    uiBtn(d,p,220,178,56,26,L"MAX",CMD_STEP_MAX,step>=9999,0,0);
    uiBtn(d,p,280,178,76,26,L"AUTO",CMD_AUTO,   0,         1,!(sFree||kFree));

    // Symmetrical 4x2 Stat Tray (y=212..386)
    insetTray(d,12,212,344,174,RGB(48,68,96));
    drawSubHeader(d,14,214,340,20);
    SelectObject(d,tiny);
    label(d,22,215,324,18,L"ค่าสถานะหลัก (คลิกซ้าย + / คลิกขวา - / ลูกกลิ้งเมาส์)",GOLD,DT_LEFT);

    for(int i=0;i<STAT_COUNT;i++){
        swprintf(num,24,L"%u",p->draft.points[i]);
        alphaTile(d,statTileX[i],statTileY[i],58,i,statTop[i],statBot[i],hover==i+1,0,0,0,num,NULL);
        SelectObject(d,tiny);
        label(d,statTileX[i]-8,statTileY[i]+57,74,15,statShort[i],hover==i+1?GOLD:WHITE,DT_CENTER);
    }
    // Row 2 Col 3: Gem Showcase Tile (completes 4x2 symmetry!)
    swprintf(num,24,L"%u/25",p->draft.gems);
    alphaTile(d,281,313,58,IC_GEM,RGB(72,202,246),RGB(24,96,156),hover==CMD_GEM_INFO,0,0,0,num,NULL);
    SelectObject(d,tiny);
    label(d,273,370,74,15,L"อัญมณี",hover==CMD_GEM_INFO?GOLD:CYAN,DT_CENTER);

    // Symmetrical 4x2 Skill Tree & Special Abilities Tray (y=392..566)
    insetTray(d,12,392,344,174,RGB(48,68,96));
    drawSubHeader(d,14,394,340,20);
    SelectObject(d,tiny);
    label(d,22,395,324,18,L"สายสกิลติดตัว (ตัน 100) & ความสามารถพิเศษ",ALPHA_OR,DT_LEFT);

    static const int skIcons[SKILL_COUNT]={IC_CRIT,IC_LEECH,IC_AGILITY,IC_LUCK,IC_CROWN};
    unsigned *k=p->draft.skills;
    for(int i=0;i<SKILL_COUNT;i++){
        int locked=((i==1 && !k[0])||(i==3 && !k[2]));
        int ic=(i==4)?(cls==CLS_WARRIOR?IC_SHIELD:cls==CLS_RANGER?IC_AGILITY:cls==CLS_MAGE?IC_ORB:cls==CLS_ROGUE?IC_SWORD:IC_CROWN):skIcons[i];
        swprintf(num,24,L"%u",k[i]);
        alphaTile(d,skillTileX[i],skillTileY[i],58,ic,skillTop[i],skillBot[i],hover==20+i,locked,0,0,num,NULL);
        SelectObject(d,tiny);
        label(d,skillTileX[i]-10,skillTileY[i]+57,78,15,(i==4)?masteryTitle(cls):skillShort[i],hover==20+i?GOLD:locked?MUTE:WHITE,DT_CENTER);
    }
    // Arrows + center divider
    alphaArrow(d,92,439,k[0]>0);
    alphaArrow(d,92,514,k[2]>0);
    box(d,182,420,2,140,RGB(46,66,94));

    // Row 3 Col 3: Active Ultimate ปลุกพลัง
    alphaTile(d,281,418,58,IC_ULT,RGB(168,74,238),RGB(78,24,132),hover==CMD_ULT_INFO,p->draft.level<ACTIVE_UNLOCK_LEVEL,0,0,modernTag(2),L"ULT");
    SelectObject(d,tiny);
    label(d,273,475,74,15,L"ปลุกพลัง",hover==CMD_ULT_INFO?GOLD:MINT,DT_CENTER);

    // Row 4 Col 2: Pet Scaling Tile
    unsigned petPct=(unsigned)min(200.0,1.5*(p->draft.level>1?p->draft.level-1:0))+p->draft.gems;
    swprintf(num,24,L"+%u%%",petPct);
    alphaTile(d,197,493,58,IC_PAW,RGB(196,136,64),RGB(108,62,24),hover==CMD_PET_INFO,0,0,0,num,NULL);
    SelectObject(d,tiny);
    label(d,189,550,74,15,L"สัตว์เลี้ยง",hover==CMD_PET_INFO?GOLD:WHITE,DT_CENTER);

    // Row 4 Col 3: Playable Race Trait Tile
    alphaTile(d,281,493,58,IC_RACE,RGB(214,132,42),RGB(122,64,16),hover==CMD_RACE_INFO,0,0,0,L"เผ่า",NULL);
    SelectObject(d,tiny);
    label(d,273,550,74,15,raceLabel(race),hover==CMD_RACE_INFO?GOLD:raceColor(race),DT_CENTER);

    // Bottom Actions (y=574..604)
    SelectObject(d,small);
    uiBtn(d,p,12,574,108,30,L"รีเซ็ต", CMD_RESET,  0,0,0);
    uiBtn(d,p,128,574,110,30,L"ยกเลิก",CMD_CANCEL, 0,0,0);
    uiBtn(d,p,246,574,110,30,p->failed?L"บันทึกล้ม!":L"ยืนยัน",CMD_CONFIRM,0,1,0);

    // Floating Right Window: Compact Summary (default) OR Dynamic-Height Tooltip (on tile hover)
    int tx=382, ty=44, tw=382;
    if(hover>=1 && hover<=STAT_COUNT){
        int idx=hover-1;
        unsigned cur=p->draft.points[idx];
        unsigned inc=(step>=9999)?max(1u,sFree):(unsigned)step;
        wchar_t tTitle[80],tDesc[180],tCurH[80],tCur[120],tNxtH[80],tNxt[140],tHint[120];
        static const wchar_t *sDescs[STAT_COUNT]={
            L"เพิ่มพลังชีวิตสูงสุดของตัวละคร ทำให้ยืนชนมอนสเตอร์และบอสคลั่งได้นานขึ้น",
            L"เพิ่มพลังโจมตีกายภาพของอาวุธและสกิลโจมตีทุกชนิด",
            L"เพิ่มพลังเวทมนตร์และประสิทธิภาพการฟื้นฟูของสายเวท",
            L"เพิ่มค่าเกราะกายภาพ ลดความเสียหายจากการโจมตีปกติของศัตรูทุกโซน",
            L"เพิ่มค่าต้านทานเวทมนตร์ ลดความเสียหายจากบอสและมอนสาย Arcane",
            L"เร่งอัตราการฟื้นฟูพลังชีวิตอัตโนมัติต่อเนื่องผ่านระบบตัวเกมโดยตรง",
            L"เพิ่มความเร็วสะสมมานา (MP) ให้ใช้ท่าพิเศษคลิกขวาได้บ่อยขึ้น"
        };
        if(idx<5){
            double curFlat=statFlatBonus(idx,cur);
            double nxtFlat=statFlatBonus(idx,cur+inc);
            swprintf(tTitle,80,L"%ls (+%.1f และ +%u%% ต่อแต้ม)",statNames[idx],statFlatBonus(idx,1),statPerPoint[idx]);
            swprintf(tCur,120,L"โบนัสปัจจุบัน: +%.1f คงที่ • +%u%%",curFlat,cur*statPerPoint[idx]);
            swprintf(tNxt,140,L"เมื่ออัป: +%.1f คงที่ • +%u%%",(double)nxtFlat,(cur+inc)*statPerPoint[idx]);
        }else{
            swprintf(tTitle,80,L"%ls (+%u%% ต่อแต้ม)",statNames[idx],statPerPoint[idx]);
            swprintf(tCur,120,L"โบนัสค่าสถานะเพิ่มขึ้น +%u%%",cur*statPerPoint[idx]);
            swprintf(tNxt,140,L"โบนัสจะเพิ่มเป็น +%u%% (เพิ่มอีก +%u%%)",(cur+inc)*statPerPoint[idx],inc*statPerPoint[idx]);
        }
        wcscpy(tDesc,sDescs[idx]);
        swprintf(tCurH,80,L"ระดับปัจจุบัน • %u แต้ม",cur);
        swprintf(tNxtH,80,L"เมื่อกดอัป (+%u แต้ม)",inc);
        if(step>=9999)wcscpy(tHint,L"คลิกซ้าย ลงหมด (MAX) • คลิกขวา คืนช่องนี้ทั้งหมด");
        else swprintf(tHint,120,L"คลิกซ้าย +%d • คลิกขวา -%d • หมุนลูกกลิ้งเมาส์ได้",step,step);
        drawAlphaTooltip(d,tx,ty+110,tw,idx,statTop[idx],statBot[idx],tTitle,tDesc,tCurH,tCur,tNxtH,tNxt,tHint);
    }else if(hover>=20 && hover<20+SKILL_COUNT){
        int si=hover-20;
        unsigned r=k[si];
        unsigned addAmt=(step>=9999)?max(1u,min(kFree,(unsigned)(SKILL_CAP-r))):min((unsigned)step,(unsigned)(SKILL_CAP-r));
        unsigned nr=min((unsigned)SKILL_CAP,r+max(1u,addAmt));
        unsigned er=effective(r), enr=effective(nr);
        int ic=(si==4)?(cls==CLS_WARRIOR?IC_SHIELD:cls==CLS_RANGER?IC_AGILITY:cls==CLS_MAGE?IC_ORB:cls==CLS_ROGUE?IC_SWORD:IC_CROWN):skIcons[si];
        wchar_t tTitle[96],tDesc[200],tCurH[80],tCur[140],tNxtH[80],tNxt[140],tHint[120];
        swprintf(tCurH,80,L"ระดับปัจจุบัน • ขั้น %u / %u",r,SKILL_CAP);
        swprintf(tNxtH,80,L"ระดับถัดไป • ขั้น %u",nr);
        if(si==0){
            wcscpy(tTitle,L"คริติคอล (CRITICAL)");
            wcscpy(tDesc,L"เพิ่มโอกาสคริ • ขั้น 5/10/20 ฟื้น Stamina เมื่อตีคอมโบ (+2/+4/+6%)");
            swprintf(tCur,140,L"คริ +%.2f%% • คืน Stamina +%.0f%%",er*0.02,critMilestoneStamina(r)*100.0f);
            swprintf(tNxt,140,L"คริ +%.2f%% • คืน Stamina +%.0f%%",enr*0.02,critMilestoneStamina(nr)*100.0f);
            wcscpy(tHint,L"คลิกซ้ายเรียน • เต็ม 100 eff/ขั้น ถึงขั้น 20");
        }else if(si==1){
            wcscpy(tTitle,L"ดูดเลือด (LIFE LEECH)");
            wcscpy(tDesc,L"คอมโบฟื้นเลือด • ขั้น 5/10/20 ขยายเพดานเป็น 8% / 10% / 12% MaxHP");
            swprintf(tCur,140,L"ดูดเลือด +%.2f%% (เพดาน %.0f%% MaxHP)",er*0.02,skillLeechCapFrac(r)*100.0f);
            swprintf(tNxt,140,L"ดูดเลือด +%.2f%% (เพดาน %.0f%% MaxHP)",enr*0.02,skillLeechCapFrac(nr)*100.0f);
            wcscpy(tHint,L"เงื่อนไข: ต้องมีสกิล คริติคอล อย่างน้อย 1 ขั้น");
        }else if(si==2){
            wcscpy(tTitle,L"คล่องตัว (AGILITY)");
            wcscpy(tDesc,L"เพิ่มความเร็วโจมตี เร่งความเร็ววิ่งบนพื้นเป็นจังหวะ และฟื้นความอึด (Stamina) ไวขึ้น");
            swprintf(tCur,140,L"ความเร็วโจมตีและวิ่งพุ่ง +%.2f%%",er*0.04);
            swprintf(tNxt,140,L"ความเร็วโจมตีและวิ่งพุ่ง +%.2f%%",enr*0.04);
            wcscpy(tHint,L"ปลดล็อก โชคลาภ • เต็ม 100 eff/ขั้น ถึงขั้น 20");
        }else if(si==3){
            wcscpy(tTitle,L"โชคลาภ (FORTUNE)");
            wcscpy(tDesc,L"เพิ่มโอกาสได้รับ EXP สองเท่า อัญมณีหายาก และโบนัสทองจากถุงทอง/ขายอุปกรณ์");
            swprintf(tCur,140,L"EXP x2 +%.1f%% • อัญมณี/ทอง +%.1f%%",er*0.03,er*0.01);
            swprintf(tNxt,140,L"EXP x2 +%.1f%% • อัญมณี/ทอง +%.1f%%",enr*0.03,enr*0.01);
            wcscpy(tHint,L"เงื่อนไข: ต้องมีสกิล คล่องตัว อย่างน้อย 1 ขั้น");
        }else{
            swprintf(tTitle,96,L"%ls (สกิลเฉพาะ%ls)",masteryTitle(cls),classLabel(cls));
            swprintf(tDesc,200,L"ทุก 5 ขั้น: ลดคูลดาวน์ปลุกพลัง -4 วิ (ต่ำสุด 25 วิ) • เพิ่มเวลานาน +1 วิ (สูงสุด 12 วิ)");
            if(cls==CLS_WARRIOR){
                swprintf(tCur,140,L"เลือด +%.1f%% • เกราะ/ฟื้น +%.1f%% • ปลุกพลัง %us/%us",er*0.015,er*0.02,activeSkillDurationMs(r)/1000u,activeSkillCooldownMs(r)/1000u);
                swprintf(tNxt,140,L"เลือด +%.1f%% • เกราะ/ฟื้น +%.1f%% • ปลุกพลัง %us/%us",enr*0.015,enr*0.02,activeSkillDurationMs(nr)/1000u,activeSkillCooldownMs(nr)/1000u);
            }else if(cls==CLS_RANGER){
                swprintf(tCur,140,L"เร็ว +%.1f%% • คริ +%.1f%% • ปลุกพลัง %us/%us",er*0.02,er*0.01,activeSkillDurationMs(r)/1000u,activeSkillCooldownMs(r)/1000u);
                swprintf(tNxt,140,L"เร็ว +%.1f%% • คริ +%.1f%% • ปลุกพลัง %us/%us",enr*0.02,enr*0.01,activeSkillDurationMs(nr)/1000u,activeSkillCooldownMs(nr)/1000u);
            }else if(cls==CLS_MAGE){
                swprintf(tCur,140,L"เวท +%.1f%% • มานา +%.1f%% • ปลุกพลัง %us/%us",er*0.015,er*0.03,activeSkillDurationMs(r)/1000u,activeSkillCooldownMs(r)/1000u);
                swprintf(tNxt,140,L"เวท +%.1f%% • มานา +%.1f%% • ปลุกพลัง %us/%us",enr*0.015,enr*0.03,activeSkillDurationMs(nr)/1000u,activeSkillCooldownMs(nr)/1000u);
            }else{
                swprintf(tCur,140,L"โจมตี +%.1f%% • คริ/ดูด +%.1f%% • ปลุกพลัง %us/%us",er*0.015,er*0.01,activeSkillDurationMs(r)/1000u,activeSkillCooldownMs(r)/1000u);
                swprintf(tNxt,140,L"โจมตี +%.1f%% • คริ/ดูด +%.1f%% • ปลุกพลัง %us/%us",enr*0.015,enr*0.01,activeSkillDurationMs(nr)/1000u,activeSkillCooldownMs(nr)/1000u);
            }
            wcscpy(tHint,L"สกิลนี้ปรับผลและลดคูลดาวน์ปลุกพลัง อัตโนมัติตามอาชีพ");
        }
        drawAlphaTooltip(d,tx,ty+220,tw,ic,skillTop[si],skillBot[si],tTitle,tDesc,tCurH,tCur,tNxtH,tNxt,tHint);
    }else if(hover==CMD_SPEC_0 || hover==CMD_SPEC_1){
        unsigned si=(hover==CMD_SPEC_1)?1u:0u;
        wchar_t tTitle[96];
        swprintf(tTitle,96,L"สายอาชีพ: %ls (%ls)",specTitle(cls,si),classLabel(cls));
        drawAlphaTooltip(d,tx,ty+40,tw,specIconId(cls,si),si?spT1:spT0,si?spB1:spB0,
            tTitle,specLongDesc(cls,si),
            (spec==si)?L"สถานะ: กำลังใช้งานสายนี้":L"สถานะ: ยังไม่ได้เลือก (คลิกเพื่อสลับ)",
            specSubDesc(cls,si),
            L"การทำงานร่วมกับปุ่ม AUTO",
            L"กดปุ่ม AUTO เพื่อแจกแต้มคงเหลือทั้งหมดตามสัดส่วนที่เหมาะกับสายอาชีพนี้ทันที",
            L"คลิกซ้ายเพื่อสลับสาย แล้วกดปุ่มยืนยันเพื่อบันทึก");
    }else if(hover==CMD_ULT_INFO){
        wchar_t tTitle[96],tCur[160],tDur[120];
        swprintf(tTitle,96,L"สกิลปลุกพลัง • %ls",activeSpecSkillName(cls,spec));
        if(cls==CLS_WARRIOR)wcscpy(tCur,spec?L"เกราะ +45% • ฮีล 35% + ออร่า Bulwark & ฟื้นฟู":L"เกราะ +45% • โจมตี +25% + ออร่า War Frenzy & Flame Rush");
        else if(cls==CLS_RANGER)wcscpy(tCur,spec?L"เร็ว +35% • คริ +15% + ออร่า Swiftness & Dodge":L"เร็ว +35% • คริ +15% + ออร่า Instant Shoot & Swiftness");
        else if(cls==CLS_MAGE)wcscpy(tCur,spec?L"เวท +35% • ฮีล 30% + ออร่า Mana Shield & ฟื้นฟู":L"เวท +35% • ฟื้นมานา +60% + ออร่า Ancient Power & Instant Fire");
        else wcscpy(tCur,spec?L"โจมตี +30% • คริ +20% + ออร่า Ninjutsu & ร่างแยกเงา":L"โจมตี +30% • คริ +20% + ออร่า Ninjutsu & พรางตัว");
        swprintf(tDur,120,L"แสดงผลนาน %u วินาที • คูลดาวน์ %u วินาที (ปรับตามสกิลชำนาญ)",
                 activeSkillDurationMs(p->draft.skills[4])/1000u,activeSkillCooldownMs(p->draft.skills[4])/1000u);
        drawAlphaTooltip(d,tx,ty+220,tw,IC_ULT,RGB(168,74,238),RGB(78,24,132),
            tTitle,
            L"ท่าไม้ตายปลุกพลังประจำสายอาชีพ แสดงเอฟเฟกต์ออร่า 3 มิติรอบตัวละครขณะทำงาน",
            p->draft.level>=ACTIVE_UNLOCK_LEVEL?L"สถานะ: ปลดล็อกพร้อมใช้งาน":L"สถานะ: ล็อกอยู่ (ปลดล็อกที่ Lv.10)",
            tCur,
            L"ระยะเวลาและคูลดาวน์",
            tDur,
            L"ดูปุ่มสกิลที่แถบข้าง MP • เปลี่ยนลำดับได้ในเมนู O");
    }else if(hover==CMD_GEM_INFO){
        wchar_t tCur[140],tNxt[140];
        swprintf(tCur,140,L"สะสมแล้ว %u / 25 ชิ้น • โจมตี/เวท +%u%% • สัตว์เลี้ยง +%u%%",p->draft.gems,p->draft.gems,p->draft.gems);
        swprintf(tNxt,140,L"หาเพิ่มจากการล่ามอน Elite/Champion/Mythic และเควสล่าบอส (การันตี +1)");
        drawAlphaTooltip(d,tx,ty+160,tw,IC_GEM,RGB(72,202,246),RGB(24,96,156),
            L"อัญมณีสะสม (GEMS)",
            L"อัญมณีหายากที่ช่วยเสริมพลังโจมตี พลังเวท และพลังสัตว์เลี้ยงแบบถาวร (+1% ต่อชิ้น)",
            L"โบนัสปัจจุบัน",tCur,
            L"วิธีหาเพิ่มเติม",tNxt,
            L"อัปสกิล โชคลาภ เพื่อเพิ่มโอกาสดรอปอัญมณีจากศัตรูทุกตัว");
    }else if(hover==CMD_PET_INFO){
        wchar_t tCur[140];
        unsigned lvPet=(unsigned)min(200.0,1.5*(p->draft.level>1?p->draft.level-1:0));
        swprintf(tCur,140,L"รวมโบนัสสัตว์เลี้ยง +%u%% (จากเลเวล +%u%% + อัญมณี +%u%%)",lvPet+p->draft.gems,lvPet,p->draft.gems);
        drawAlphaTooltip(d,tx,ty+240,tw,IC_PAW,RGB(196,136,64),RGB(108,62,24),
            L"พลังสัตว์เลี้ยง (PET SCALING)",
            L"สัตว์เลี้ยงที่เรียกออกมาจะแข็งแกร่งขึ้นตามเลเวลและอัญมณีของคุณโดยอัตโนมัติ",
            L"โบนัสปัจจุบัน",tCur,
            L"สเตตัสที่สัตว์เลี้ยงได้รับ",
            L"เพิ่มทั้ง HP, พลังโจมตี, พลังเวท, เกราะ, ต้านทาน และฟื้นฟูเลือด (+1.5%/เวล สูงสุด +200%)",
            L"มอนสเตอร์ที่สัตว์เลี้ยงช่วยฆ่าในระยะ 90 บล็อกนับ EXP และเควสให้ด้วย");
    }else if(hover==CMD_RACE_INFO){
        wchar_t tTitle[96],tCur[160];
        swprintf(tTitle,96,L"โบนัสประจำเผ่า: %ls",raceLabel(race));
        swprintf(tCur,160,L"%ls%ls",raceDesc(race),(race==RACE_UNDEAD&&p->draft.isNight)?L" [กำลังทำงานช่วงกลางคืน!]":L"");
        drawAlphaTooltip(d,tx,ty+240,tw,IC_RACE,RGB(214,132,42),RGB(122,64,16),
            tTitle,
            L"ความสามารถติดตัวจากเผ่าจริงของตัวละครที่สร้างไว้ มีผลตลอดเวลาโดยไม่ต้องอัปแต้ม",
            L"โบนัสเผ่าปัจจุบัน",tCur,
            L"โบนัสอาชีพติดตัว (ตั้งแต่ Lv.1)",
            classPassiveDesc(cls),
            L"แสดงผลรวมอัตโนมัติในหน้าตัวละครและช่องสรุปค่าพลังรวม");
    }else{
        drawTotalSummary(d,p,tx,ty+20,tw);
        drawSkillRuneCard(d,p,tx,458,tw);
    }

    SelectObject(d,old);
}

#include "WildStory.h"
static void renderQuests(HDC d,Panel *p){
    HFONT normal=getFont(FONT_NORMAL),small=getFont(FONT_SMALL),tiny=getFont(FONT_TINY);
    HGDIOBJ old=SelectObject(d,normal);SetBkMode(d,TRANSPARENT);
    wchar_t buf[200], num[24];
    int hover=p->hover;

    box(d,0,0,QW,QH,VOID_BG);
    alphaFrame(d,0,0,368,QH,EDGE,CW_GLASS);

    if(p->draft.npcOfferPending)swprintf(buf,200,L"ข้อเสนอ: %ls",p->draft.npcOfferTitle);
    else swprintf(buf,200,L"เควส NPC %u • ค่าหัว %u • ทอง %d",p->draft.npcQuestsDone,p->draft.questsDone,p->draft.gold);
    drawPanelHeader(d,368,IC_CROWN,RGB(232,174,42),RGB(128,82,16),L"กระดานเควสจากชาวบ้าน",buf,NULL,0,NULL,0);
    drawTopTabs(d,p,PANEL_QUESTS);

    SelectObject(d,small);
    if(p->draft.npcOfferPending){
        alphaBtn(d,12,98,168,32,L"รับเควส [Y]",hover==CMD_NQ_ACCEPT,1,0,0);
        alphaBtn(d,188,98,168,32,L"ไว้ทีหลัง [N]",hover==CMD_NQ_DECLINE,0,0,0);
    }else{
        label(d,16,104,336,20,p->draft.npcQuestCount?L"งานชาวบ้าน • /track ดูทุกงาน":L"คุยกับชาวบ้านเพื่อรับเควส แล้วกด [Y]",CYAN,DT_LEFT);
    }
    if(!p->draft.npcQuestCount){
        insetTray(d,12,136,344,98,RGB(48,68,96));
        alphaTile(d,26,160,48,IC_CROWN,GOLD,RGB(130,76,27),0,0,0,0,NULL,NULL);
        SelectObject(d,small);
        label(d,88,155,254,24,p->draft.npcOfferPending?L"มีงานใหม่ให้รับ":L"ยังไม่มีเควสจากชาวบ้าน",WHITE,DT_LEFT);
        SelectObject(d,tiny);
        label(d,88,182,254,24,p->draft.npcOfferPending?L"กด Y เพื่อรับ หรือ N เพื่อไว้ทีหลัง":L"ระหว่างเดินทาง ลองล่าค่าหัวด้านล่าง",MUTE,DT_LEFT);
    }
    int paged=p->draft.npcQuestCount>3;
    if(paged){
        alphaBtn(d,316,136,40,36,L"<",hover==CMD_JOB_PREV,0,0,!p->jobPage);
        alphaBtn(d,316,216,40,36,L">",hover==CMD_JOB_NEXT,0,0,p->jobPage);
        label(d,316,176,40,36,p->jobPage?L"2/2":L"1/2",CYAN,DT_CENTER);
    }
    for(unsigned row=0;row<3;row++){
        unsigned i=row+(paged && p->jobPage?3:0);
        if(i>=p->draft.npcQuestCount)break;
        int cy=136+(int)row*40;
        insetTray(d,12,cy,paged?298:344,36,RGB(48,68,96));
        SelectObject(d,small);
        swprintf(buf,200,L"%u. %ls",i+1,p->draft.npcQuestTitle[i]);
        label(d,20,cy+8,paged?282:328,20,buf,GOLD,DT_LEFT|DT_END_ELLIPSIS);
    }

    static const int qIcons[QUEST_COUNT]={IC_SWORD,IC_CRIT,IC_CROWN,IC_AGILITY};
    static const COLORREF qTop[QUEST_COUNT]={RGB(62,168,246),RGB(232,164,38),RGB(224,62,84),RGB(164,86,232)};
    static const COLORREF qBot[QUEST_COUNT]={RGB(24,82,152),RGB(128,74,14),RGB(118,22,38),RGB(82,34,138)};
    int selQ=(hover>=CMD_QROW_BASE && hover<CMD_QROW_BASE+QUEST_COUNT)?(hover-CMD_QROW_BASE):0;

    SelectObject(d,tiny);
    label(d,16,250,336,16,L"ค่าหัวข้างทาง",MUTE,DT_LEFT);
    for(int i=0;i<QUEST_COUNT;i++){
        int cy=268+i*58;
        const QuestSlot *q=&p->draft.quests[i];
        int hot=(selQ==i);
        insetTray(d,12,cy,344,54,hot?GOLD:RGB(48,68,96));
        if(hot)vGrad(d,14,cy+2,340,50,RGB(28,44,68),RGB(14,24,38));
        swprintf(num,24,L"%u%%",q->target?(unsigned)(100ULL*min(q->progress,q->target)/q->target):0);
        alphaTile(d,18,cy+4,44,qIcons[i],qTop[i],qBot[i],hot,0,0,0,num,NULL);

        SelectObject(d,small);
        label(d,70,cy+4,200,18,questTitle(i),hot?GOLD:CYAN,DT_LEFT);
        swprintf(buf,200,L"ระดับ %u",q->tier+1);
        label(d,274,cy+4,74,18,buf,GOLD,DT_RIGHT);

        int bx=70, by=cy+28, bw=276, bh=16;
        box(d,bx,by,bw,bh,INK);
        box(d,bx+1,by+1,bw-2,bh-2,EDGE_SH);
        box(d,bx+2,by+2,bw-4,bh-4,RGB(12,18,28));
        int fill=q->target?(int)((uint64_t)(bw-4)*min(q->progress,q->target)/q->target):0;
        if(fill>0)vGrad(d,bx+2,by+2,fill,bh-4,qTop[i],qBot[i]);
        SelectObject(d,tiny);
        swprintf(buf,200,L"%u / %u",q->progress,q->target);
        label(d,bx,by-1,bw,bh+1,buf,WHITE,DT_CENTER);
    }

    insetTray(d,12,506,344,70,RGB(48,68,96));
    drawSubHeader(d,14,508,340,20);
    unsigned r=p->draft.zoneRing;
    SelectObject(d,tiny);
    swprintf(buf,200,L"โซนปัจจุบัน: %ls R%u (EXP x%.1f • ทอง x%.1f)",
             zoneTitle(r),r,zoneExpPct(r)/100.0,zoneGoldPct(r)/100.0);
    label(d,20,509,328,18,buf,GOLD,DT_LEFT);
    SelectObject(d,small);
    swprintf(buf,200,L"ฆ่า %u  •  Elite %u  •  บอส %u",
             p->draft.stats.kills,p->draft.stats.elites,p->draft.stats.bosses);
    label(d,20,532,328,18,buf,WHITE,DT_LEFT);
    swprintf(buf,200,L"คอมโบสูงสุด %u ฮิต  •  ตีบวก %u ครั้ง",
             p->draft.stats.maxCombo,p->draft.stats.upgrades);
    label(d,20,552,328,18,buf,CYAN,DT_LEFT);

    SelectObject(d,small);
    if(p->draft.castle && p->draft.castle<7){
        unsigned st=p->draft.castle;
        if(st<4)swprintf(buf,200,L"ปราสาทร้าง • ศัตรูยามค่ำคืน %u/3",st-1);
        else swprintf(buf,200,L"%ls",castleGoal(st));
        label(d,16,590,330,22,buf,GOLD,DT_LEFT);
    }else label(d,16,590,330,22,L"ชี้ที่ค่าหัวเพื่อดูเป้าหมายและรางวัล",MUTE,DT_LEFT);
    label(d,16,615,330,22,L"รีเซ็ตจะล้างความคืบหน้าค่าหัว",CORAL,DT_LEFT);
    alphaBtn(d,12,654,168,32,L"รีเซ็ตความคืบหน้า",hover==CMD_QREROLL,0,0,0);
    alphaBtn(d,188,654,168,32,L"ปิด [L]",hover==CMD_QCLOSE,0,1,0);

    // Dynamic Right Tooltip for Selected/Hovered Quest
    const QuestSlot *sq=&p->draft.quests[selQ];
    wchar_t tTitle[96],tDesc[180],tCur[120],tRew[160];
    swprintf(tTitle,96,L"%ls (ระดับ %u)",questTitle(selQ),sq->tier+1);
    if(selQ==0)wcscpy(tDesc,L"กำจัดมอนสเตอร์ทั่วไปในโลกเพื่อสะสมค่าประสบการณ์และทองอย่างต่อเนื่อง");
    else if(selQ==1)wcscpy(tDesc,L"กำจัดมอนสเตอร์ระดับ Elite, Champion หรือ Mythic เพื่อรับรางวัลโบนัสและโอกาสอัญมณี");
    else if(selQ==2)wcscpy(tDesc,L"กำจัดบอสหรือมินิบอสประจำดันเจี้ยน การันตีรับอัญมณีสะสมเพิ่มพลังทันทีเมื่อสำเร็จ");
    else wcscpy(tDesc,L"โจมตีต่อเนื่องจนคอมโบแตะเป้าหมายในรอบเดียว เพื่อรับ EXP และทองเสริม");
    unsigned pct=sq->target?(unsigned)(min(sq->progress,sq->target)*100u/sq->target):0u;
    swprintf(tCur,120,L"ทำไปแล้ว %u / %u (%u%%)",sq->progress,sq->target,pct);
    swprintf(tRew,160,L"ได้รับ +%u EXP และ +%u ทอง%ls",
             questExpReward(selQ,sq->tier,multiplier)*NQ_BOUNTY_EXP_PCT/100u,questGoldReward(selQ,sq->tier),
             selQ==2?L" • การันตีอัญมณี +1":selQ==1?L" • โอกาสรับอัญมณี":L"");
    if(p->draft.npcOfferPending || p->draft.npcQuestCount){
        wchar_t nTitle[96],nDesc[180],nCur[120],nRew[160];
        unsigned nType=p->draft.npcOfferPending?p->draft.npcOfferType:p->draft.npcQuestType[0];
        wcscpy(nTitle,p->draft.npcOfferPending?p->draft.npcOfferTitle:p->draft.npcQuestTitle[0]);
        wcscpy(nDesc,L"รับงานจากชาวบ้าน แล้วไปทำตามหมุดบนแผนที่ [M] เพื่อรับ EXP ก้อนหลัก");
        wcscpy(nCur,p->draft.npcOfferPending?L"รอรับเควส • กด [Y] หรือปุ่มรับเควส":L"รับแล้ว • ไปทำให้สำเร็จตามจุดบนแผนที่");
        swprintf(nRew,160,L"สำเร็จแล้วได้ประมาณ +%u EXP",nqRewardExp(&p->draft,nType));
        if(nType==NQ_CASTLE){
            unsigned st=p->draft.castle;
            wcscpy(nTitle,nqTitleFor(NQ_CASTLE));
            wcscpy(nDesc,st==0?L"หอระฆังพังไปสิบปีแล้ว แต่เมื่อคืนมันเรียกชื่อนิล เด็กหนุ่มหายตัวไปก่อนรุ่งสาง":
                st<=3?L"ชาวบ้านเห็นเศษระฆังห้อยคอศัตรูยามค่ำ เก็บให้ครบสามชิ้นแล้วนำไปให้ช่าง":
                st==4?L"รอยขีดบนเศษระฆังดูคล้ายตัวอักษร ช่างในเมืองอาจอ่านออก":
                st==5?L"ผู้คุมสิงร่างบอสหรือมินิบอสได้ทุกเขต ปราบหนึ่งตัวเพื่อปลดผนึกหอระฆัง":
                L"ระฆังเงียบลงแล้ว รีบกลับไปบอกข่าวกับชาวบ้าน");
            if(st && st<=3)swprintf(nCur,120,L"เศษระฆัง %u / 3  •  กำจัดศัตรูยามค่ำ",st-1);
            else wcscpy(nCur,castleGoal(st));
            swprintf(nRew,160,L"%u EXP และ %u ทอง",nqRewardExp(&p->draft,nType),500u+p->draft.level*4u+p->draft.zoneRing*15u);
        }
        if(villageJob(nType)){
            wcscpy(nTitle,nqTitleFor(nType));
            wcscpy(nDesc,jobLine(nType));
            if(!p->draft.npcOfferPending)swprintf(nCur,120,L"%u / %u  •  %ls",p->draft.jobProgress,jobGoal(nType),p->draft.jobProgress>=jobGoal(nType)?L"พร้อมส่งงาน":L"กำลังทำภารกิจ");
            swprintf(nRew,160,L"%u EXP และ %u ทอง",nqRewardExp(&p->draft,nType),40u+p->draft.level*4u+p->draft.zoneRing*15u);
        }
        if(nType==NQ_WILD){
            wcscpy(nDesc,L"ชาวบ้านอยากรู้ว่าใครเดินทิ้งรอยเท้าไว้เป็นคู่ ช่วยตามหาสัตว์พิเศษทั้งหก");
            wcscpy(nCur,p->draft.npcOfferPending?L"กด Y รับงาน หรือ N ไว้ทีหลัง":L"ดูบันทึกด้านล่าง • ไม่ต้องฆ่าหรือจับ");
            swprintf(nRew,160,L"%u EXP และ %u ทอง",nqRewardExp(&p->draft,NQ_WILD),40u+p->draft.level*4u+p->draft.zoneRing*15u);
        }
        drawAlphaTooltip(d,382,92,382,IC_CROWN,RGB(232,174,42),RGB(128,82,16),nTitle,nDesc,
            L"สถานะเควส NPC",nCur,
            L"รางวัลเมื่อสำเร็จ",nRew,
            nType>=NQ_WILD?L"ทำครบแล้วคุยกับชาวบ้านเพื่อรับรางวัล":L"ฆ่ามอนระหว่างทางได้ EXP น้อยลง • ค่าหัวเป็นงานเสริม");
    }else{
        drawAlphaTooltip(d,382,92,382,qIcons[selQ],qTop[selQ],qBot[selQ],tTitle,tDesc,
            L"ความคืบหน้าปัจจุบัน",tCur,
            L"รางวัลเมื่อสำเร็จ",tRew,
            L"ค่าหัวเป็นงานเสริม • ทางหลักคือรับเควสจากชาวบ้าน");
    }

    wildJournal(d,&p->draft);
    SelectObject(d,old);
}

// Render Town Blacksmith Forge Panel (Polished Voxel Style 764x524)
static int forgeReady(const Panel *p,int protect){
    int i=p->forgeIndex;
    if(i<0 || i>=FORGE_SLOTS || !p->draft.nearSmith)return 0;
    const ForgeItemInfo *f=&p->draft.forge[i];
    if(!f->present || !f->cost || p->draft.gold<(int)f->cost)return 0;
    return !protect || (forgeHand(i) && !f->cracked && f->rank>=3 && p->draft.stones);
}
#include "ForgePreview.h"
static void renderForge(HDC d,Panel *p){
    HGDIOBJ old=SelectObject(d,getFont(FONT_NORMAL));SetBkMode(d,TRANSPARENT);
    wchar_t buf[180],num[16];
    int hover=p->hover,sel=p->forgeIndex;
    const State *s=&p->draft;
    const ForgeItemInfo *f=&s->forge[sel];
    const COLORREF coral=RGB(255,138,130),slate=RGB(43,63,83);
    box(d,0,0,FW,FH,VOID_BG);
    alphaFrame(d,0,0,368,FH,EDGE,CW_GLASS);
    alphaFrame(d,378,0,386,FH,EDGE,CW_GLASS);
    swprintf(buf,180,L"%d ทอง",s->gold);
    wchar_t stones[60];
    swprintf(stones,60,L"หินป้องกัน %u",s->stones);
    drawPanelHeader(d,368,IC_SWORD,GOLD,RGB(139,73,29),L"โรงตีเหล็ก",L"เลือกของ แล้วกดปุ่มด้านขวา",buf,GOLD,stones,CYAN);
    drawTopTabs(d,p,PANEL_FORGE);
    for(int cell=0;cell<FORGE_SLOTS;cell++){
        int i=forgeGrid[cell];
        const ForgeItemInfo *a=&s->forge[i];
        int x=20+cell%3*112,y=104+cell/3*118,hot=hover==CMD_FORGE_BASE+i;
        COLORREF col=a->present?rarityColors[a->rarity]:EDGE_DK;
        stepBox(d,x,y,104,98,4,i==sel?GOLD:hot?CYAN:slate);
        stepBox(d,x+2,y+2,100,94,3,i==sel?RGB(57,46,34):hot?RGB(31,56,78):RGB(18,31,46));
        if(!a->present)wcscpy(num,L"");
        else if(a->cracked)wcscpy(num,L"ร้าว");
        else if(forgeHand(i))swprintf(num,16,L"+%u",a->rank);
        else swprintf(num,16,L"T%d%ls",a->rarity+1,a->isPlus?L"+":L"");
        SelectObject(d,getFont(FONT_TINY));
        if(a->rank==10)stepBox(d,x+19,y+4,66,66,4,GOLD);
        alphaTile(d,x+22,y+7,60,forgeSlotIcons[i],col,lerpRGB(col,INK,7,10),hot,!a->present,0,!a->present,num,NULL);
        SelectObject(d,getFont(FONT_SMALL));
        label(d,x,y+70,104,22,forgeSlotNames[i],i==sel?GOLD:a->present?WHITE:MUTE,DT_CENTER);
    }
    alphaBtn(d,12,476,344,32,L"ปิดหน้าช่าง  [U]",hover==CMD_FCLOSE,0,0,0);
    insetTray(d,12,516,344,68,RGB(48,68,96));
    SelectObject(d,getFont(FONT_TINY));
    swprintf(buf,180,L"วิญญาณธาตุอาวุธรวม: %u ก้อน (ไฟ %u • น้ำแข็ง %u • ลม %u • มืด %u)",
             s->spiritTotal,s->spiritFire,s->spiritIce,s->spiritWind,s->spiritUnholy);
    label(d,20,524,328,20,buf,MINT,DT_LEFT|DT_END_ELLIPSIS);
    LegendView jewel=f->legend;
    if(jewel.token || jewel.blocked){
        const wchar_t *title=jewel.blocked==2?L"ข้อมูลอัญมณีเสียหาย":jewel.blocked?L"ของซ้ำหรืออ่านกระเป๋าไม่ได้":
            jewel.gem?L"อัญมณี 1/1 • ดูผลสุ่มใหม่":L"อัญมณี 0/1 • ดูผลก่อนฝัง";
        alphaBtn(d,18,546,332,34,title,hover==CMD_LEGEND_PREVIEW,0,0,!jewel.token || p->legendPreview);
    }else label(d,20,548,328,26,L"เลือกอาวุธซ้าย/ขวา เพื่อฝังก้อนวิญญาณ 3D • พิมพ์ /spirit ได้ทุกที่",CYAN,DT_LEFT|DT_END_ELLIPSIS);
    int hand=forgeHand(sel),repair=f->cracked,full=f->present && !f->cost;
    COLORREF col=f->present?rarityColors[f->rarity]:MUTE;
    vGrad(d,384,6,374,76,lerpRGB(col,RGB(18,31,46),8,10),RGB(18,31,46));
    box(d,384,6,374,2,col);
    alphaTile(d,396,17,54,forgeSlotIcons[sel],col,lerpRGB(col,INK,7,10),0,!f->present,0,0,NULL,NULL);
    SelectObject(d,getFont(FONT_TITLE));
    label(d,464,18,182,27,forgeSlotNames[sel],WHITE,DT_LEFT);
    SelectObject(d,getFont(FONT_NORMAL));
    label(d,464,45,202,22,f->present?rarityNames[f->rarity]:L"ไม่มีอุปกรณ์",col,DT_LEFT);
    if(!f->present){
        label(d,393,199,354,30,L"ยังไม่ได้สวมใส่อุปกรณ์ในช่องนี้",WHITE,DT_CENTER);
        label(d,393,230,354,30,L"เลือกช่องอื่น หรือสวมอุปกรณ์ก่อนเปิดช่าง",MUTE,DT_CENTER);
        SelectObject(d,old);return;
    }
    unsigned level=hand?f->rank:f->step,limit=hand?10:13;
    swprintf(buf,180,L"%u / %u",level,limit);
    label(d,634,18,110,26,buf,GOLD,DT_RIGHT);
    if(full||repair)label(d,644,44,100,24,repair?L"แตกร้าว":L"ขั้นสูงสุด",repair?coral:MINT,DT_RIGHT);
    if(jewel.token && p->legendPreview==jewel.token){
        unsigned g=jewel.gem,to=jewel.next;
        int enough=s->gold>=(int)jewel.price && s->nearSmith;
        int inactive=sel==5 && s->forge[6].legend.gem;
        SelectObject(d,getFont(FONT_SMALL));
        label(d,396,99,348,26,L"อัญมณีตำนาน • หนึ่งช่อง",GOLD,DT_LEFT);
        swprintf(buf,180,L"พื้นฐาน • ระดับ %d%ls   ธาตุ %u/32",f->rarity+1,f->isPlus?L"+":L"",f->spiritCount);
        label(d,396,137,348,24,buf,WHITE,DT_LEFT);
        swprintf(buf,180,L"ตีบวก +%u • โจมตีและเวท +%.1f%%",f->rank,repair?0.:1.5*f->rank);
        label(d,396,166,348,24,buf,CYAN,DT_LEFT);
        unsigned st=legendGems[to].stat;
        const wchar_t *statNames[]={L"",L"โจมตี",L"เวท",L"เกราะ",L"",L"คริ",L"ความเร็ว"};
        swprintf(buf,180,L"เซ็ตเดิม • %ls +%.1f%%",statNames[st],setBonusStatHundredths(&s->setBonus,st)*.01);
        label(d,396,195,348,24,buf,MUTE,DT_LEFT);
        insetTray(d,394,235,352,108,slate);
        swprintf(buf,180,L"เดิม   %ls +%u%%",legendGems[g].name,legendGems[g].pct);
        label(d,406,249,330,26,buf,WHITE,DT_LEFT);
        swprintf(buf,180,L"ใหม่   %ls +%u%%",legendGems[to].name,legendGems[to].pct);
        label(d,406,292,330,26,buf,MINT,DT_LEFT);
        label(d,396,352,348,26,inactive?L"มือขวามีอัญมณี • มือซ้ายยังไม่ให้ผล":L"โบนัสมีผลทีละชิ้น • มือขวาก่อน",inactive?coral:CYAN,DT_LEFT);
        swprintf(buf,180,L"%ls %u ทอง",g?L"สุ่มแทนเม็ดเดิม":L"ซื้อและฝัง",jewel.price);
        label(d,396,382,348,26,buf,enough?GOLD:coral,DT_LEFT);
        if(!enough)label(d,396,467,348,24,L"ต้องอยู่ใกล้ช่างและมีทองพอ",coral,DT_LEFT);
        alphaBtn(d,394,414,172,42,L"ยืนยัน",hover==CMD_LEGEND_BUY,0,1,!enough);
        alphaBtn(d,574,414,172,42,L"ยกเลิก",hover==CMD_LEGEND_BACK,0,0,0);
        int pairNow=legendPair(s,-1),pairNext=legendPair(s,sel);
        swprintf(buf,180,L"คู่จันทรา • ต้านเวท +%d%% → +%d%%",pairNow*2,pairNext*2);
        label(d,396,497,348,24,buf,pairNext?MINT:pairNow?coral:GOLD,DT_CENTER);
        label(d,396,526,348,22,L"สองมือ +10 • อัญมณีต่างชนิด",MUTE,DT_CENTER);
        label(d,396,552,348,22,L"เคยปราบบอส • ถือหินวิญญาณ 2 ก้อน",MUTE,DT_CENTER);
        SelectObject(d,old);return;
    }
    int n=348/limit;
    for(unsigned j=0;j<limit;j++)
        box(d,396+j*n,92,n-3,7,j<level?(repair?coral:GOLD):slate);
    if(hand){
        double before=repair?0.:level*1.5,after=(level+(!repair && !full))*1.5;
        swprintf(buf,180,L"โจมตีและเวท   +%.1f%%   →   +%.1f%%",before,after);
    }else{
        unsigned t=level+!full;
        swprintf(buf,180,L"%ls%ls   →   %ls%ls",rarityNames[level/2],level%2?L"+":L"",rarityNames[t/2],t%2?L"+":L"");
    }
    label(d,396,110,348,24,buf,WHITE,DT_LEFT);
    SelectObject(d,getFont(FONT_SMALL));
    if(hand && legendPair(s,-1))
        label(d,396,135,348,21,sel==5?L"จันทร์ดับ • คู่จันทรา ต้านเวท +2%":L"จันทร์เพ็ญ • คู่จันทรา ต้านเวท +2%",MINT,DT_LEFT);
    else label(d,396,135,348,21,hand?L"โบนัสของชิ้นนี้ • ถือสองมือใช้ค่าเฉลี่ย":L"เกราะและเครื่องประดับเลื่อนสีได้",MUTE,DT_LEFT);
    insetTray(d,394,166,352,158,slate);
    if(full){
        label(d,402,217,336,24,L"อุปกรณ์ชิ้นนี้ถึงขั้นสูงสุดแล้ว",GOLD,DT_CENTER);
        label(d,402,247,336,24,L"เลือกชิ้นอื่น หรือฝังวิญญาณธาตุด้านล่าง",MUTE,DT_CENTER);
    }else{
    TemperRate r=hand&&!repair?temperRates[level]:(TemperRate){100,0,0,0};
    unsigned rates[]={r.win,100-r.win-r.down-r.crack,r.down,r.crack};
    COLORREF colors[]={MINT,CYAN,GOLD,coral};
    const wchar_t *titles[]={L"สำเร็จ",L"คงขั้นเดิม",L"ลด 1 ขั้น",L"แตกร้าว"};
    int previewGuard=hover==CMD_GUARD && hand && !repair && level>=3 && s->stones;
    if(previewGuard){
        rates[2]+=rates[3];rates[3]=0;
        titles[2]=L"ใช้หิน 1";titles[3]=L"ลด/ร้าว";
    }
    label(d,408,174,314,22,repair?L"ผลการซ่อม":previewGuard?L"โอกาสต่อครั้ง • ใช้หินป้องกัน":L"โอกาสต่อครั้ง • ไม่ใช้หิน",WHITE,DT_LEFT);
    for(int i=0;i<4;i++){
        int y=201+i*29;
        label(d,408,y,82,22,titles[i],rates[i]?WHITE:MUTE,DT_LEFT);
        box(d,498,y+8,171,7,slate);
        box(d,498,y+8,(171*rates[i]+50)/100,7,colors[i]);
        swprintf(buf,180,L"%u%%",rates[i]);
        label(d,675,y,56,22,buf,rates[i]?colors[i]:MUTE,DT_RIGHT);
    }
    SelectObject(d,getFont(FONT_NORMAL));
    swprintf(buf,180,L"%u ทอง",f->cost);
    label(d,396,335,148,24,repair?L"ค่าซ่อม":L"ค่าตีบวก",WHITE,DT_LEFT);
    label(d,539,335,205,24,buf,forgeReady(p,0)?GOLD:coral,DT_RIGHT);
    SelectObject(d,getFont(FONT_SMALL));
    if(!forgeReady(p,0))swprintf(buf,180,L"ขาดอีก %lld ทอง",(long long)f->cost-s->gold);
    else if(r.win<100)swprintf(buf,180,L"ไม่สำเร็จเสียเพียง %u ทอง",forgeFee(f->cost,0));
    else wcscpy(buf,repair?L"คืนโบนัสเดิมโดยไม่ลดขั้น":L"เลื่อนระดับแน่นอน");
    label(d,396,361,348,22,buf,forgeReady(p,0)?MUTE:coral,DT_LEFT);
    box(d,396,392,348,1,slate);
    const wchar_t *hint=repair?L"ซ่อมก่อนตีบวกครั้งถัดไป":!hand?L"อุปกรณ์ชิ้นนี้ไม่ต้องใช้หิน":level<3?L"เริ่มใช้หินได้เมื่อตีจาก +3 ไป +4":!s->stones?L"หินหมด • ล่าบอสเพื่อหาเพิ่ม":L"ใช้ 1 หินเฉพาะเมื่อกันลดขั้นหรือร้าว";
    label(d,396,399,348,26,hint,CYAN,DT_LEFT);
    if(hand && !repair && level<10){
        unsigned stones=previewGuard?s->stones:0;
        swprintf(buf,180,L"ถึง +%u เฉลี่ย %.0f ทอง • หิน %u ก้อน",level+1,
                 forgeNextGold(level,f->rarity,stones),stones);
        label(d,396,428,348,24,buf,GOLD,DT_LEFT);
    }
    SelectObject(d,getFont(FONT_NORMAL));
    alphaBtn(d,394,462,172,44,repair?L"ซ่อมอาวุธ":L"ตีบวก",hover==CMD_TEMPER,0,1,!forgeReady(p,0));
    alphaBtn(d,574,462,172,44,L"ตีด้วยหินป้องกัน",hover==CMD_GUARD,0,0,!forgeReady(p,1));
    }
    // v4.3.0.0 Phase 1: Native 3D Spirit Cubes Elemental Weapon Infusion Tray (y=514..584)
    insetTray(d,394,514,352,70,hand?RGB(52,86,126):slate);
    SelectObject(d,getFont(FONT_TINY));
    if(hand){
        unsigned spN=f->spiritCount<=SPIRIT_MAX_CUBES?f->spiritCount:SPIRIT_MAX_CUBES;
        unsigned spCost=spiritInfuseCost(spN);
        int canInfuse=(spN<SPIRIT_MAX_CUBES && s->gold>=(int)spCost);
        if(spN>=SPIRIT_MAX_CUBES)swprintf(buf,180,L"วิญญาณธาตุบนอาวุธ (%u/32) • เต็มสูงสุดแล้ว",spN);
        else swprintf(buf,180,L"วิญญาณธาตุบนอาวุธ (%u/32) • ฝัง %u ทอง/ก้อน",spN,spCost);
        label(d,402,520,336,20,buf,spN>0?MINT:GOLD,DT_LEFT);
        uiBtn(d,p,394,546,70,30,L"อัคคี", CMD_SPIRIT_FIRE,  0,0,!canInfuse);
        uiBtn(d,p,468,546,70,30,L"เหมันต์",CMD_SPIRIT_ICE,   0,0,!canInfuse);
        uiBtn(d,p,542,546,70,30,L"วายุ",  CMD_SPIRIT_WIND,  0,0,!canInfuse);
        uiBtn(d,p,616,546,70,30,L"ทมิฬ",  CMD_SPIRIT_UNHOLY,0,0,!canInfuse);
        uiBtn(d,p,690,546,56,30,L"ล้าง",  CMD_SPIRIT_CLEAR, 0,0,spN==0);
    }else{
        label(d,402,526,336,20,L"วิญญาณธาตุ 3D (Spirit Cubes) • ใช้ได้กับอาวุธซ้าย/ขวาเท่านั้น",MUTE,DT_CENTER);
        label(d,402,550,336,20,L"เลือกช่องอาวุธด้านซ้ายเพื่อฝังธาตุ อัคคี / เหมันต์ / วายุ / ทมิฬ",CYAN,DT_CENTER);
    }
    SelectObject(d,old);
}

static void drawToggleRow(HDC d,int x,int y,int w,int h,const wchar_t *txt,int on,int hot){
    int nat=uiIsNative();
    COLORREF bd=hot?GOLD:on?MINT:uiChromeEdge(EDGE_DK);
    insetTray(d,x,y,w,h,bd);
    if(on)vGrad(d,x+2,y+2,w-4,h-4,nat?RGB(24,62,108):RGB(20,48,84),nat?RGB(14,38,72):RGB(12,28,54));
    else if(nat && hot)vGrad(d,x+2,y+2,w-4,h-4,RGB(40,70,108),RGB(22,42,70));
    int bx=x+w-22, by=y+(h-14)/2;
    box(d,bx,by,14,14,INK);
    box(d,bx+1,by+1,12,12,on?MINT:uiChromeEdge(EDGE_DK));
    box(d,bx+2,by+2,10,10,on?RGB(38,118,196):RGB(14,20,30));
    if(on){
        box(d,bx+4,by+6,2,4,WHITE);
        box(d,bx+6,by+8,2,2,WHITE);
        box(d,bx+8,by+4,2,4,WHITE);
    }
    SelectObject(d,getFont(FONT_TINY));
    label(d,x+7,y,w-31,h,txt,hot?GOLD:on?WHITE:MUTE,DT_LEFT|DT_END_ELLIPSIS);
}

static void renderSettings(HDC d,Panel *p){
    HFONT normal=getFont(FONT_NORMAL),small=getFont(FONT_SMALL),tiny=getFont(FONT_TINY);
    HGDIOBJ old=SelectObject(d,normal);SetBkMode(d,TRANSPARENT);
    const SettingsDraft *c=&p->cfg;
    int hover=p->hover;
    wchar_t buf[200];

    box(d,0,0,SW,SH,VOID_BG);
    alphaFrame(d,0,0,368,SH,EDGE,CW_GLASS);

    drawPanelHeader(d,368,IC_WARD,RGB(62,168,246),RGB(24,78,152),
        L"ตั้งค่า • v" THAIRPG_VERSION_W L" Native UI",L"กด Enter เพื่อบันทึก • Esc เพื่อยกเลิก",NULL,0,NULL,0);
    drawTopTabs(d,p,PANEL_SETTINGS);

    // Tray 1: Core Systems + EXP Multiplier (y=96..252)
    insetTray(d,12,96,344,156,RGB(48,68,96));
    drawSubHeader(d,14,98,340,20);
    SelectObject(d,tiny);
    label(d,20,99,328,18,L"ระบบหลัก ThaiRPG & อัตราคูณ EXP",GOLD,DT_LEFT);

    drawToggleRow(d,18, 124,162,26,L"ปลดล็อกข้ามโซน",   c->regionUnlock,     hover==CMD_CFG_REGION);
    drawToggleRow(d,188,124,162,26,L"โซนความโหด R0–5+",  c->enableZones,      hover==CMD_CFG_ZONES);
    drawToggleRow(d,18, 154,162,26,L"มอนสเตอร์ฉายา",     c->enableAffixes,    hover==CMD_CFG_AFFIX);
    drawToggleRow(d,188,154,162,26,L"บอสคลั่งเฟส 2",     c->enableBossEnrage, hover==CMD_CFG_ENRAGE);
    wchar_t keysLabel[36]; swprintf(keysLabel,36,L"สลับสกิล  %ls",skillOrders[c->skillOrder%6]);
    alphaBtn(d,18,184,162,26,keysLabel,hover==CMD_CFG_HUD,0,0,0);
    drawToggleRow(d,188,184,162,26,L"แถบเควสบน HUD",     c->showTracker,      hover==CMD_CFG_TRACKER);

    SelectObject(d,tiny);
    label(d,20,218,70,26,L"คูณ EXP:",GOLD,DT_LEFT);
    alphaBtn(d,92, 218,60,26,L"x1",hover==CMD_CFG_EXP1,c->killMult==1,0,0);
    alphaBtn(d,158,218,60,26,L"x2",hover==CMD_CFG_EXP2,c->killMult==2,0,0);
    alphaBtn(d,224,218,60,26,L"x3",hover==CMD_CFG_EXP3,c->killMult==3,0,0);
    alphaBtn(d,290,218,60,26,L"x5",hover==CMD_CFG_EXP5,c->killMult==5,0,0);

    // Tray 2: Monster Chances & Boss Enrage (y=258..406)
    insetTray(d,12,258,344,148,RGB(48,68,96));
    drawSubHeader(d,14,260,340,20);
    SelectObject(d,tiny);
    label(d,20,261,192,18,L"ความโหดมอน & บอส",ALPHA_OR,DT_LEFT);
    {
        wchar_t dLbl[40];
        swprintf(dLbl,40,L"ระดับ: %ls ▸",difficultyShort(c->difficulty));
        uiBtn(d,p,214,259,134,22,dLbl,CMD_CFG_DIFFICULTY,c->difficulty==DIFF_HARD,c->difficulty>=DIFF_NIGHTMARE,0);
    }

    static const wchar_t *mLabels[4]={
        L"โอกาสเกิด Elite (%)",L"โอกาสเกิด Champion (%)",L"โอกาสเกิด Mythic (%)",L"HP บอสเข้าเฟสคลั่ง (%)"
    };
    const unsigned mVals[4]={c->eliteChance,c->champChance,c->mythicChance,c->bossEnrageHpPct};
    static const int mCmds[4][2]={
        {CMD_CFG_ELITE_DEC,CMD_CFG_ELITE_INC},
        {CMD_CFG_CHAMP_DEC,CMD_CFG_CHAMP_INC},
        {CMD_CFG_MYTHIC_DEC,CMD_CFG_MYTHIC_INC},
        {CMD_CFG_ENRAGE_DEC,CMD_CFG_ENRAGE_INC}
    };
    for(int i=0;i<4;i++){
        int ry=286+i*30;
        SelectObject(d,tiny);
        label(d,20,ry,196,24,mLabels[i],WHITE,DT_LEFT);
        alphaBtn(d,220,ry,28,24,L"-",hover==mCmds[i][0],0,0,0);
        insetTray(d,252,ry,62,24,RGB(64,86,118));
        swprintf(buf,200,L"%u%%",mVals[i]);
        label(d,252,ry,62,24,buf,(mVals[i]==0&&i<3)?MUTE:GOLD,DT_CENTER);
        alphaBtn(d,318,ry,28,24,L"+",hover==mCmds[i][1],0,0,0);
    }

    // Tray 3: Mouse 3 / 4 / 5 Custom Key Binds (y=412..566)
    insetTray(d,12,412,344,154,RGB(48,68,96));
    drawSubHeader(d,14,414,340,20);
    SelectObject(d,tiny);
    label(d,20,415,328,18,L"ปุ่มเมาส์เสริม [Controls] (คลิก < > หรือลูกกลิ้ง)",CYAN,DT_LEFT);

    static const wchar_t *mbLbl[3]={L"Mouse 3 (กลาง)",L"Mouse 4 (ข้างล่าง)",L"Mouse 5 (ข้างบน)"};
    const int mbIdx[3]={c->bind3Idx,c->bind4Idx,c->bind5Idx};
    static const int mbCmds[3][2]={
        {CMD_CFG_M3_PREV,CMD_CFG_M3_NEXT},
        {CMD_CFG_M4_PREV,CMD_CFG_M4_NEXT},
        {CMD_CFG_M5_PREV,CMD_CFG_M5_NEXT}
    };
    for(int i=0;i<3;i++){
        int ry=444+i*38;
        int idx=(mbIdx[i]>=0 && mbIdx[i]<BIND_CHOICE_COUNT)?mbIdx[i]:0;
        SelectObject(d,tiny);
        label(d,20,ry,116,28,mbLbl[i],WHITE,DT_LEFT);
        alphaBtn(d,138,ry,26,28,L"<",hover==mbCmds[i][0],0,0,0);
        insetTray(d,168,ry,148,28,hover==mbCmds[i][1]?GOLD:RGB(64,86,118));
        label(d,172,ry,140,28,kBindChoices[idx].label,idx?MINT:MUTE,DT_CENTER);
        alphaBtn(d,320,ry,26,28,L">",hover==mbCmds[i][1],0,0,0);
    }

    // Bottom Actions (y=574..604)
    SelectObject(d,small);
    uiBtn(d,p,12, 574,108,30,L"ค่าเริ่มต้น",  CMD_CFG_RESET,0,0,0);
    uiBtn(d,p,128,574,110,30,L"ยกเลิก",      CMD_CANCEL,   0,0,0);
    uiBtn(d,p,246,574,110,30,p->failed?L"บันทึกล้ม!":L"บันทึกใช้งาน",CMD_CFG_SAVE,0,1,0);

    // Right Floating Window: Read-Only World Info (managed via World Manager /world)
    int rx=382, ry0=28, rw=382, rh=540;
    alphaFrame(d,rx,ry0,rw,rh,c->wg.enableWorldGen?MINT:EDGE,CW_GLASS);
    vGrad(d,rx+6,ry0+6,rw-12,50,RGB(22,38,62),RGB(12,20,34));
    box(d,rx+6,ry0+56,rw-12,2,RGB(52,86,126));
    alphaTile(d,rx+12,ry0+11,40,IC_RACE,RGB(56,146,232),RGB(24,72,138),0,0,c->wg.enableWorldGen,0,NULL,NULL);
    SelectObject(d,getFont(FONT_TITLE));
    label(d,rx+58,ry0+11,rw-72,22,L"ข้อมูลโลกปัจจุบัน (WorldGen)",MINT,DT_LEFT);
    SelectObject(d,tiny);
    label(d,rx+58,ry0+34,rw-72,18,L"แสดงค่าอย่างเดียว • สร้าง/สลับโลกได้ที่ตัวจัดการโลก",CYAN,DT_LEFT);

    // WorldGen Tray A: 2x2 Read-Only Status Badges (y=92..162)
    insetTray(d,rx+14,92,rw-28,70,RGB(48,68,96));
    SelectObject(d,tiny);
    insetTray(d,rx+22, 98, 166,26,c->wg.enableWorldGen?RGB(52,116,184):RGB(44,54,72));
    label(d,rx+28,98,154,26,c->wg.enableWorldGen?L"ปรับแต่งโลก: เปิดใช้งาน":L"ปรับแต่งโลก: ปิด (ปกติ)",c->wg.enableWorldGen?MINT:MUTE,DT_CENTER);
    insetTray(d,rx+194,98, 166,26,c->wg.noOcean?RGB(52,116,184):RGB(44,54,72));
    label(d,rx+200,98,154,26,c->wg.noOcean?L"ปิดมหาสมุทร: เปิด":L"ปิดมหาสมุทร: ปิด",c->wg.noOcean?MINT:MUTE,DT_CENTER);
    insetTray(d,rx+22, 128,166,26,c->wg.autoRandomSeed?RGB(122,102,44):RGB(44,54,72));
    label(d,rx+28,128,154,26,c->wg.autoRandomSeed?L"สุ่ม Seed เปิดเกม: เปิด":L"สุ่ม Seed เปิดเกม: ปิด",c->wg.autoRandomSeed?GOLD:MUTE,DT_CENTER);
    insetTray(d,rx+194,128,166,26,c->wg.unrestrictedSpawn?RGB(52,116,184):RGB(44,54,72));
    label(d,rx+200,128,154,26,c->wg.unrestrictedSpawn?L"จุดเกิด: ทุกไบโอม":L"จุดเกิด: ปกติ",c->wg.unrestrictedSpawn?MINT:MUTE,DT_CENTER);

    // WorldGen Tray B: Read-Only World Parameters (y=168..316)
    insetTray(d,rx+14,168,rw-28,148,RGB(48,68,96));
    SelectObject(d,tiny);
    label(d,rx+22,174,116,26,L"โหมดไบโอม:",GOLD,DT_LEFT);
    insetTray(d,rx+142,174,218,26,RGB(56,74,102));
    label(d,rx+148,174,206,26,wgBiomeModeLabel(c->wg.biomeMode),c->wg.enableWorldGen?CYAN:MUTE,DT_CENTER);

    label(d,rx+22,210,116,26,L"ความสูงภูเขา:",GOLD,DT_LEFT);
    insetTray(d,rx+142,210,218,26,RGB(56,74,102));
    label(d,rx+148,210,206,26,wgTerrainLabel(c->wg.terrainScalePct),c->wg.enableWorldGen?WHITE:MUTE,DT_CENTER);

    label(d,rx+22,246,116,26,L"ฝูงมอนเพิ่ม/โซน:",GOLD,DT_LEFT);
    insetTray(d,rx+142,246,218,26,RGB(56,74,102));
    if(c->wg.extraMobSpawns==0)wcscpy(buf,L"+0 จุด (ปกติ)");
    else swprintf(buf,200,L"+%u จุด/โซนใหม่",c->wg.extraMobSpawns);
    label(d,rx+148,246,206,26,buf,(c->wg.enableWorldGen&&c->wg.extraMobSpawns)?MINT:MUTE,DT_CENTER);

    label(d,rx+22,282,116,26,L"World Seed:",GOLD,DT_LEFT);
    insetTray(d,rx+142,282,218,26,RGB(56,74,102));
    if(c->wg.worldSeed==0)wcscpy(buf,L"เดิม (ตามเกม)");
    else swprintf(buf,200,L"%u",c->wg.worldSeed);
    label(d,rx+148,282,206,26,buf,c->wg.worldSeed?GOLD:MUTE,DT_CENTER);

    // WorldGen Tray C: Live World Info & Mode Description (y=324..560)
    insetTray(d,rx+14,324,rw-28,236,RGB(48,68,96));
    drawSubHeader(d,rx+16,326,rw-32,22);
    SelectObject(d,tiny);
    label(d,rx+24,328,rw-48,18,L"สถานะโลกปัจจุบัน & รายละเอียดโหมดไบโอม",GOLD,DT_LEFT);

    SelectObject(d,small);
    swprintf(buf,200,L"ไบโอมตอนนี้: %ls",biomeNameTh(p->draft.curBiome));
    label(d,rx+24,356,rw-48,22,buf,CYAN,DT_LEFT);
    if(c->wg.worldSeed)
        swprintf(buf,200,L"Seed ใช้งาน: %u (เกมเดิม %d) • R%u",c->wg.worldSeed,p->draft.worldSeed,p->draft.zoneRing);
    else
        swprintf(buf,200,L"World Seed: %d   •   โซน Ring %u",p->draft.worldSeed,p->draft.zoneRing);
    label(d,rx+24,384,rw-48,22,buf,WHITE,DT_LEFT);

    SelectObject(d,tiny);
    swprintf(buf,200,L"Hook ไบโอม: %ls • ภูเขา: %ls • จุดเกิด: %ls",
             (g_biomeHookReady && wgNeedBiomeHook(&c->wg))?L"พร้อม":L"ปกติ",
             (g_terrainHookReady && wgNeedTerrainHook(&c->wg))?L"พร้อม":L"ปกติ",
             (c->wg.enableWorldGen&&c->wg.unrestrictedSpawn)?L"ทุกไบโอม":L"ปกติ");
    label(d,rx+24,412,rw-48,18,buf,MINT,DT_LEFT);

    box(d,rx+24,436,rw-48,1,RGB(46,66,94));
    const wchar_t *modeDesc=L"ใช้ไบโอมเดิมของ Cube World (หากสุ่ม Seed หรือปิดมหาสมุทร โซนใหม่จะเปลี่ยนแผนที่ไบโอมตาม Seed ที่เลือก)";
    if(c->wg.biomeMode==WG_BIOME_RING_RPG)
        modeDesc=L"โหมด RPG Progression: Ring 0 ทุ่งหญ้า/ป่าเขียว → Ring 1 ป่าดิบ/สะวันนา → Ring 2 ทะเลทราย/ภูเขา → Ring 3 ป่ามืด/หิมะ → Ring 4–5+ แดนคนตาย/แดนเพลิง!";
    else if(c->wg.biomeMode==WG_BIOME_LUSH)
        modeDesc=L"โหมดป่าเขียวแฟนตาซี: เน้นทุ่งหญ้า เนินเขา ป่าเขียว ป่าดงดิบ และป่าหิมะ เหมาะกับการผจญภัยสบายตา";
    else if(c->wg.biomeMode==WG_BIOME_DARK)
        modeDesc=L"โหมดแดนมืดและภูเขาไฟ: เปลี่ยนโซนใหม่เป็นป่ามืด แดนคนตาย แดนเพลิง และภูเขาสูง ท้าทายสุดขีด";
    else if(c->wg.biomeMode==WG_BIOME_FROZEN)
        modeDesc=L"โหมดดินแดนหิมะและภูเขาสูง: ปกคลุมด้วยป่าหิมะ แดนหิมะ และยอดเขาสูงตระหง่านทั่วภูมิภาคใหม่";
    labelWrap(d,rx+24,442,rw-48,52,modeDesc,WHITE);
    label(d,rx+24,498,rw-48,18,L"Shift แตะพุ่ง / ค้างวิ่ง • Ctrl กลิ้ง • G เดิน • V คราฟต์",MUTE,DT_LEFT);

    SelectObject(d,small);
    uiBtn(d,p,rx+24,520,rw-48,34,L"เลือก / สลับ / สร้างโลกใหม่ (หรือพิมพ์ /world)",CMD_CFG_OPEN_WORLDS,0,1,retouch);

    // Native UI Overhaul / 4.2.1 Fallback Toggle Bar (aligned with bottom actions y=574..604)
    drawToggleRow(d,rx,574,186,30,L"หน้าตา Native UI",c->nativeUi,hover==CMD_CFG_NATIVE_UI);
    drawToggleRow(d,574,574,190,30,L"ตัวเลขลอย 3D",c->floatText,hover==CMD_CFG_FLOAT_TEXT);

    SelectObject(d,old);
}

static const wchar_t *wgBiomeModeDesc(unsigned mode){
    if(mode==WG_BIOME_RING_RPG)
        return L"โหมด RPG Progression: Ring 0 ทุ่งหญ้า/ป่าเขียว → Ring 1 ป่าดิบ/สะวันนา → Ring 2 ทะเลทราย/ภูเขา → Ring 3 ป่ามืด/หิมะ → Ring 4–5+ แดนคนตาย/แดนเพลิง";
    if(mode==WG_BIOME_LUSH)
        return L"โหมดป่าเขียวแฟนตาซี: เน้นทุ่งหญ้า เนินเขา ป่าเขียว ป่าดงดิบ และป่าหิมะ เหมาะกับการผจญภัยสบายตา";
    if(mode==WG_BIOME_DARK)
        return L"โหมดแดนมืดและภูเขาไฟ: เปลี่ยนโซนใหม่เป็นป่ามืด แดนคนตาย แดนเพลิง และภูเขาสูง ท้าทายสุดขีด";
    if(mode==WG_BIOME_FROZEN)
        return L"โหมดดินแดนหิมะและภูเขาสูง: ปกคลุมด้วยป่าหิมะ แดนหิมะ และยอดเขาสูงตระหง่านทั่วภูมิภาคใหม่";
    return L"ใช้ไบโอมเดิมของ Cube World (หากสุ่ม Seed หรือปิดมหาสมุทร โซนใหม่จะเปลี่ยนแผนที่ไบโอมตาม Seed ที่เลือก)";
}

static int hitWorldSelect(int x,int y,const WorldSelectUI *ws){
    if(!ws)return 0;
    int totalPages=(ws->reg.count+WS_PER_PAGE-1)/WS_PER_PAGE;
    if(totalPages<1)totalPages=1;
    int page=ws->page;
    if(page<0)page=0;
    if(page>=totalPages)page=totalPages-1;
    int startIdx=page*WS_PER_PAGE;

    // Left panel world cards (5 rows)
    for(int i=0;i<WS_PER_PAGE;i++){
        int idx=startIdx+i;
        if(idx>=ws->reg.count)break;
        int ry=94+i*72;
        if(x>=18 && x<350 && y>=ry && y<ry+66)return CMD_WS_ROW_BASE+i;
    }
    // Pagination
    if(y>=458 && y<486){
        if(x>=18 && x<114)return CMD_WS_PAGE_PREV;
        if(x>=254 && x<350)return CMD_WS_PAGE_NEXT;
    }
    // Left footer row 1
    if(y>=504 && y<536){
        if(x>=12 && x<108)return CMD_WS_BACK;
        if(x>=114 && x<254)return CMD_WS_NEW;
        if(x>=260 && x<356)return CMD_WS_DELETE;
    }
    // Left footer row 2: Primary Enter World button
    if(x>=12 && x<356 && y>=544 && y<582)return CMD_WS_ENTER;

    // Right panel interactive controls (Mode B: Create New World)
    if(ws->createMode){
        int rx=382, rw=382;
        if(x>=rx+22 && x<rx+rw-22 && y>=96 && y<128)return CMD_WS_CREATE_NAME;
        if(y>=160 && y<190){
            if(x>=rx+22 && x<rx+208)return CMD_WS_CREATE_SEED;
            if(x>=rx+214 && x<rx+296)return CMD_WS_CREATE_RAND;
            if(x>=rx+302 && x<rx+360)return CMD_WS_CREATE_CLEARSEED;
        }
        if(y>=218 && y<244){
            if(x>=rx+22 && x<rx+188)return CMD_WS_CREATE_ENABLE;
            if(x>=rx+194 && x<rx+360)return CMD_WS_CREATE_NOOCEAN;
        }
        if(y>=248 && y<274){
            if(x>=rx+22 && x<rx+188)return CMD_WS_CREATE_SPAWN;
            if(x>=rx+194 && x<rx+360)return CMD_WS_CREATE_AUTORND;
        }
        if(y>=284 && y<310){
            if(x>=rx+120 && x<rx+146)return CMD_WS_CREATE_BIOME_PREV;
            if(x>=rx+150 && x<rx+360)return CMD_WS_CREATE_BIOME_NEXT;
        }
        if(y>=318 && y<344){
            if(x>=rx+120 && x<rx+146)return CMD_WS_CREATE_TERR_PREV;
            if(x>=rx+150 && x<rx+360)return CMD_WS_CREATE_TERR_NEXT;
        }
        if(y>=352 && y<378){
            if(x>=rx+150 && x<rx+178)return CMD_WS_CREATE_MOBS_DEC;
            if(x>=rx+182 && x<rx+360)return CMD_WS_CREATE_MOBS_INC;
        }
        if(y>=544 && y<582){
            if(x>=rx+14 && x<rx+134)return CMD_WS_CREATE_CANCEL;
            if(x>=rx+142 && x<rx+368)return CMD_WS_CREATE_CONFIRM;
        }
    }
    return 0;
}

static void renderWorldSelect(HDC d,const Panel *p){
    HFONT normal=getFont(FONT_NORMAL),small=getFont(FONT_SMALL),tiny=getFont(FONT_TINY);
    HGDIOBJ old=SelectObject(d,normal);SetBkMode(d,TRANSPARENT);
    const WorldSelectUI *ws=&p->ws;
    int hover=p->hover;
    wchar_t buf[200];

    int totalPages=(ws->reg.count+WS_PER_PAGE-1)/WS_PER_PAGE;
    if(totalPages<1)totalPages=1;
    int page=ws->page;
    if(page<0)page=0;
    if(page>=totalPages)page=totalPages-1;
    int startIdx=page*WS_PER_PAGE;
    int selIdx=ws->selectedIdx;
    if(selIdx<0 || selIdx>=ws->reg.count)selIdx=0;
    const WorldProfile *sel=(ws->reg.count>0)?&ws->reg.worlds[selIdx]:NULL;
    int selIsActive=(sel && strcmp(sel->id,ws->reg.activeId)==0);

    box(d,0,0,WW,WH,VOID_BG);

    // =========================================================================
    // LEFT PANEL: World List (x=0..368, y=0..614)
    // =========================================================================
    alphaFrame(d,0,0,368,WH,EDGE,CW_GLASS);
    drawPanelHeader(d,368,IC_CROWN,RGB(246,192,64),RGB(142,88,20),
        L"เลือกโลกผจญภัย",
        ws->charSummary[0]?ws->charSummary:L"เลือกโลกที่ต้องการเล่นต่อ หรือสร้างโลกใหม่",
        NULL,0,NULL,0);

    // World list tray (y=66..494)
    insetTray(d,12,66,344,428,RGB(48,68,96));
    drawSubHeader(d,14,68,340,20);
    SelectObject(d,tiny);
    swprintf(buf,200,L"รายการโลกทั้งหมด (%d โลก) • ดับเบิลคลิกเพื่อเข้าเล่น",ws->reg.count);
    label(d,20,69,328,18,buf,GOLD,DT_LEFT);

    for(int i=0;i<WS_PER_PAGE;i++){
        int idx=startIdx+i;
        int ry=94+i*72;
        if(idx>=ws->reg.count){
            insetTray(d,18,ry,332,66,RGB(34,46,66));
            continue;
        }
        const WorldProfile *w=&ws->reg.worlds[idx];
        int isSel=(idx==selIdx);
        int isAct=(strcmp(w->id,ws->reg.activeId)==0);
        int isHov=(hover==CMD_WS_ROW_BASE+i);
        COLORREF bd=isSel?GOLD:(isHov?CYAN:(isAct?MINT:RGB(56,78,108)));
        box(d,18,ry,332,66,INK);
        box(d,19,ry+1,330,64,bd);
        if(isSel)vGrad(d,21,ry+3,326,60,RGB(44,72,112),RGB(22,38,64));
        else if(isHov)vGrad(d,21,ry+3,326,60,RGB(34,54,84),RGB(18,30,50));
        else vGrad(d,21,ry+3,326,60,RGB(22,34,54),RGB(14,22,36));

        // Active indicator dot + World Name
        SelectObject(d,small);
        int nameW=isAct?224:310;
        swprintf(buf,200,L"%ls%ls",isSel?L"▸ ":L"",w->name);
        label(d,28,ry+8,nameW,22,buf,isSel?GOLD:WHITE,DT_LEFT);

        if(isAct){
            box(d,258,ry+9,84,20,RGB(18,52,92));
            box(d,259,ry+10,82,18,RGB(28,82,142));
            SelectObject(d,tiny);
            label(d,258,ry+9,84,20,L"● โหลดอยู่",MINT,DT_CENTER);
        }

        // Line 2: Seed + Biome Mode
        SelectObject(d,tiny);
        wchar_t seedTxt[32];
        if(w->seed==0)wcscpy(seedTxt,L"Seed เดิม");
        else swprintf(seedTxt,32,L"Seed %u",w->seed);
        swprintf(buf,200,L"%ls • %ls",seedTxt,wgBiomeModeLabel(w->biomeMode));
        label(d,28,ry+33,312,16,buf,isSel?CYAN:MUTE,DT_LEFT);

        // Line 3: Separate DB file status & Last played
        if(w->dbExists){
            double mb = (double)w->dbSizeBytes / (1024.0 * 1024.0);
            if(mb >= 1.0)
                swprintf(buf,200,L"ไฟล์โลก: %.1f MB • เล่นล่าสุด: %hs",mb,w->lastPlayed[0]?w->lastPlayed:"-");
            else
                swprintf(buf,200,L"ไฟล์โลก: %u KB • เล่นล่าสุด: %hs",(unsigned)(w->dbSizeBytes/1024ULL),w->lastPlayed[0]?w->lastPlayed:"-");
        }else{
            swprintf(buf,200,L"ไฟล์โลกใหม่ (เริ่มที่ 0,0) • สร้าง: %hs",w->createdAt[0]?w->createdAt:"-");
        }
        label(d,28,ry+49,312,14,buf,RGB(132,158,184),DT_LEFT);
    }

    // Pagination bar (y=458..486)
    SelectObject(d,tiny);
    alphaBtn(d,18,458,96,28,L"< ก่อนหน้า",hover==CMD_WS_PAGE_PREV,0,0,page<=0);
    swprintf(buf,200,L"หน้า %d / %d",page+1,totalPages);
    label(d,118,458,132,28,buf,MUTE,DT_CENTER);
    alphaBtn(d,254,458,96,28,L"ถัดไป >",hover==CMD_WS_PAGE_NEXT,0,0,page+1>=totalPages);

    // Footer Row 1 (y=504..536)
    SelectObject(d,small);
    alphaBtn(d,12, 504,96, 32,L"ย้อนกลับ",       hover==CMD_WS_BACK,  0,0,ws->switching);
    alphaBtn(d,114,504,140,32,L"+ สร้างโลกใหม่", hover==CMD_WS_NEW,   ws->createMode,0,ws->switching || ws->reg.count>=WS_MAX_WORLDS);
    int selIsDefault=(sel && strcmp(sel->id,"world_default")==0);
    int delDisabled=(ws->switching || ws->reg.count<=1 || selIsActive || selIsDefault);
    int delArmed=(ws->deleteConfirmIdx==selIdx && !delDisabled);
    alphaBtn(d,260,504,96, 32,delArmed?L"ยืนยันลบ?":L"ลบโลก",hover==CMD_WS_DELETE,delArmed,0,delDisabled);

    // Footer Row 2 (y=544..582): Primary Enter button
    const wchar_t *enterLbl=selIsActive?L"▶  เข้าเล่นโลกนี้ (โลกปัจจุบัน)":L"▶  สลับโลก & เข้าเล่นทันที";
    alphaBtn(d,12,544,344,38,enterLbl,hover==CMD_WS_ENTER,0,1,!sel);

    SelectObject(d,tiny);
    label(d,12,588,344,18,L"Enter เข้าเล่น • Esc ย้อนกลับ • ↑↓ เลือกรายการโลก",MUTE,DT_CENTER);

    // =========================================================================
    // RIGHT PANEL: Mode A (World Details) or Mode B (Create New World)
    // =========================================================================
    int rx=382, rw=382;
    if(!ws->createMode){
        alphaFrame(d,rx,0,rw,WH,selIsActive?MINT:EDGE,CW_GLASS);
        vGrad(d,rx+6,6,rw-12,50,RGB(22,42,68),RGB(12,22,36));
        box(d,rx+6,56,rw-12,2,RGB(48,84,124));
        alphaTile(d,rx+12,11,40,IC_RACE,RGB(56,146,232),RGB(24,72,138),0,0,selIsActive,0,NULL,NULL);
        SelectObject(d,getFont(FONT_TITLE));
        label(d,rx+58,11,rw-72,22,sel?sel->name:L"รายละเอียดโลก",selIsActive?MINT:GOLD,DT_LEFT);
        SelectObject(d,tiny);
        label(d,rx+58,34,rw-72,18,selIsActive?L"โลกที่โหลดอยู่ในเกมตอนนี้ (พร้อมเข้าเล่นทันที)":L"รายละเอียดและการตั้งค่า WorldGen ของโลกนี้",CYAN,DT_LEFT);

        if(sel){
            // Tray 1: Main World Info (y=66..218)
            insetTray(d,rx+14,66,rw-28,152,RGB(48,68,96));
            drawSubHeader(d,rx+16,68,rw-32,20);
            SelectObject(d,tiny);
            label(d,rx+24,69,rw-48,18,L"ข้อมูลโลกผจญภัย",GOLD,DT_LEFT);

            SelectObject(d,small);
            swprintf(buf,200,L"ชื่อโลก: %ls",sel->name);
            label(d,rx+24,96,rw-48,22,buf,WHITE,DT_LEFT);
            if(sel->seed==0)wcscpy(buf,L"World Seed: เดิม (ตามตัวเกม)");
            else swprintf(buf,200,L"World Seed: %u",sel->seed);
            label(d,rx+24,122,rw-48,22,buf,GOLD,DT_LEFT);

            SelectObject(d,tiny);
            if(sel->dbExists){
                double mb = (double)sel->dbSizeBytes / (1024.0 * 1024.0);
                if(mb >= 1.0)
                    swprintf(buf,200,L"ไฟล์เซฟโลก: %hs (%.1f MB • แยกอิสระ)",selIsActive?"Save\\world.db":"ThaiRPG_Worlds\\*.db",mb);
                else
                    swprintf(buf,200,L"ไฟล์เซฟโลก: %hs (%u KB • แยกอิสระ)",selIsActive?"Save\\world.db":"ThaiRPG_Worlds\\*.db",(unsigned)(sel->dbSizeBytes/1024ULL));
            }else{
                wcscpy(buf,L"ไฟล์เซฟโลก: ยังไม่สร้าง (จะสร้าง .db ใหม่เริ่มที่ 0,0)");
            }
            label(d,rx+24,150,rw-48,18,buf,selIsDefault?MINT:CYAN,DT_LEFT);

            swprintf(buf,200,L"สร้างเมื่อ: %hs",sel->createdAt[0]?sel->createdAt:"-");
            label(d,rx+24,172,rw-48,18,buf,MUTE,DT_LEFT);
            swprintf(buf,200,L"เล่นล่าสุด: %hs",sel->lastPlayed[0]?sel->lastPlayed:"-");
            label(d,rx+24,192,rw-48,18,buf,MUTE,DT_LEFT);

            // Tray 2: WorldGen Summary (y=226..382)
            insetTray(d,rx+14,226,rw-28,156,RGB(48,68,96));
            drawSubHeader(d,rx+16,228,rw-32,20);
            SelectObject(d,tiny);
            label(d,rx+24,229,rw-48,18,L"การตั้งค่าการสร้างโลก (WorldGen)",MINT,DT_LEFT);

            swprintf(buf,200,L"• ปรับแต่งสร้างโลก: %ls",sel->enableWorldGen?L"เปิดใช้งาน":L"ปิด (วานิลลา)");
            label(d,rx+24,256,rw-48,18,buf,sel->enableWorldGen?MINT:MUTE,DT_LEFT);
            swprintf(buf,200,L"• โหมดไบโอม: %ls",wgBiomeModeLabel(sel->biomeMode));
            label(d,rx+24,278,rw-48,18,buf,sel->enableWorldGen?CYAN:MUTE,DT_LEFT);
            swprintf(buf,200,L"• ปิดมหาสมุทร (NoOcean): %ls",sel->noOcean?L"เปิด":L"ปิด");
            label(d,rx+24,300,rw-48,18,buf,sel->noOcean?WHITE:MUTE,DT_LEFT);
            swprintf(buf,200,L"• ปลดจุดเกิดทุกไบโอม: %ls",sel->unrestrictedSpawn?L"เปิด (ทุกไบโอม)":L"ปิด (ปกติ)");
            label(d,rx+24,322,rw-48,18,buf,sel->unrestrictedSpawn?WHITE:MUTE,DT_LEFT);
            swprintf(buf,200,L"• ความสูงภูเขา: %ls   •   ฝูงมอนเพิ่ม: +%u จุด",wgTerrainLabel(sel->terrainScalePct),sel->extraMobSpawns);
            label(d,rx+24,344,rw-48,18,buf,WHITE,DT_LEFT);

            // Tray 3: Mode Description & Switch Info (y=390..598)
            insetTray(d,rx+14,390,rw-28,208,RGB(48,68,96));
            drawSubHeader(d,rx+16,392,rw-32,20);
            label(d,rx+24,393,rw-48,18,L"รายละเอียดโหมดไบโอม & การสลับโลก",GOLD,DT_LEFT);

            labelWrap(d,rx+24,420,rw-48,74,wgBiomeModeDesc(sel->biomeMode),WHITE);
            box(d,rx+24,500,rw-48,1,RGB(46,66,94));

            if(ws->statusMsg[0]){
                labelWrap(d,rx+24,510,rw-48,76,ws->statusMsg,ws->switching?MINT:GOLD);
            }else if(selIsActive){
                labelWrap(d,rx+24,510,rw-48,76,L"โลกนี้กำลังใช้งานอยู่ — กด \"เข้าเล่นโลกนี้\" หรือ Enter เพื่อลุยต่อทันที (พิมพ์ /world กลางเกมเพื่อกลับมาหน้านี้ได้ทุกเมื่อ)",MINT);
            }else{
                labelWrap(d,rx+24,510,rw-48,76,L"แต่ละโลกแยกไฟล์ world.db อิสระ เมื่อสลับโลก ระบบจะสำรองไฟล์ก่อน แล้วย้ายโดยไม่ทับโลกอื่น แล้วโหลดตัวละครเดิมโดยไม่ปิดเกม",CYAN);
            }
        }
    }else{
        // Mode B: Create New World inline
        alphaFrame(d,rx,0,rw,WH,GOLD,CW_GLASS);
        vGrad(d,rx+6,6,rw-12,50,RGB(26,42,68),RGB(14,22,36));
        box(d,rx+6,56,rw-12,2,RGB(52,86,126));
        alphaTile(d,rx+12,11,40,IC_ORB,RGB(224,142,36),RGB(132,72,14),0,0,1,0,NULL,NULL);
        SelectObject(d,getFont(FONT_TITLE));
        label(d,rx+58,11,rw-72,22,L"สร้างโลกใหม่",GOLD,DT_LEFT);
        SelectObject(d,tiny);
        label(d,rx+58,34,rw-72,18,L"ตั้งชื่อโลก สุ่ม Seed และเลือกโหมดไบโอมในหน้านี้",CYAN,DT_LEFT);

        // Tray 1: World Name + Seed (y=66..202)
        insetTray(d,rx+14,66,rw-28,136,RGB(48,68,96));
        SelectObject(d,tiny);
        label(d,rx+22,74,rw-44,18,L"ชื่อโลก (คลิกช่องด้านล่างแล้วพิมพ์ไทย / อังกฤษได้):",GOLD,DT_LEFT);
        {
            int nf=(ws->focusField==1);
            COLORREF nbd=nf?GOLD:(hover==CMD_WS_CREATE_NAME?CYAN:RGB(68,94,126));
            box(d,rx+22,96,rw-44,32,INK);
            box(d,rx+23,97,rw-46,30,nbd);
            box(d,rx+25,99,rw-50,26,RGB(12,20,34));
            SelectObject(d,small);
            if(ws->newName[0]){
                swprintf(buf,200,L"%ls%ls",ws->newName,(nf && ws->caretOn)?L"|":L"");
                label(d,rx+32,96,rw-64,32,buf,WHITE,DT_LEFT);
            }else if(nf){
                label(d,rx+32,96,rw-64,32,ws->caretOn?L"|":L"",GOLD,DT_LEFT);
            }else{
                SelectObject(d,tiny);
                label(d,rx+32,96,rw-64,32,L"เว้นว่าง = ตั้งชื่ออัตโนมัติ (โลกใหม่ #...)",RGB(118,142,168),DT_LEFT);
            }
        }

        SelectObject(d,tiny);
        label(d,rx+22,138,rw-44,18,L"World Seed (ตัวเลขสูงสุด 9 หลัก • 0 = เดิมตามเกม):",GOLD,DT_LEFT);
        {
            int sf=(ws->focusField==2);
            COLORREF sbd=sf?GOLD:(hover==CMD_WS_CREATE_SEED?CYAN:RGB(68,94,126));
            box(d,rx+22,160,186,30,INK);
            box(d,rx+23,161,184,28,sbd);
            box(d,rx+25,163,180,24,RGB(12,20,34));
            SelectObject(d,small);
            if(ws->newSeedStr[0]){
                swprintf(buf,200,L"%ls%ls",ws->newSeedStr,(sf && ws->caretOn)?L"|":L"");
                label(d,rx+30,160,170,30,buf,GOLD,DT_LEFT);
            }else if(sf){
                label(d,rx+30,160,170,30,ws->caretOn?L"|":L"",GOLD,DT_LEFT);
            }else{
                SelectObject(d,tiny);
                label(d,rx+30,160,170,30,L"0 (เดิมตามเกม)",MUTE,DT_LEFT);
            }
            SelectObject(d,tiny);
            alphaBtn(d,rx+214,160,82,30,L"สุ่ม Seed",hover==CMD_WS_CREATE_RAND,0,1,0);
            alphaBtn(d,rx+302,160,58,30,L"เดิม (0)",hover==CMD_WS_CREATE_CLEARSEED,0,0,0);
        }

        // Tray 2: WorldGen Controls (y=210..442)
        insetTray(d,rx+14,210,rw-28,232,RGB(48,68,96));
        drawToggleRow(d,rx+22, 218,166,26,L"เปิดปรับแต่งสร้างโลก",   ws->newWg.enableWorldGen,    hover==CMD_WS_CREATE_ENABLE);
        drawToggleRow(d,rx+194,218,166,26,L"ปิดมหาสมุทร (NoOcean)",  ws->newWg.noOcean,           hover==CMD_WS_CREATE_NOOCEAN);
        drawToggleRow(d,rx+22, 248,166,26,L"ปลดจุดเกิดทุกไบโอม",     ws->newWg.unrestrictedSpawn, hover==CMD_WS_CREATE_SPAWN);
        drawToggleRow(d,rx+194,248,166,26,L"สุ่ม Seed ทุกเปิดเกม",   ws->newWg.autoRandomSeed,    hover==CMD_WS_CREATE_AUTORND);

        SelectObject(d,tiny);
        label(d,rx+22,284,96,26,L"โหมดไบโอม:",GOLD,DT_LEFT);
        alphaBtn(d,rx+120,284,26,26,L"<",hover==CMD_WS_CREATE_BIOME_PREV,0,0,0);
        insetTray(d,rx+150,284,180,26,hover==CMD_WS_CREATE_BIOME_NEXT?GOLD:RGB(64,86,118));
        label(d,rx+154,284,172,26,wgBiomeModeLabel(ws->newWg.biomeMode),ws->newWg.enableWorldGen?CYAN:MUTE,DT_CENTER);
        alphaBtn(d,rx+334,284,26,26,L">",hover==CMD_WS_CREATE_BIOME_NEXT,0,0,0);

        label(d,rx+22,318,96,26,L"ความสูงภูเขา:",GOLD,DT_LEFT);
        alphaBtn(d,rx+120,318,26,26,L"<",hover==CMD_WS_CREATE_TERR_PREV,0,0,0);
        insetTray(d,rx+150,318,180,26,hover==CMD_WS_CREATE_TERR_NEXT?GOLD:RGB(64,86,118));
        label(d,rx+154,318,172,26,wgTerrainLabel(ws->newWg.terrainScalePct),ws->newWg.enableWorldGen?WHITE:MUTE,DT_CENTER);
        alphaBtn(d,rx+334,318,26,26,L">",hover==CMD_WS_CREATE_TERR_NEXT,0,0,0);

        label(d,rx+22,352,122,26,L"ฝูงมอนเพิ่ม/โซน:",GOLD,DT_LEFT);
        alphaBtn(d,rx+150,352,28,26,L"-",hover==CMD_WS_CREATE_MOBS_DEC,0,0,0);
        insetTray(d,rx+182,352,148,26,hover==CMD_WS_CREATE_MOBS_INC?GOLD:RGB(64,86,118));
        if(ws->newWg.extraMobSpawns==0)wcscpy(buf,L"+0 จุด (ปกติ)");
        else swprintf(buf,200,L"+%u จุด/โซนใหม่",ws->newWg.extraMobSpawns);
        label(d,rx+186,352,140,26,buf,(ws->newWg.enableWorldGen&&ws->newWg.extraMobSpawns)?MINT:MUTE,DT_CENTER);
        alphaBtn(d,rx+334,352,26,26,L"+",hover==CMD_WS_CREATE_MOBS_INC,0,0,0);

        box(d,rx+22,382,rw-44,1,RGB(46,66,94));
        labelWrap(d,rx+22,388,rw-44,50,wgBiomeModeDesc(ws->newWg.biomeMode),MUTE);

        // Tray 3: Tip / Status (y=450..534)
        insetTray(d,rx+14,450,rw-28,84,RGB(48,68,96));
        SelectObject(d,tiny);
        if(ws->statusMsg[0]){
            labelWrap(d,rx+24,460,rw-48,66,ws->statusMsg,ws->switching?MINT:GOLD);
        }else{
            labelWrap(d,rx+24,460,rw-48,66,L"เมื่อกด \"สร้าง & เข้าเล่นเลย\" ระบบจะสร้างไฟล์ world.db ใหม่แยกอิสระสำหรับโลกนี้ ปรับภูมิประเทศตาม Seed แล้วโหลดตัวละครเดิมโดยไม่ปิดเกม (กด Tab สลับช่องพิมพ์)",MUTE);
        }

        // Footer buttons (y=544..582)
        SelectObject(d,small);
        alphaBtn(d,rx+14, 544,120,38,L"ยกเลิก",hover==CMD_WS_CREATE_CANCEL,0,0,ws->switching);
        alphaBtn(d,rx+142,544,226,38,ws->switching?L"กำลังสร้างโลก...":L"✓  สร้าง & เข้าเล่นเลย",hover==CMD_WS_CREATE_CONFIRM,0,1,ws->switching);
    }

    SelectObject(d,old);
}

static SettingsDraft snapshotSettings(void){
    SettingsDraft c;
    memset(&c,0,sizeof c);
    AcquireSRWLockShared(&lock);
    c.regionUnlock     = regionUnlock;
    c.enableZones      = (int)mCfg.enableZones;
    c.enableAffixes    = (int)mCfg.enableAffixes;
    c.enableBossEnrage = (int)mCfg.enableBossEnrage;
    c.showHud          = 1;
    c.showTracker      = showTracker;
    c.nativeUi         = nativeUi;
    c.floatText        = floatingText;
    c.killMult         = multiplier;
    c.eliteChance      = mCfg.eliteChance;
    c.champChance      = mCfg.championChance;
    c.mythicChance     = mCfg.mythicChance;
    c.bossEnrageHpPct  = mCfg.bossEnrageHpPct;
    c.difficulty       = mCfg.difficulty%DIFF_COUNT;
    c.skillOrder=skillOrder;
    c.bind3Idx         = bindIndexFromCode(mBindName3);
    c.bind4Idx         = bindIndexFromCode(mBindName4);
    c.bind5Idx         = bindIndexFromCode(mBindName5);
    c.wg               = wgCfg;
    ReleaseSRWLockShared(&lock);
    return c;
}

// ============================================================
// Pillar 3 Panel: Shared Stash + Set Bonuses + Permanent Recipes
// ============================================================
static void renderStash(HDC d,const Panel *p){
    SetBkMode(d,TRANSPARENT);
    box(d,0,0,W,H,VOID_BG);
    const State *s=&p->draft;
    alphaFrame(d,0,0,368,H,EDGE,CW_GLASS);
    wchar_t buf[160], r1[64], r2[64];
    swprintf(r1,64,L"คลัง %u/%u",s->stashCount,(unsigned)STASH_SLOTS);
    swprintf(r2,64,L"สูตร %u/%u",s->recipeCount,(unsigned)RECIPE_MAX);
    drawPanelHeader(d,368,IC_CHEST,RGB(78,168,246),RGB(34,82,152),
        L"คลังกลาง & สูตร",L"ใช้ข้ามโลกและข้ามตัวละคร",r1,CYAN,r2,GOLD);
    drawTopTabs(d,p,PANEL_STASH);

    SelectObject(d,getFont(FONT_TINY));
    int pg=p->stashPage?1:0;
    alphaBtn(d,12, 98,168,24,L"หน้า 1 (ช่อง 1–12)", p->hover==CMD_STASH_PAGE_0, pg==0, 0,0);
    alphaBtn(d,188,98,168,24,L"หน้า 2 (ช่อง 13–24)",p->hover==CMD_STASH_PAGE_1, pg==1, 0,0);

    ensureStashLoaded();
    for(int i=0;i<STASH_PER_PAGE;i++){
        int idx=pg*STASH_PER_PAGE+i;
        int col=i%3, row=i/3;
        int cx=12+col*116, cy=132+row*104;
        int hot=(p->hover==CMD_STASH_WITHDRAW_BASE+i);
        const StashSlot *sl=&g_stash.slots[idx];
        int filled=(sl->used && sl->item[0]!=0);
        int rar=filled?(int)(signed char)sl->item[0x14]:0;
        if(rar<0)rar=0; if(rar>6)rar=6;
        COLORREF border=hot?GOLD:filled?rarityColors[rar]:RGB(52,72,96);
        insetTray(d,cx,cy,112,96,border);
        SelectObject(d,getFont(FONT_TINY));
        swprintf(buf,64,L"#%d",idx+1);
        label(d,cx+6,cy+4,32,16,buf,MUTE,DT_LEFT);
        if(filled){
            int plus=itemIsPlus(rar,*(const unsigned*)(sl->item+8));
            SelectObject(d,getFont(FONT_SMALL));
            label(d,cx+4,cy+22,104,20,p3ItemCategoryName(sl->item[0]),WHITE,DT_CENTER);
            SelectObject(d,getFont(FONT_TINY));
            swprintf(buf,64,L"%ls%ls",rarityNames[rar],plus?L"+":L"");
            label(d,cx+4,cy+46,104,18,buf,rarityColors[rar],DT_CENTER);
            label(d,cx+4,cy+70,104,18,hot?L"[คลิกเพื่อถอน]":L"คลิกถอนเข้ากระเป๋า",hot?GOLD:CYAN,DT_CENTER);
        }else{
            SelectObject(d,getFont(FONT_TINY));
            label(d,cx+4,cy+40,104,20,L"ว่าง",RGB(96,112,130),DT_CENTER);
        }
    }
    SelectObject(d,getFont(FONT_SMALL));
    alphaBtn(d,12,574,344,30,L"ปิดหน้าต่าง [ESC]",p->hover==CMD_CANCEL,0,0,0);

    // Right Column Top: Active Set Bonuses
    alphaFrame(d,382,6,382,212,GOLD,CW_GLASS);
    SelectObject(d,getFont(FONT_TITLE));
    label(d,396,16,354,24,L"โบนัสเซ็ต • ดูขั้นถัดไป /sets",GOLD,DT_LEFT);
    const SetBonusSummary *sb=&s->setBonus;
    SelectObject(d,getFont(FONT_SMALL));
    if(sb->rarTier && sb->rarCount)
        swprintf(buf,160,L"• %lsขึ้นไป %u ชิ้น • โบนัส %u ชิ้น",rarityNames[min(sb->rarTier,6u)],sb->rarPieces[min(sb->rarTier,6u)],sb->rarCount);
    else swprintf(buf,160,L"• หายากขึ้นไป %u / 4 ชิ้น",sb->rarPieces[1]);
    label(d,396,46,354,20,buf,sb->rarTier?MINT:MUTE,DT_LEFT);

    if(sb->matGroup && sb->matCount)
        swprintf(buf,160,L"• %ls %u ชิ้น • โบนัส %u ชิ้น",p3MaterialGroupName(sb->matGroup),sb->matPieces[sb->matGroup],sb->matCount);
    else wcscpy(buf,L"• เซ็ตวัสดุ: สวมวัสดุกลุ่มเดียวกัน 2 หรือ 4 ชิ้น");
    label(d,396,70,354,20,buf,sb->matGroup?CYAN:MUTE,DT_LEFT);

    if(sb->temperTier){
        static const unsigned tLv[4]={0,5,8,10};
        swprintf(buf,160,L"• เซ็ตตีบวก: อาวุธ +%u ขึ้นไป (ทำงานอยู่)",tLv[min(sb->temperTier,3u)]);
    }else wcscpy(buf,L"• เซ็ตตีบวก: ตีบวกอาวุธถึง +5 / +8 / +10");
    label(d,396,94,354,20,buf,sb->temperTier?GOLD:MUTE,DT_LEFT);

    insetTray(d,394,122,358,84,RGB(64,96,128));
    SelectObject(d,getFont(FONT_TINY));
    swprintf(buf,160,L"HP +%.1f%% • โจมตี +%.1f%% • เวท +%.1f%%",
        sb->bonusH[0]/100.0,sb->bonusH[1]/100.0,sb->bonusH[2]/100.0);
    label(d,404,132,338,20,buf,WHITE,DT_LEFT);
    swprintf(buf,160,L"เกราะ +%.1f%% • ต้านเวท +%.1f%%",
        sb->bonusH[3]/100.0,sb->bonusH[4]/100.0);
    label(d,404,154,338,20,buf,WHITE,DT_LEFT);
    swprintf(buf,160,L"คริติคอล +%.1f%% • ความเร็ว +%.1f%%",
        sb->bonusH[5]/100.0,sb->bonusH[6]/100.0);
    label(d,404,176,338,20,buf,MINT,DT_LEFT);

    // Right Column Middle: Deposit from Equipment Bag
    alphaFrame(d,382,226,382,262,CYAN,CW_GLASS);
    SelectObject(d,getFont(FONT_SMALL));
    swprintf(buf,120,L"ฝากอุปกรณ์ • %d ชิ้น",p->bagTotal);
    label(d,396,234,206,24,buf,CYAN,DT_LEFT);
    int pages=bagPageCount(p->bagTotal);
    swprintf(buf,120,L"%d / %d",p->bagPage+1,pages);
    label(d,642,233,74,24,buf,WHITE,DT_CENTER);
    alphaBtn(d,606,232,36,26,L"<",p->hover==CMD_BAG_PREV,0,0,p->bagPage==0);
    alphaBtn(d,716,232,36,26,L">",p->hover==CMD_BAG_NEXT,0,0,p->bagPage+1>=pages);
    SelectObject(d,getFont(FONT_TINY));
    if(p->bagCount<=0){
        label(d,396,340,354,24,L"ไม่พบอุปกรณ์ในกระเป๋าสำหรับฝาก",MUTE,DT_CENTER);
    }else{
        for(int i=0;i<p->bagCount && i<8;i++){
            const BagEquipEntry *be=&p->bagItems[i];
            int ry=262+i*27;
            int hot=(p->hover==CMD_STASH_DEPOSIT_BASE+i);
            insetTray(d,394,ry,358,24,hot?GOLD:RGB(56,78,104));
            swprintf(buf,120,L"ช่อง #%d  %ls  [%ls%ls]",be->slotIdx+1,p3ItemCategoryName(be->category),
                     rarityNames[min((unsigned)be->rarity,6u)],be->isPlus?L"+":L"");
            label(d,404,ry+3,260,18,buf,rarityColors[min((unsigned)be->rarity,6u)],DT_LEFT);
            label(d,672,ry+3,72,18,hot?L"[ฝากเลย]":L"ฝาก >>",hot?GOLD:MINT,DT_RIGHT);
        }
    }

    // Right Column Bottom: Permanent Crafting Recipes
    alphaFrame(d,382,496,382,112,MINT,CW_GLASS);
    SelectObject(d,getFont(FONT_TITLE));
    swprintf(buf,120,L"สูตรคราฟต์ถาวร (%u / %u สูตร)",s->recipeCount,(unsigned)RECIPE_MAX);
    label(d,396,506,354,24,buf,MINT,DT_LEFT);
    SelectObject(d,getFont(FONT_TINY));
    label(d,396,534,354,22,L"บันทึกอัตโนมัติจากกระเป๋าและปลดล็อกเขตให้ใช้ได้ทุกโลก",WHITE,DT_LEFT);
    SelectObject(d,getFont(FONT_SMALL));
    alphaBtn(d,394,564,174,30,L"สแกนสูตรในกระเป๋า",p->hover==CMD_RECIPE_SCAN,0,0,0);
    alphaBtn(d,576,564,176,30,L"เรียกคืนสูตรลงกระเป๋า",p->hover==CMD_RECIPE_RESTORE,0,1,s->recipeCount==0);
}

// ============================================================
// Pillar 4 Panel: Adventure Skills + Travel Shop + Pet RPG + Lantern
// ============================================================
static void renderAdventure(HDC d,const Panel *p){
    SetBkMode(d,TRANSPARENT);
    box(d,0,0,W,H,VOID_BG);
    const State *s=&p->draft;
    const Pillar4State *p4=&s->p4;
    alphaFrame(d,0,0,368,H,EDGE,CW_GLASS);
    wchar_t buf[160], r1[64], r2[64];
    swprintf(r1,64,L"ทอง %d",s->gold);
    swprintf(r2,64,L"โซน Ring %u",s->zoneRing);
    drawPanelHeader(d,368,IC_BOOTS,RGB(224,142,36),RGB(132,72,14),
        L"ผจญภัย & สัตว์เลี้ยง",L"/adv ดูงบอัปทักษะ",r1,GOLD,r2,CYAN);
    drawTopTabs(d,p,PANEL_ADVENTURE);

    // 6 Passive Adventure Skills
    for(int i=0;i<ADV_COUNT;i++){
        int ry=102+i*55;
        int eff=advSkillEffectiveValue((unsigned)i,s->level,p4->advRank[i],p4->travelOwnedMask);
        unsigned cost=advUpgradeCost(p4->advRank[i]);
        int maxed=(p4->advRank[i]>=ADV_MAX_RANK);
        int hot=(p->hover==CMD_ADV_UP_BASE+i);
        insetTray(d,12,ry,344,52,hot?GOLD:RGB(56,82,108));
        SelectObject(d,getFont(FONT_SMALL));
        swprintf(buf,120,L"%ls  (Lv.%u+ • ระดับ %u/10)",advSkillNames[i],advUnlockLevels[i],p4->advRank[i]);
        label(d,22,ry+4,228,20,buf,WHITE,DT_LEFT);
        SelectObject(d,getFont(FONT_TINY));
        if(hot && !maxed){
            AdventurePlan plan=advPlan(p4,i,p4->advRank[i]+1,s->level,s->gold>0?(unsigned)s->gold:0);
            int balance=max(0,s->gold)-(int)plan.cost;
            swprintf(buf,120,L"+%d → +%d • %ls %d ทอง",eff,plan.after,balance<0?L"ขาด":L"เหลือ",abs(balance));
        }else swprintf(buf,120,L"ค่าทักษะ +%d • %ls",eff,maxed?L"เต็มแล้ว":L"ชี้ปุ่มเพื่อดูขั้นถัดไป");
        label(d,22,ry+28,228,18,buf,eff>0?MINT:MUTE,DT_LEFT);
        int lockedDive=i==ADV_DIVE && s->level<advUnlockLevels[ADV_DIVE];
        if(lockedDive)wcscpy(buf,L"รอ Lv.5");
        else if(maxed) wcscpy(buf,L"เต็มแล้ว");
        else swprintf(buf,64,L"อัป %u G",cost);
        alphaBtn(d,254,ry+14,98,30,buf,hot,0,!maxed && s->gold>=(int)cost,lockedDive || maxed || s->gold<(int)cost);
    }

    // Lantern Slot Card
    insetTray(d,12,436,344,126,GOLD);
    SelectObject(d,getFont(FONT_TITLE));
    swprintf(buf,120,L"ช่องตะเกียง: %ls",lanternTierNames[min(p4->lanternTier,(unsigned)LANTERN_MAX_TIER)]);
    label(d,22,444,324,22,buf,GOLD,DT_LEFT);
    SelectObject(d,getFont(FONT_TINY));
    int rad=(p4->lanternOn && p4->lanternTier>0)?lanternRadiusTable[min(p4->lanternTier,(unsigned)LANTERN_MAX_TIER)]:0;
    swprintf(buf,140,L"ระดับ %u/%u • รัศมีแสง: %d • สถานะ: %ls",
             p4->lanternTier,(unsigned)LANTERN_MAX_TIER,rad,p4->lanternOn?L"เปิดใช้งาน":L"ปิดอยู่");
    label(d,22,472,324,20,buf,WHITE,DT_LEFT);
    label(d,22,494,324,18,L"เพิ่มแสงสว่างรอบตัวตอนกลางคืนและในถ้ำโดยอัตโนมัติ",CYAN,DT_LEFT);
    SelectObject(d,getFont(FONT_SMALL));
    unsigned lCost=lanternUpgradeCost(p4->lanternTier);
    int lMax=(p4->lanternTier>=LANTERN_MAX_TIER);
    if(lMax) wcscpy(buf,L"ตะเกียงระดับสูงสุดแล้ว");
    else swprintf(buf,80,L"อัปตะเกียง (%u ทอง)",lCost);
    alphaBtn(d,20,522,206,30,buf,p->hover==CMD_LANTERN_UPGRADE,0,!lMax && s->gold>=(int)lCost,lMax || s->gold<(int)lCost);
    alphaBtn(d,234,522,116,30,p4->lanternOn?L"สถานะ: เปิด":L"สถานะ: ปิด",p->hover==CMD_LANTERN_TOGGLE,p4->lanternOn,0,0);

    alphaBtn(d,12,574,344,30,L"ปิดหน้าต่าง [ESC]",p->hover==CMD_CANCEL,0,0,0);

    // Right Top Card: Travel Shop (Glider / Boat / Reins / Spikes)
    alphaFrame(d,382,6,382,286,CYAN,CW_GLASS);
    SelectObject(d,getFont(FONT_TITLE));
    label(d,396,16,354,24,L"ร้านร่อน / เรือ & อุปกรณ์เดินทาง",CYAN,DT_LEFT);
    SelectObject(d,getFont(FONT_TINY));
    label(d,396,44,354,20,s->nearSmith?L"อยู่ใกล้ NPC ในเมือง — พร้อมซื้อและปลดล็อกโบนัสถาวร":L"ต้องอยู่ใกล้ NPC ร้านค้าในเมือง (≤ 14 บล็อก) เพื่อซื้อ",
          s->nearSmith?MINT:GOLD,DT_LEFT);
    for(int i=0;i<TRAVEL_COUNT;i++){
        int ry=76+i*50;
        int owned=(p4->travelOwnedMask & (1u<<i))!=0;
        unsigned price=travelShopPrice((unsigned)i,s->zoneRing);
        int hot=(p->hover==CMD_TRAVEL_BUY_BASE+i);
        insetTray(d,394,ry,360,44,owned?MINT:hot?GOLD:RGB(56,78,104));
        SelectObject(d,getFont(FONT_SMALL));
        label(d,404,ry+5,228,18,travelItemNames[i],owned?MINT:WHITE,DT_LEFT);
        SelectObject(d,getFont(FONT_TINY));
        label(d,404,ry+24,228,16,owned?L"ปลดล็อกแล้ว (+20 เร็ว) • กดส่งเข้าช่องของพิเศษ":L"เข้าช่องของพิเศษทันที + เร็ว +20 ทุกโลก",owned?CYAN:MUTE,DT_LEFT);
        if(owned) wcscpy(buf,L"รับของฟรี");
        else swprintf(buf,64,L"ซื้อ %u G",price);
        alphaBtn(d,640,ry+8,110,30,buf,hot,owned,owned || (s->nearSmith && s->gold>=(int)price),!owned && (!s->nearSmith || s->gold<(int)price));
    }

    // Right Bottom Card: Pet Leveling & 3-Spec Bond RPG
    alphaFrame(d,382,300,382,308,MINT,CW_GLASS);
    SelectObject(d,getFont(FONT_TITLE));
    swprintf(buf,120,L"สัตว์เลี้ยง RPG • Lv.%u / %u",p4->petLevel,(unsigned)PET_MAX_LEVEL);
    label(d,396,312,354,24,buf,MINT,DT_LEFT);
    SelectObject(d,getFont(FONT_TINY));
    label(d,396,340,354,20,s->hasPetActive?L"สถานะ: สัตว์เลี้ยงพร้อมรบ (รับ EXP เมื่อกำจัดมอน & ส่งพลังสายใย)"
                                         :L"สถานะ: ยังไม่ได้สวมใส่/เรียกสัตว์เลี้ยง",
          s->hasPetActive?CYAN:MUTE,DT_LEFT);

    unsigned pNeed=petXpNeeded(p4->petLevel);
    unsigned pPct=(p4->petLevel>=PET_MAX_LEVEL)?100u:(pNeed?min(100u,(p4->petXp*100u)/pNeed):0u);
    insetTray(d,396,368,354,24,RGB(46,78,118));
    if(pPct>0)box(d,398,370,(int)(350u*pPct/100u),20,RGB(52,144,228));
    if(p4->petLevel>=PET_MAX_LEVEL)wcscpy(buf,L"เลเวลสูงสุด");
    else swprintf(buf,96,L"Pet EXP: %u / %u (%u%%)",p4->petXp,pNeed,pPct);
    label(d,396,370,354,20,buf,WHITE,DT_CENTER);

    SelectObject(d,getFont(FONT_SMALL));
    swprintf(buf,120,L"สายพัฒนาปัจจุบัน: %ls",petSpecNames[p4->petSpec%PET_SPEC_COUNT]);
    label(d,396,404,354,20,buf,GOLD,DT_LEFT);
    SelectObject(d,getFont(FONT_TINY));
    if(p4->petLevel>=PET_MAX_LEVEL)wcscpy(buf,L"สายใยขั้นสูงสุด");
    else swprintf(buf,140,L"สายใยขั้นถัดไป Lv.%u • อีก %u EXP",(p4->petLevel/20+1)*20,petBondStepXp(p4));
    label(d,396,426,354,20,buf,WHITE,DT_LEFT);

    for(int i=0;i<PET_SPEC_COUNT;i++){
        int bx=(i==0)?396:(i==1)?514:632;
        int bw=(i==2)?118:112;
        alphaBtn(d,bx,452,bw,32,petSpecNames[i],p->hover==CMD_PET_SPEC_BASE+i,(int)(p4->petSpec%PET_SPEC_COUNT)==i,0,0);
    }

    insetTray(d,396,496,354,98,RGB(56,82,108));
    SelectObject(d,getFont(FONT_TINY));
    int pick=p->hover-CMD_PET_SPEC_BASE;
    int preview=pick>=0 && pick<PET_SPEC_COUNT;
    if(!preview && (p->beast.session || p->beast.blocked)){
        if(p->beast.blocked){
            label(d,406,509,334,24,L"พักวิวัฒนาการ • ตรวจข้อมูลสัตว์ไม่ได้",GOLD,DT_LEFT);
            label(d,406,543,334,24,L"ตรวจสัตว์ซ้ำในกระเป๋าและข้อมูลเซฟ",MUTE,DT_LEFT);
            return;
        }
        swprintf(buf,140,L"แมวเงาจันทร์ • ความผูกพัน %u/%u",p->beast.bond,BEAST_GOAL);
        label(d,406,500,334,23,buf,GOLD,DT_LEFT);
        unsigned branch=p->beast.path?p->beast.path:p->beastChoice;
        const wchar_t *effect=branch==BEAST_ATTACK?L"กรงเล็บจันทร์ • โจมตีและเวท +3%":L"เกราะจันทร์ • เกราะผู้เล่น +5%";
        label(d,406,525,334,22,branch?effect:L"ร่วมล่าศัตรู +1 ต่อครั้ง",MINT,DT_LEFT);
        if(p->beast.path || p->beast.bond<BEAST_GOAL){
            label(d,406,554,334,26,p->beast.path?L"โบนัสทำงานเมื่อเรียกแมวตัวนี้":L"ครบ 20 แต้มเพื่อเลือกสาย",CYAN,DT_LEFT);
        }else{
            int a=beastButton(branch,0),b=beastButton(branch,1);
            alphaBtn(d,405,552,161,34,!branch?L"ดูสายโจมตี":a==CMD_BEAST_CONFIRM?L"ยืนยันถาวร":L"ยกเลิก",p->hover==a,0,0,0);
            alphaBtn(d,578,552,163,34,!branch?L"ดูสายช่วยเหลือ":b==CMD_BEAST_CONFIRM?L"ยืนยันถาวร":L"ยกเลิก",p->hover==b,0,0,0);
        }
        return;
    }
    unsigned spec=preview?(unsigned)pick:p4->petSpec%PET_SPEC_COUNT;
    wchar_t pet[96],bond[96];
    petPreview(p4,spec,pet,bond);
    swprintf(buf,140,L"%ls • %ls",petSpecNames[spec],pet);
    label(d,406,506,334,20,buf,WHITE,DT_LEFT);
    swprintf(buf,140,L"%ls • %ls",!s->hasPetActive?L"เมื่อเรียก":preview?L"ตัวอย่างสายใย":L"สายใย",bond);
    label(d,406,532,334,20,buf,MINT,DT_LEFT);
    if(p4->petLevel>=PET_MAX_LEVEL)wcscpy(buf,L"ชี้ปุ่มเพื่อเปรียบเทียบทั้ง 3 สาย");
    else if(s->level>=MAX_LEVEL)wcscpy(buf,L"ผู้เล่นเลเวลสูงสุด • ไม่รับ EXP จากการล่า");
    else if(!s->hasPetActive)wcscpy(buf,L"เรียกสัตว์เลี้ยงเพื่อรับ EXP และโบนัสสายใย");
    else swprintf(buf,140,L"ขึ้นเลเวล • มอนปกติ %u ตัว หรือ Elite %u ตัว",petKillsLeft(p4,s->zoneRing,0,0),petKillsLeft(p4,s->zoneRing,1,0));
    label(d,406,562,334,20,buf,CYAN,DT_LEFT);
}
