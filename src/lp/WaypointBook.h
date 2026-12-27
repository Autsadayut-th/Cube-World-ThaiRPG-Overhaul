#pragma once
#include <windows.h>
#include <wchar.h>
#include <stdio.h>
#include <errno.h>

enum { WP_SCOPE_SIZE=160, WP_SAVE=1, WP_SHOW, WP_DELETE };

static int wpScope(wchar_t *out,const wchar_t *character,const char *world){
    wchar_t id[64];
    out[0]=0;
    if(!*character || !*world ||
       !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,world,-1,id,64))return 0;
    return swprintf(out,WP_SCOPE_SIZE,L"Waypoints.%u.%ls.%ls",
                    (unsigned)wcslen(character),character,id)>0;
}

// 0 leaves existing /wp subcommands untouched. -1 indicates a bad slot.
static int wpAction(const wchar_t *arg,int *slot){
    const wchar_t *verbs[]={L"save",L"show",L"delete"};
    for(int i=0;i<3;i++){
        size_t n=wcslen(verbs[i]);
        if(_wcsnicmp(arg,verbs[i],n))continue;
        if(arg[n]!=L' ')return -1;
        arg+=n;
        while(*arg==L' ')arg++;
        if(*arg<L'1' || *arg>L'9' || arg[1])return -1;
        *slot=*arg-L'0';
        return i+1;
    }
    return 0;
}

static int wpEntry(const wchar_t *path,const wchar_t *scope,int action,int slot,int *x,int *y){
    if(!*path || !*scope || slot<1 || slot>9)return 0;
    wchar_t key[8],value[48];
    swprintf(key,8,L"Slot%d",slot);
    if(action==WP_SAVE){
        swprintf(value,48,L"%d,%d",*x,*y);
        return WritePrivateProfileStringW(scope,key,value,path);
    }
    DWORD len=GetPrivateProfileStringW(scope,key,L"",value,48,path);
    if(!len)return 0;
    if(action==WP_DELETE)return WritePrivateProfileStringW(scope,key,NULL,path);
    if(action!=WP_SHOW || len>=47)return 0;
    wchar_t *end;
    errno=0;
    long a=wcstol(value,&end,10);
    if(errno || end==value || *end!=L',')return 0;
    wchar_t *second=end+1;
    long b=wcstol(second,&end,10);
    if(errno || end==second || *end)return 0;
    *x=(int)a;*y=(int)b;
    return 1;
}
