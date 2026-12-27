#include "../src/lp/ModernControls.h"
#include <stdio.h>
#include <assert.h>
int main(){
 for(int i=0;i<6;i++){
    skillOrder=i;
    for(int j=0;j<3;j++){
       assert(wcschr(L"ZXC",modernKey(j)) && modernTag(j)[1]==modernKey(j));
       assert(modernKey(j)!=modernKey((j+1)%3));
    }
 }
 for(int ms=1;ms<=400;ms++){
    assert(!shiftEvent(&gesture,0,1,1));
    assert(!shiftEvent(&gesture,ms,1,1));
    assert(gesture.sprint==(ms>=(int)shiftHoldMs));
    assert(shiftEvent(&gesture,ms,0,1)==(ms<(int)shiftHoldMs));
    assert(!shiftEvent(&gesture,ms+10,0,1) && !gesture.sprint);
    shiftEvent(&gesture,0,1,1);shiftEvent(&gesture,ms/2,1,0);
    assert(!shiftEvent(&gesture,ms,0,1));
 }
 puts("PASS 400 tap/hold lengths, cancellation and 6 skill orders");
}
