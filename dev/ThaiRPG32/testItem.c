#include "../../src/ItemDetails.c"
#include <assert.h>
int checkFrame(void);
unsigned char paintOverlay(void*a,const void*b,int c,int d,int e,const float*f){return 1;}
int locateItemCard(void*a,int b,float*c){return 0;}
int main(){
 readData(L"itemdata/items-th.tsv");
 int id=match(L"WhiteChocolateBar");assert(id>=0);
 // 1. Word-boundary matching: UI/stat labels must NOT false-match embedded item substrings
 assert(match(L"ความเร็วเดินเรือ")==-1);
 assert(match(L"รัศมีแสง")==-1);
 assert(match(L"เผ่าขวานโลหิต")==-1);
 assert(match(L"อัศวินออบซิเดียน")==-1);
 // 2. Prefix equipment priority & stack count stripping
 assert(match(L"โล่ เหล็ก มีรอยขีดข่วน")==match(L"โล่"));
 assert(match(L"เกราะอก ผ้าไหม ธรรมดา")==match(L"เกราะอก"));
 assert(match(L"บูมเมอแรง ไม้ ธรรมดา")==match(L"บูมเมอแรง"));
 assert(match(L"เห็ด (6)")==match(L"เห็ด"));
 // 3. Opening a single-item tab WITHOUT hovering must NOT falsely trigger a hover
 ItemDetailsText(NULL,L"Items",5,0,0);
 ItemDetailsText(NULL,L"LifePotion",10,0,0);
 assert(resolve()==-1);
 // 4. Hovering the single item (row + tooltip = 2 draws) MUST trigger cleanly
 ItemDetailsText(NULL,L"Items",5,0,0);
 ItemDetailsText(NULL,L"LifePotion",10,100,120);
 ItemDetailsText(NULL,L"LifePotion",10,40,80);
 assert(resolve()==match(L"LifePotion"));
 // 5. Multi-item hover resolution (same coords/widget repeated)
 ItemDetailsText(NULL,L"Pets",4,0,0);
 ItemDetailsText(NULL,L"Croissant",9,0,0);
 ItemDetailsText(NULL,L"WhiteChocolateBar",17,0,0);
 ItemDetailsText(NULL,L"Croissant",9,0,0);
 assert(resolve()==match(L"Croissant"));
 lastHovered=id;keys(NULL,NULL,WM_KEYDOWN,VK_F2,0);assert(manual==id);
 HDC d=CreateCompatibleDC(NULL);BITMAPINFO info={0};unsigned *px;
 info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),CARD_W,-CARD_H,1,32,BI_RGB};
 SelectObject(d,CreateDIBSection(d,&info,DIB_RGB_COLORS,(void**)&px,NULL,0));
 itemCard(d,id);GdiFlush();
 FILE*f=fopen("dev/ThaiRPG32/card.raw","wb");fwrite(px,4,CARD_W*CARD_H,f);fclose(f);
 return checkFrame();
}

