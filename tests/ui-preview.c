#include "../src/LevelPoints.c"
#include <assert.h>
static void preview(const char *name,int mode){
 int w,h;panelDims(mode,&w,&h);
 if(mode>=100){w=MOV_W;h=MOV_H;}
 HDC dc=CreateCompatibleDC(NULL);BITMAPINFO bi={0};unsigned *bits;
 bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
 HBITMAP bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&bits,NULL,0);
 HGDIOBJ prev=SelectObject(dc,bitmap);
 ui.mode=mode;
 if(mode>=110)castleFrame(dc,(mode-110)/3+1,((mode-110)%3)*4000+1800);
 else if(mode>=100)wildFrame(dc,(mode-100)*4000+1800);
 if(mode==PANEL_FORGE)renderForge(dc,&ui);
 if(mode==PANEL_SETTINGS)renderSettings(dc,&ui);
 if(mode==PANEL_QUESTS)renderQuests(dc,&ui);
 if(mode==PANEL_STATUS)render(dc,&ui);
 GdiFlush();
 for(int i=0;i<w*h;i++)bits[i]=resolveAlphaPixel(bits[i]&0xffffff);
 BITMAPFILEHEADER head={0x4d42,54+w*h*4,0,0,54};
 FILE *out=fopen(name,"wb");assert(out);
 fwrite(&head,14,1,out);fwrite(&bi.bmiHeader,40,1,out);fwrite(bits,4,w*h,out);fclose(out);
 SelectObject(dc,prev);DeleteObject(bitmap);DeleteDC(dc);
}
int main(){
 assert(loadThaiFont(L"C:/Program Files (x86)/Steam/steamapps/common/Cube World/Mods/ThaiMod/font.ttf"));
 State *s=&ui.draft;
 for(int i=0;i<4;i++){s->quests[i].target=20;s->quests[i].progress=17-4*i;}
 ui.cfg.regionUnlock=ui.cfg.enableZones=1;
 s->level=18;s->gold=12560;s->nearSmith=133;s->stones=3;s->cls=2;
 opened=PANEL_FORGE;
 for(int i=0;i<9;i++){
    s->forge[i]=(ForgeItemInfo){.present=i!=7,.rank=forgeHand(i)?7:0,.rarity=i%5,.step=2*(i%5),.cost=temperPrice(7,i%5,0)};
    int id=hitForge(22+i%3*112,110+i/3*118);
    const int want[]={4,0,3,6,1,5,7,2,8};
    assert(id==CMD_FORGE_BASE+want[i]);command(id);assert(ui.forgeIndex==want[i] && pendingForgeSlot==-1);
    int x=20+i%3*112,y=104+i/3*118;
    assert(hitForge(x,y)==id && hitForge(x+103,y+97)==id);
    assert(!hitForge(x+104,y) && !hitForge(x,y+98));
 }
 command(CMD_FORGE_BASE+6);
 assert(hitForge(394,462)==CMD_TEMPER && hitForge(565,505)==CMD_TEMPER);
 assert(hitForge(574,462)==CMD_GUARD && hitForge(745,505)==CMD_GUARD && !hitForge(569,470));
 command(CMD_GUARD);assert(pendingForgeSlot==15);pendingForgeSlot=-1;
 preview("Forge.bmp",PANEL_FORGE);
 s->stones=0;command(CMD_GUARD);assert(pendingForgeSlot==-1);
 s->forge[6].cracked=1;s->forge[6].cost=temperPrice(7,1,1);preview("Repair.bmp",PANEL_FORGE);
 s->gold=0;command(CMD_TEMPER);assert(pendingForgeSlot==-1);
 s->gold=5000;command(CMD_TEMPER);assert(pendingForgeSlot==6);
 s->forge[6].cost=0;s->forge[6].cracked=0;s->forge[6].rank=10;assert(!forgeReady(&ui,0));
 preview("Skills.bmp",PANEL_STATUS);preview("Settings.bmp",PANEL_SETTINGS);preview("Quests.bmp",PANEL_QUESTS);
 s->npcQuestCount=1;s->npcQuestType[0]=NQ_WILD;s->npcQuestStatus[0]=1;s->wildQuest=9;
 wcscpy(s->npcQuestTitle[0],nqTitleFor(NQ_WILD));preview("Journal.bmp",PANEL_QUESTS);
 s->npcQuestCount=2;s->npcQuestType[1]=NQ_WATCH;s->npcQuestStatus[1]=1;s->jobProgress=3;
 wcscpy(s->npcQuestTitle[1],nqTitleFor(NQ_WATCH));preview("Night.bmp",PANEL_QUESTS);
 preview("Intro.bmp",100);preview("Moon.bmp",101);preview("Giant.bmp",102);
 for(int i=0;i<9;i++){char path[32];sprintf(path,"Castle%d.bmp",i);preview(path,110+i);}
 s->npcQuestType[1]=NQ_CASTLE;s->castle=3;wcscpy(s->npcQuestTitle[1],nqTitleFor(NQ_CASTLE));preview("CastleQuest.bmp",PANEL_QUESTS);
 puts("PASS panels, selection, guard, repair, gold, cap and hit targets");
}
