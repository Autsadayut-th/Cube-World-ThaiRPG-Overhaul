#include "../src/lp/WaypointBook.h"
#include <assert.h>

int main(void){
    wchar_t temp[MAX_PATH],path[MAX_PATH],a[WP_SCOPE_SIZE],b[WP_SCOPE_SIZE],c[WP_SCOPE_SIZE];
    assert(GetTempPathW(MAX_PATH,temp) && GetTempFileNameW(temp,L"wpb",0,path));
    assert(wpScope(a,L"Player1","world_default"));
    assert(wpScope(b,L"Player1","world_2"));
    assert(wpScope(c,L"Player2","world_default"));
    int x=-123,y=409602696,n=0;
    assert(wpAction(L"SAVE  9",&n)==WP_SAVE && n==9);
    assert(wpAction(L"show 1",&n)==WP_SHOW && n==1);
    assert(wpAction(L"delete 0",&n)<0 && wpAction(L"save 10",&n)<0);
    assert(!wpAction(L"home",&n) && !wpAction(L"-10 20",&n));
    for(int i=1;i<=9;i++){
        x=-123-i;
        assert(wpEntry(path,a,WP_SAVE,i,&x,&y));
    }
    assert(!wpEntry(path,b,WP_SHOW,1,&x,&y));
    assert(!wpEntry(path,c,WP_SHOW,1,&x,&y));
    assert(wpEntry(path,a,WP_DELETE,2,&x,&y));
    assert(!wpEntry(path,a,WP_SHOW,2,&x,&y));
    x=y=0;
    assert(wpEntry(path,a,WP_SHOW,1,&x,&y) && x==-124 && y==409602696);
    assert(WritePrivateProfileStringW(a,L"Slot9",L"999999999999,2",path));
    assert(!wpEntry(path,a,WP_SHOW,9,&x,&y));
    assert(DeleteFileW(path));
    puts("PASS waypoint slots, character/world isolation, invalid coordinates and deletion");
}
