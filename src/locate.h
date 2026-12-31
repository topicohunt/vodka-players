#include "runtime.h"
static Runtime runtime_at(const wchar_t *base){
    wchar_t a[MAX_PATH],b[MAX_PATH];
    return runtime_for(path(a,base,VP_CORE)&&regular(a),path(b,base,VP_FORK_CORE)&&regular(b));
}
/* Validate the actual core before suggesting a path, including stale registry entries. */
static int root_candidate(const wchar_t *s,wchar_t *out){
    if(!s||!s[0]||s[1]!=':'||(s[2]!='\\'&&s[2]!='/')||wcschr(s+2,':'))return 0;
    wchar_t full[MAX_PATH];
    DWORD n=GetFullPathNameW(s,MAX_PATH,full,NULL);
    if(!n||n>=MAX_PATH)return 0;
    while(n>3&&full[n-1]=='\\')full[--n]=0;
    wchar_t *part=wcsrchr(full,'\\');
    if(part&&(core_leaf(part+1)||!_wcsicmp(part+1,L"VodkaPlayers.exe")||
       (!_wcsicmp(part+1,L"mods")&&!runtime_at(full)))) *part=0;
    if(wcslen(full)<3||wcslen(full)>182||!directory(full)||!runtime_at(full))return 0;
    wcscpy(out,full);return 1;
}
static int detect_root(wchar_t *out){
    wchar_t buf[MAX_PATH],app[MAX_PATH];
    if(configured_core(buf)&&root_candidate(buf,out))return 1;
    static const wchar_t *keys[][2]={
        {L"Software\\VODKA",L"InstallDir"},
        {L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\VODKA",L"InstallLocation"},
        {L"Software\\VodkaPlayers",L"LastFolder"}
    };
    for(unsigned i=0;i<N(keys);i++){
        if(read_reg(keys[i][0],keys[i][1],buf)&&root_candidate(buf,out))return i==2?3:2;
    }
    if(local_folder(app)){
        if(path(buf,app,L"VodkaContinued")&&root_candidate(buf,out)&&runtime_at(out)==VP_CONTINUED)return 4;
        if(path(buf,app,L"VODKA")&&root_candidate(buf,out))return 4;
    }
    if(setup_folder(buf)&&root_candidate(buf,out))return 5;
    *out=0;return 0;
}
