"""Run production control flow and legacy migration with in-memory Windows API substitutes."""
import tempfile,subprocess
from pathlib import Path
src=Path(__file__).with_name('setup.c').read_text()
def section(a,b):
    return src[src.index(a):src.index(b,src.index(a))]
mock=r'''
#include <wchar.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#define N(x) (sizeof(x)/sizeof((x)[0]))
#define MB_ICONWARNING 1
#define MB_ICONERROR 2
#define MB_RETRYCANCEL 4
#define MB_ICONQUESTION 8
#define MB_YESNO 16
#define MB_ICONINFORMATION 32
#define IDYES 6
#define IDRETRY 4
#define MAX_PATH 260
#define INVALID_FILE_ATTRIBUTES 0xffffffffu
#define TRUE 1
#define ERROR_FILE_NOT_FOUND 2
#define ERROR_PATH_NOT_FOUND 3
typedef unsigned DWORD;
typedef struct {const wchar_t *path;int vise;} Item;
#include "files.h"
#include "messages.h"
#define load_language(path) ((void)0)
static int luau,blocked,closed,cancel,selected,installed,checked,prompts,changed,plugin,copy,lock,external;
static int asked,yes,launched,no_cfg,missing,launch_error,warned,mode;
static int busy(void){checked++;return blocked&&!closed;}
static int tell(const wchar_t*s,int type){
    if((type&MB_ICONWARNING)&&!(type&MB_RETRYCANCEL))warned++;
    if(type&MB_RETRYCANCEL){
        assert(!selected||changed);prompts++;
        if(cancel)return 0;
        closed=1;return IDRETRY;
    }
    if(type&MB_YESNO){
        if(installed){
            assert(wcsstr(s,L"Запустить VODKA сейчас?"));
            asked++;return yes?IDYES:0;
        }
        assert(selected);if(changed&&!blocked)blocked=1;
        return cancel?0:IDYES;
    }
    return 0;
}
static int getroot(void){assert(checked&&(!blocked||closed));selected++;return 1;}
static int read_config(void){return !no_cfg;}
static int present(const wchar_t *p){return external;}
static void extra_dirs(int x){}
static int regular(const wchar_t *p){return wcsstr(p,L"vodka-launcher.exe")?!missing:!wcsstr(p,L"launcher-config.json")&&!wcsstr(p,L"vodka-portable.txt");}
static int directory(const wchar_t *p){return 1;}
static int GetLastError(void){return ERROR_FILE_NOT_FOUND;}
static DWORD GetFileAttributesW(const wchar_t *p){return (wcsstr(p,L".luau")?luau:plugin)?0:INVALID_FILE_ATTRIBUTES;}
static int CopyFileW(const wchar_t *from,const wchar_t *to,int excl){
    if(wcsstr(to,L".bak")){assert((plugin||luau)&&excl);copy=1;return 1;}
    if(wcsstr(to,L".luau")){assert(copy&&excl);luau=1;return 1;}
    assert(!plugin&&copy&&excl);plugin=1;return 1;
}
static int DeleteFileW(const wchar_t *p){assert(copy);if(lock)return 0;if(wcsstr(p,L".luau"))luau=0;else plugin=0;return 1;}
''' +section('typedef struct {wchar_t file','static const wchar_t *title')+section('static int path(','static int directory(')+section('static int revert(','static void mods_folder(')+r'''
static int install(int cfg){assert(selected&&(!blocked||closed)&&cfg==!no_cfg);installed++;return retire_old();}
typedef struct {int cb;} STARTUPINFOW;
typedef struct {int hThread,hProcess;} PROCESS_INFORMATION;
#define FALSE 0
static int local_folder(wchar_t *a){return 0;}
static int read_reg(const wchar_t *a,const wchar_t *b,wchar_t *c){return 0;}
static int CloseHandle(int h){return 1;}
static int CreateProcessW(wchar_t *file,wchar_t *cmd,void *a,void*b,int inherit,int flags,void*c,wchar_t *base,STARTUPINFOW*si,PROCESS_INFORMATION*pi){
    assert(asked==1&&installed==1&&yes&&!inherit&&!wcscmp(base,dir));
    assert(!wcscmp(file,L"D:\\Путь Test\\vodka-launcher.exe"));
    assert(!wcscmp(cmd,L"\"D:\\Путь Test\\vodka-launcher.exe\""));
    launched++;return !launch_error;
}
''' +section('static int start_launcher(','int WINAPI WinMain')+r'''
static void reset(void){
    asked=yes=launched=no_cfg=missing=launch_error=warned=mode=0;exe[0]=luau=0;blocked=closed=cancel=selected=installed=checked=prompts=changed=plugin=copy=lock=external=done=0;
    wcscpy(dir,L"D:\\Путь Test");wcscpy(backup,L"D:\\backup");
}
int main(void){
    reset();blocked=cancel=1;assert(!setup()&&!selected&&!installed&&prompts==1);
    reset();blocked=1;assert(!setup()&&selected==1&&installed==1&&prompts==1);
    reset();changed=1;assert(!setup()&&selected==1&&installed==1&&prompts==1);
    reset();plugin=cancel=1;assert(!setup()&&plugin&&!installed&&!copy&&!asked&&!launched);
    reset();plugin=external=1;assert(!setup()&&installed==1&&!plugin&&copy&&done==1);
    assert(revert()&&plugin&&done==0);
    reset();luau=1;assert(!setup()&&!luau&&done==1&&revert()&&luau);
    reset();lock=plugin=1;assert(setup()==1&&plugin&&copy&&done==0&&!asked&&!launched);
    reset();plugin=0;assert(!setup()&&installed==1&&done==0);
    assert(asked==1&&!launched);
    reset();yes=1;assert(!setup()&&asked==1&&launched==1&&!warned);
    reset();no_cfg=yes=1;assert(!setup()&&asked==1&&launched==1&&!warned);
    reset();missing=yes=1;assert(!setup()&&asked==1&&!launched&&warned);
    reset();launch_error=yes=1;assert(!setup()&&launched==1&&warned);
    puts("PASS: post-install Yes/No, launcher only without --play, config fallback, quoted Unicode path, missing launcher, failed launch");
    puts("PASS: process precheck / retry / cancel, concurrent launch, legacy DLL + old Luau retirement and rollback, locked file, foreign loader");
}
'''
with tempfile.TemporaryDirectory() as t:
    p=Path(t)/'check.c';p.write_text(mock)
    subprocess.run(['gcc','-Wall','-Werror','-I',str(Path(__file__).resolve().parent),'-fsanitize=undefined',str(p),'-o',t+'/check'],check=True)
    subprocess.run([t+'/check'],check=True)
