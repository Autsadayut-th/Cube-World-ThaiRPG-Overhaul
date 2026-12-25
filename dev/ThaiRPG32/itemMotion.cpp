#include <windows.h>
static BOOL fakePointer(POINT *pt){
 static LONG step=0;
 pt->x=790+((++step*11)%130);pt->y=186;
 return TRUE;
}
#define GetCursorPos fakePointer
#include "../../src/ItemOverlay.cpp"
