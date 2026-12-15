"""Compile the selection and restart flow from players.c with stub Windows functions on Linux."""
from pathlib import Path
import tempfile,subprocess
here=Path(__file__).resolve().parent
c=(here/'players.c').read_text()
def part(start,end):
    return c[c.index(start):c.index(end,c.index(start))]
mock=r'''
#include <stdio.h>
#include <assert.h>
#include <wchar.h>
#define _wcsnicmp wcsncasecmp
#define _wcsicmp wcscasecmp
#include "logic.h"
#define TRUE 1
#define FALSE 0
#define PATH_CAP 32768
#define INVALID_FILE_ATTRIBUTES 0xffffffffu
#define FILE_ATTRIBUTE_REPARSE_POINT 1024
#define FILE_ATTRIBUTE_DIRECTORY 16
#define ERROR_FILE_NOT_FOUND 2
#define ERROR_PATH_NOT_FOUND 3
#define ERROR_ALREADY_EXISTS 183
#define WAIT_TIMEOUT 258
#define WAIT_OBJECT_0 0
#define MAXDWORD 0xffffffffu
#define INFINITE MAXDWORD
#define WM_CLOSE 16
#define JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE 2
typedef int BOOL,HWND;typedef unsigned DWORD;typedef void* HANDLE;
typedef struct {DWORD dwProcessId;HANDLE hProcess,hThread;} PROCESS_INFORMATION;
typedef struct {struct {int LimitFlags;} BasicLimitInformation;} JOBOBJECT_EXTENDED_LIMIT_INFORMATION;
static wchar_t selected[PATH_CAP],path[PATH_CAP],data[PATH_CAP]=L"C:\\Игры и тесты\\data",curdata[PATH_CAP],curkeys[PATH_CAP];
static int posted,timeout,missing,copy,alive,incorrect,starts[4],nstarts,crash,loop,errcount;
static int warn(const wchar_t *s){errcount++;return 1;}
static DWORD GetFileAttributesW(const wchar_t *p){
    if(wcsstr(p,L"VodkaPlayer2")&&missing)return FILE_ATTRIBUTE_REPARSE_POINT;
    if(wcsstr(p,L"VodkaPlayer2")&&wcsstr(p,L".ini")&&copy<2)return INVALID_FILE_ATTRIBUTES;
    return wcsstr(p,L".ini")?0:FILE_ATTRIBUTE_DIRECTORY;
}
static DWORD GetLastError(void){return ERROR_FILE_NOT_FOUND;}
static BOOL CopyFileW(const wchar_t *a,const wchar_t *b,BOOL exclusive){assert(exclusive && wcsstr(a,L".ini")&&wcsstr(b,L"VodkaPlayer2")&&wcsstr(b,L".ini"));copy++;return TRUE;}
#define CreateDirectoryW(a,b) 1
static int SetEnvironmentVariableW(const wchar_t*k,const wchar_t*v){wcscpy(wcsstr(k,L"DATA")?curdata:curkeys,v?v:L"");return TRUE;}
#define GetForegroundWindow() 1
#define belongs(a,b) (!incorrect)
static int PostMessageW(HWND w,int m,int a,int b){assert(w==1&&m==WM_CLOSE&&alive);posted++;if(!timeout)alive=0;return TRUE;}
#define WaitForSingleObject(h,t) (alive?WAIT_TIMEOUT:WAIT_OBJECT_0)
#define CreateJobObjectW(a,b) ((void*)1)
#define SetInformationJobObject(a,b,c,d) TRUE
#define CloseHandle(a) ((void)0)
#define GetExitCodeProcess(h,r) (*(r)=crash)
#define job_count(h) 0
#define Sleep(x) ((void)0)
'''
mock+=part('static BOOL join','static BOOL oldmod')+part('static BOOL prepare','static BOOL start_core')
mock+=r'''
#include "guard.h"
#define init_bridge(x) 1
#define log_menu() ((void)0)
#define vp_note(s) ((void)0)
#define direrror L"error"
#define clear_bridge() ((void)0)
#define GetTickCount() 0
#define icon_poll(a,b) 0
#define title_poll(a,b,c) ((void)(c),0)
static int requested;
static int ticket(void){if(requested)return requested;return wcsstr(curdata,L"VodkaPlayer2")?1:2;}

static void denied(const char *s){alive=0;errcount++;}
#undef WaitForSingleObject
static DWORD waitfn(int t){
 if((t==25||t==15)&&!loop){alive=0;return WAIT_OBJECT_0;}
 if(t==25||t==15)loop--;
 return alive?WAIT_TIMEOUT:WAIT_OBJECT_0;
}
#define WaitForSingleObject(h,t) waitfn(t)
'''
mock+=(here/'bridge.h').read_text().split('static int monitor(',1)[1].join(['static int monitor(',''])
mock+=r'''
static int preview,registry_writes;
static DWORD value;
static wchar_t subkey[128];
static int reg_read(const wchar_t*k,DWORD*v){if(wcscmp(subkey,k))return 2;*v=value;return 0;}
static int reg_write(const wchar_t*k,DWORD id){assert(id==starts[nstarts-1]);wcscpy(subkey,k);value=id;registry_writes++;return 0;}
#define HKEY_CURRENT_USER 0
#define ERROR_SUCCESS 0
#define REG_DWORD 0
#define RegGetValueW(h,p,k,r,t,v,n) reg_read(k,v)
#define RegSetKeyValueW(h,p,k,r,v,n) reg_write(k,*(DWORD*)v)
'''
mock+=(here/'persist.h').read_text().split('static const wchar_t *recent_value',1)[1].join(['static const wchar_t *recent_value',''])
mock+=r'''
static int start_core(PROCESS_INFORMATION *p,HANDLE job){
    assert(!alive);alive=1;
    int a=wcsstr(curdata,L"VodkaPlayer5")?5:wcsstr(curdata,L"VodkaPlayer3")?3:wcsstr(curdata,L"VodkaPlayer2")?2:1;
    assert(a==(wcsstr(curkeys,L"VodkaPlayer5")?5:wcsstr(curkeys,L"VodkaPlayer3")?3:wcsstr(curkeys,L"VodkaPlayer2")?2:1));assert(nstarts<4);
    starts[nstarts++]=a;return 1;
}
'''
mock+=part('static int launch','int WINAPI WinMain')
mock+=r'''
int main(){
    defaults(); wchar_t b[2048];
    wchar_t *a[]={L"test",L"run",L"x",L"--execute",L"--"};
    assert(game_command(5,a));a[1]=L"nvprofile";assert(!game_command(5,a));a[1]=L"prepare-shaders";assert(!game_command(5,a));
    a[1]=L"run";a[2]=L"--";assert(!game_command(5,a));
    assert(!wcscmp(argtail(L"\"C:\\Мои игры\\vp.exe\" run \"x y\" --execute"),L" run \"x y\" --execute"));
    assert(target_path(L"D:\\",2,b,2048)&&!wcscmp(b,L"D:\\VodkaPlayer2"));
    assert(!target_path(L"D:\\data\\VodkaPlayer2\\",2,b,2048));
    assert(!target_path(L"bad",1,b,2048));assert(target_path(data,3,b,2048)&&wcsstr(b,L"VodkaPlayer3"));assert(!target_path(data,129,b,2048));
    assert(!target_path(data,2,b,5));
    wcscpy(original_keys,L"D:\\Game\\bindings.ini");
    PROCESS_INFORMATION pi={0};alive=1;
    assert(!version_name(L"v31.new") && version_name(L"v31") && !version_name(L"v0"));
    const wchar_t *slot=L"SARC0001~f3a9b5e1a0576e49";
    unsigned char man[]={8,0,0,0,'S','A','R','C','0','0','0','1',0,0,0,0,1,0,0,0,'a'};
    assert(manifest_ok(man,sizeof(man),slot,1));
    assert(!manifest_ok(man,sizeof(man)-1,slot,1));
    assert(!manifest_ok(man,sizeof(man),slot,2));
    assert(!slot_name(L"SETTINGS") && !slot_name(L"SARC0001~0123456789abcdef"));
    loop=1;alive=1;incorrect=1;assert(!monitor(&pi,1)&&!posted);incorrect=0;
    loop=1;alive=1;missing=1;assert(!monitor(&pi,1)&&!posted);missing=0;

    loop=1;alive=1;timeout=1;assert(!monitor(&pi,1)&&posted==1&&copy==2);
    timeout=0;alive=0;posted=0;loop=2;
    assert(!launch(1));assert(nstarts==3&&starts[0]==1&&starts[1]==2&&starts[2]==1);
    assert(copy==2 && posted==2 && !alive);assert(recent_profile()==1&&registry_writes==3);
    assert(!wcscmp(curkeys,original_keys)&&!wcscmp(curdata,data));
    nstarts=0;loop=1;crash=9;assert(launch(2)==9);assert(nstarts==1&&starts[0]==2);
    Catalog next;assert(!change(&next,ADD,3,L"Иван"));book=next;
    assert(!change(&next,HIDE,2,L""));book=next;
    requested=3;loop=1;crash=0;posted=0;nstarts=0;
    assert(!launch(1));assert(nstarts==2&&starts[0]==1&&starts[1]==3&&posted==1);
    assert(wcsstr(curkeys,L"VodkaPlayer3")&&wcsstr(curdata,L"VodkaPlayer3"));
    requested=2;loop=1;posted=0;nstarts=0;assert(!launch(3));assert(nstarts==1&&!posted);
    assert(recent_profile()==3);
    int prior=registry_writes;preview=1;remember_profile(1);assert(registry_writes==prior);preview=0;
    assert(recent_profile()==3);
    assert(!change(&next,RENAME,3,L"Гость"));book=next;
    assert(recent_profile()==3&&index_of(recent_profile())==1);
    assert(!change(&next,HIDE,3,L""));book=next;
    assert(recent_profile()==1);
    assert(!change(&next,RECOVER,3,L""));book=next;
    assert(!change(&next,ADD,4,L"New"));book=next;
    assert(!change(&next,ADD,5,L"Last"));book=next;
    requested=5;loop=1;posted=0;nstarts=0;assert(!launch(1));assert(recent_profile()==5);
    assert(index_of(recent_profile())/3==1);
    data[3]='X';assert(recent_profile()==1);
    puts("PASS: preselect real last ID after switch, rename, archived fallback, preview, page 2 and a separate data folder");
    puts("PASS: direct switch with no save check, profiles 1/2/3, archives, focus, errors, close timeout");
}
'''
with tempfile.TemporaryDirectory() as d:
    src=Path(d)/'check.c'
    src.write_text(mock)
    subprocess.run(['gcc','-I',str(here),'-fsanitize=undefined',str(src),'-o',d+'/model'],check=True)
    subprocess.run([d+'/model'],check=True)
