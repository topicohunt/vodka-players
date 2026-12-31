"""Feed Continued's Windows launcher layout to the actual setup configuration code."""
from pathlib import Path
import tempfile, subprocess
source = Path("setup.c").read_text()
def section(start, end):
    return source[source.index(start):source.index(end, source.index(start))]
test = r'''
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <wchar.h>
#include "configedit.h"
#define _wcsicmp wcscasecmp
#include "runtime.h"
#define MAX_PATH 260
#define CP_UTF8 65001
#define MB_ERR_INVALID_CHARS 8
#define WC_ERR_INVALID_CHARS 128
#define CSIDL_APPDATA 26
#define FAILED(v) ((v)<0)
typedef unsigned DWORD;
static wchar_t dir[MAX_PATH]=L"D:\\VC",exe[MAX_PATH]=L"D:\\VC\\VodkaPlayers.exe",config[MAX_PATH];
static char original[4096],edited[8192];
static Runtime runtime=VP_CONTINUED;
static int portable,legacy;
static int present(const wchar_t *s){return portable;}
static int regular(const wchar_t *s){return s[0]!='F'||legacy;}
static int load_json(const wchar_t *s){return 1;}
static int SHGetFolderPathW(void *a,int b,void *c,int d,wchar_t *out){wcscpy(out,L"C:\\Roaming");return 0;}
static int MultiByteToWideChar(int cp,int f,const char *s,int n,wchar_t *o,int cap){
    return mbstowcs(o,s,cap)<(size_t)cap;
}
static int WideCharToMultiByte(int cp,int f,const wchar_t *s,int n,char *o,int cap,void *a,void *b){
    return wcstombs(o,s,cap)<(size_t)cap;
}
static DWORD GetFullPathNameW(const wchar_t *s,DWORD n,wchar_t *out,void *p){
    if(wcslen(s)<n)wcscpy(out,s);
    return wcslen(s);
}
''' + section('static int path(', 'static int directory(') + section('static int matching_core(', 'static int prepare_dirs(') + r'''
int main(void){
    char mods[128];assert(!read_mods("{}",mods,sizeof(mods)));
    const char *normal="{\"launch\":{\"renderer\":\"normal\"},\"paths\":{\"larpExe\":\"D:\\\\VC\\\\vodka-continued.exe\",\"dataDir\":\"E:\\\\Keep\"},\"profiles\":{\"Other\":{\"launch\":{\"renderer\":\"native\"}}}}";
    strcpy(original,normal);
    assert(read_config()==1);
    assert(!wcscmp(config,L"C:\\Roaming\\app.skuza.vodka\\launcher-config.json"));
    assert(strstr(edited,"D:\\\\VC\\\\VodkaPlayers.exe")&&strstr(edited,"E:\\\\Keep")&&strstr(edited,"\"renderer\":\"native\""));
    strcpy(original,edited);
    legacy=1;
    assert(read_config()==1&&!strcmp(edited,original)&&config[0]=='F');
    portable=1;
    assert(read_config()==1&&!wcscmp(config,L"D:\\VC\\launcher-config.json"));
    strcpy(original,normal);
    memcpy(strstr(original,"normal"),"native",6);
    assert(read_config()==-1);
    strcpy(original,"{\"paths\":{\"larpExe\":\"D:\\\\VC\\\\vodka-continued.exe\"}}");
    assert(read_config()==-1);
    strcpy(original,normal);
    original[0]='?';
    assert(!read_config());
    strcpy(original,normal);
    strstr(original,"D:")[0]='Z';
    assert(!read_config());
    strcpy(original,normal);
    runtime=VP_ORIGINAL;
    assert(!read_config());
    strcpy(original,"{\"paths\":{\"larpExe\":\"D:\\\\VC\\\\vodka.exe\"}}");
    assert(read_config()==1);
    puts("PASS: Continued 1.1.5 Legacy, Native refusal, idempotent install, portable/legacy/roaming and mismatched paths");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/"continued.c"
    path.write_text(test)
    subprocess.run(["gcc","-Wall","-Werror","-fsanitize=undefined","-I.",str(path),"-o",tmp+"/check"],check=True)
    subprocess.run([tmp+"/check"],check=True)
