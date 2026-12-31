"""Run the installer's actual directory selection logic on a mock Windows layout."""
from pathlib import Path
import tempfile,subprocess
src=r'''
#include <stddef.h>
#include <stdio.h>
#include <wchar.h>
#include <wctype.h>
#include <assert.h>
#include "configedit.h"
#define N(a) (sizeof(a)/sizeof((a)[0]))
#define MAX_PATH 260
#define _wcsicmp wcscasecmp
typedef unsigned DWORD;
static const wchar_t *first,*second,*last,*cfg,*standard,*near;
static int pick(const wchar_t*s,wchar_t*out){if(!s)return 0;wcscpy(out,s);return 1;}
static int read_reg(const wchar_t*k,const wchar_t*n,wchar_t*out){
    if(!wcscmp(k,L"Software\\VODKA")){assert(!wcscmp(n,L"InstallDir"));return pick(first,out);}
    if(!wcscmp(k,L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\VODKA")){
        assert(!wcscmp(n,L"InstallLocation"));return pick(second,out);}
    assert(!wcscmp(k,L"Software\\VodkaPlayers")&&!wcscmp(n,L"LastFolder"));return pick(last,out);
}
static int configured_core(wchar_t*out){return pick(cfg,out);}
static int local_folder(wchar_t*out){return pick(standard,out);}
static int setup_folder(wchar_t*out){return pick(near,out);}
static DWORD GetFullPathNameW(const wchar_t*s,DWORD n,wchar_t*out,void*u){
    if(wcslen(s)<n)wcscpy(out,s);
    return wcslen(s);
}
static int directory(const wchar_t*s){return !wcsstr(s,L"bad");}
static int regular(const wchar_t*s){
    if(wcsstr(s,L"missing")||wcsstr(s,L"mods\\"))return 0;
    int both=wcsstr(s,L"mixed")!=NULL, fork=wcsstr(s,L"Continued")!=NULL;
    return ((both||fork)&&wcsstr(s,L"\\vodka-continued.exe"))||
           ((both||!fork)&&wcsstr(s,L"\\vodka.exe"));
}
''' 
setup=Path('setup.c').read_text()
src+=setup[setup.index('static int path('):setup.index('static int directory(')]
src+=r'''
#include "locate.h"
int main(void){
    wchar_t d[MAX_PATH];char out[256];
    assert(!detect_root(d)&&!*d);
    near=L"E:\\Portable";assert(detect_root(d)==5);
    standard=L"E:\\Local";assert(detect_root(d)==4&&!wcscmp(d,L"E:\\Local\\VodkaContinued"));
    last=L"D:\\Old";assert(detect_root(d)==3);
    second=L"D:\\Other";first=L"D:\\missing";assert(detect_root(d)==2&&!wcscmp(d,second));
    first=L"E:\\Игры";assert(detect_root(d)==2&&!wcscmp(d,first));
    cfg=L"D:\\My Game\\VodkaPlayers.exe";assert(detect_root(d)==1&&!wcscmp(d,L"D:\\My Game"));
    cfg=L"D:\\bad\\vodka.exe";assert(detect_root(d)==2&&!wcscmp(d,first));
    assert(root_candidate(L"F:\\Custom\\mods\\",d)&&!wcscmp(d,L"F:\\Custom"));
    assert(!root_candidate(L"missing",d)&&!root_candidate(L"Z:\\missing",d));
    assert(!root_candidate(L"\\\\host\\dir",d)&&!root_candidate(L"D:\\path:stream",d));
    const char *json="{\"paths\":{\"larpExe\":\"D:\\\\Игры\\\\vodka.exe\"}}";
    assert(read_path_field(json,"\"larpExe\"",out,sizeof(out))&&!strcmp(out,"D:\\Игры\\vodka.exe"));
    assert(!read_mods(json,out,sizeof(out)));assert(patch_config(json,"test",out,sizeof(out)));
    assert(!root_candidate(L"D:\\mixed",d));
    cfg=L"D:\\Continued\\vodka-continued.exe";
    assert(detect_root(d)==1&&!wcscmp(d,L"D:\\Continued"));
    assert(root_candidate(L"D:\\Continued\\mods",d)&&!wcscmp(d,L"D:\\Continued"));
    assert(runtime_at(d)==VP_CONTINUED&&!wcscmp(core_name(runtime_at(d)),VP_FORK_CORE));
    assert(!wcscmp(launcher_name(runtime_at(d)),VP_FORK_LAUNCHER));
    assert(root_candidate(L"D:\\Game\\vodka.exe",d)&&runtime_at(d)==VP_ORIGINAL);
    assert(!core_leaf(L"vodka-native.exe")&&core_leaf(L"VODKA-CONTINUED.EXE"));
    puts("PASS: original, Continued, mixed and missing cores, matching launcher");
    puts("PASS: real VODKA registry keys, missing/stale/overridden paths, launcher config, remembered/portable/default folder, mods");
}
'''
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'select.c';p.write_text(src)
    subprocess.run(['gcc','-Wall','-Werror','-I.','-fsanitize=undefined',str(p),'-o',d+'/select'],check=True)
    subprocess.run([d+'/select'],check=True)
