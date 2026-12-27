#include "../src/LevelPoints.c"
#include <assert.h>
int main(void){
    for(unsigned hz=30;hz<=120;hz*=2){
        perfFrames=0;
        for(unsigned i=0;i<5*hz;i++)assert(!perfSample(i*1000/hz));
        assert(perfSample(5000)==hz*10);
        assert(!perfSample(12000) && perfFrames==1);
    }
    wchar_t tmp[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"fps",0,diagnostic));
    perfLast=GetTickCount64();
    perfStart=perfLast-5000;
    perfFrames=300;
    perfTick();
    FILE *log=_wfopen(diagnostic,L"rb");
    char line[512];assert(log && fgets(line,sizeof line,log));
    assert(strstr(line,"perf fps=") && strstr(line,"workingMiB=") && strstr(line,"privateMiB="));
    fclose(log);assert(DeleteFileW(diagnostic));
    puts("PASS performance samples 30/60/120 and pause reset");
}
