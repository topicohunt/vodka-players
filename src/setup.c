/* VodkaPlayers offline installer for the original and Continued Windows launchers. */
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <wchar.h>
#include "configedit.h"
#include "language.h"
#include "runtime.h"
#define N(a) (sizeof(a)/sizeof((a)[0]))
typedef struct {const wchar_t *path;int vise;} Item;
#include "files.h"
typedef struct {wchar_t file[MAX_PATH],backup[MAX_PATH];int saved;} Entry;
static Runtime runtime;
static int keep_vise;
static Entry journal[64];static unsigned done;
static wchar_t dir[MAX_PATH],config[MAX_PATH],backup[MAX_PATH],exe[MAX_PATH],message[2048],file[MAX_PATH];
static const wchar_t *title=L"VODKA  /  Players 1.1-rc.1";
static char original[1024*1024],edited[sizeof(original)+4096];
static int tell(const wchar_t *s,UINT flags){return MessageBoxW(NULL,s,title,flags|MB_SETFOREGROUND);}
static int path(wchar_t *out,const wchar_t *base,const wchar_t *leaf){
    if(wcslen(base)+wcslen(leaf)+2>=MAX_PATH)return 0;
    wcscpy(out,base);if(*base&&base[wcslen(base)-1]!='\\')wcscat(out,L"\\");wcscat(out,leaf);return 1;
}
static int directory(const wchar_t *p){
    DWORD a=GetFileAttributesW(p);return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY)&&!(a&FILE_ATTRIBUTE_REPARSE_POINT);
}
static int regular(const wchar_t *p){
    DWORD a=GetFileAttributesW(p);return a!=INVALID_FILE_ATTRIBUTES&&!(a&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));
}
static int present(const wchar_t *s){wchar_t q[MAX_PATH];return path(q,dir,s)&&regular(q);}
static int busy(void){
    HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(h==INVALID_HANDLE_VALUE)return 1;
    PROCESSENTRY32W e={0};e.dwSize=sizeof(e);int running=0;
    if(!Process32FirstW(h,&e)){CloseHandle(h);return 1;}
    do{
        if(!_wcsicmp(e.szExeFile,L"game_scarlett_master.exe")||core_leaf(e.szExeFile)||
           !_wcsicmp(e.szExeFile,VP_LAUNCHER)||!_wcsicmp(e.szExeFile,VP_FORK_LAUNCHER)||
           !_wcsicmp(e.szExeFile,L"vodka-native.exe")||!_wcsicmp(e.szExeFile,L"VodkaPlayers.exe")){running=1;break;}
    }while(Process32NextW(h,&e));
    CloseHandle(h);return running;
}
static int read_reg(const wchar_t *key,const wchar_t *name,wchar_t *out){
    DWORD size=MAX_PATH*sizeof(wchar_t);
    return RegGetValueW(HKEY_CURRENT_USER,key,name,RRF_RT_REG_SZ|RRF_RT_REG_EXPAND_SZ,NULL,out,&size)==ERROR_SUCCESS;
}
static int local_folder(wchar_t *out){return SUCCEEDED(SHGetFolderPathW(NULL,CSIDL_LOCAL_APPDATA,NULL,0,out));}
static int setup_folder(wchar_t *out){
    DWORD n=GetModuleFileNameW(NULL,out,MAX_PATH);
    if(!n||n>=MAX_PATH)return 0;
    wchar_t *p=wcsrchr(out,L'\\');if(!p)return 0;
    *p=0;return 1;
}
static int load_json(const wchar_t *name){
    if(!regular(name))return 0;
    HANDLE h=CreateFileW(name,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE)return 0;
    DWORD hi=0,size=GetFileSize(h,&hi),got;
    int ok=!hi&&size>0&&size<sizeof(original)&&ReadFile(h,original,size,&got,NULL)&&got==size;
    CloseHandle(h);if(!ok)return 0;original[size]=0;
    return strlen(original)==size;
}
static int configured_core(wchar_t *out){
    wchar_t app[MAX_PATH],name[MAX_PATH];char u8[MAX_PATH*4];
    if(regular(L"F:\\UserData\\larp-launcher\\launcher-config.json"))
        wcscpy(name,L"F:\\UserData\\larp-launcher\\launcher-config.json");
    else if(FAILED(SHGetFolderPathW(NULL,CSIDL_APPDATA,NULL,0,app))||
        !path(name,app,L"app.skuza.vodka\\launcher-config.json"))return 0;
    return load_json(name)&&read_path_field(original,"\"larpExe\"",u8,sizeof(u8))&&
        MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,u8,-1,out,MAX_PATH);
}
#include "locate.h"
static int CALLBACK browse_start(HWND w,UINT msg,LPARAM a,LPARAM b){
    (void)a;if(msg==BFFM_INITIALIZED&&b)SendMessageW(w,BFFM_SETSELECTIONW,TRUE,b);
    return 0;
}
static INT_PTR CALLBACK folder_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    wchar_t pathbuf[MAX_PATH]={0};
    if(msg==WM_INITDIALOG){
        (void)lp;
        SetDlgItemTextW(w,103,TX(browse));SetDlgItemTextW(w,104,TX(core));
        SetDlgItemTextW(w,IDOK,TX(next));SetDlgItemTextW(w,IDCANCEL,TX(cancel));
        SendDlgItemMessageW(w,102,EM_SETLIMITTEXT,MAX_PATH-1,0);
        SetDlgItemTextW(w,102,dir);
        SetDlgItemTextW(w,101,TX(folder));
        SetFocus(GetDlgItem(w,*dir?IDOK:102));return FALSE;
    }
    if(msg==WM_CLOSE){EndDialog(w,0);return TRUE;}
    if(msg!=WM_COMMAND)return FALSE;
    if(LOWORD(wp)==IDCANCEL){EndDialog(w,0);return TRUE;}
    if(LOWORD(wp)==102&&HIWORD(wp)==EN_CHANGE){
        SetDlgItemTextW(w,101,TX(folder));return TRUE;
    }
    if(LOWORD(wp)!=103&&LOWORD(wp)!=IDOK)return FALSE;
    GetDlgItemTextW(w,102,pathbuf,MAX_PATH);
    if(LOWORD(wp)==103){
        wchar_t display[MAX_PATH],selected[MAX_PATH];
        BROWSEINFOW b={0};b.hwndOwner=w;b.pszDisplayName=display;
        b.lpszTitle=TX(core);
        b.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE|BIF_EDITBOX;
        b.lpfn=browse_start;b.lParam=(LPARAM)pathbuf;
        PIDLIST_ABSOLUTE pid=SHBrowseForFolderW(&b);
        if(pid){
            if(SHGetPathFromIDListW(pid,selected))SetDlgItemTextW(w,102,selected);
            CoTaskMemFree(pid);
        }
        return TRUE;
    }
    if(root_candidate(pathbuf,dir)&&path(exe,dir,L"VodkaPlayers.exe"))EndDialog(w,1);
    else{
        SetDlgItemTextW(w,104,TX(core));
        SetFocus(GetDlgItem(w,102));
    }
    return TRUE;
}
static int getroot(void){
    int source=detect_root(dir);load_language(dir);
    return (int)DialogBoxParamW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(21),NULL,folder_proc,source);
}
/* Both launchers use app.skuza.vodka. A shared JSON may belong to another
   installation. Only patch a path that points to the exact selected folder. */
static int matching_core(const char *json){
    char old[MAX_PATH*4];wchar_t wide[MAX_PATH],absolute[MAX_PATH],wanted[MAX_PATH];
    if(!read_path_field(json,"\"larpExe\"",old,sizeof(old))||
       !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,old,-1,wide,MAX_PATH)||
       wide[1]!=':'||(wide[2]!='\\'&&wide[2]!='/'))return 0;
    DWORD length=GetFullPathNameW(wide,MAX_PATH,absolute,NULL);
    return length&&length<MAX_PATH&&path(wanted,dir,core_name(runtime))&&
        (!_wcsicmp(wanted,absolute)||!_wcsicmp(exe,absolute));
}
static int read_config(void){
    wchar_t app[MAX_PATH];char u8[MAX_PATH*4];
    if(present(L"launcher-config.json")||present(L"vodka-portable.txt")){
        if(!path(config,dir,L"launcher-config.json"))return 0;
    }else if(regular(L"F:\\UserData\\larp-launcher\\launcher-config.json"))
        wcscpy(config,L"F:\\UserData\\larp-launcher\\launcher-config.json");
    else if(FAILED(SHGetFolderPathW(NULL,CSIDL_APPDATA,NULL,0,app))||
        !path(config,app,L"app.skuza.vodka\\launcher-config.json"))return 0;
    if(!regular(config)||wcslen(config)>230||
       !WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,exe,-1,u8,sizeof(u8),NULL,NULL))return 0;
    if(!load_json(config)||!patch_config(original,u8,edited,sizeof(edited))||!matching_core(original))return 0;
    if(runtime==VP_CONTINUED&&!legacy_renderer(original))return -1;
    return 1;
}
static int prepare_dirs(const wchar_t *rel){
    wchar_t copy[MAX_PATH],part[MAX_PATH];wcscpy(copy,rel);
    for(wchar_t *q=copy;*q;q++)if(*q=='\\'){
        *q=0;
        if(!path(part,dir,copy))return 0;
        if(!CreateDirectoryW(part,NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return 0;
        if(!directory(part))return 0;
        *q='\\';
    }
    return 1;
}
static int store_file(const wchar_t *dst,const void *buf,DWORD len,int replace){
    if(done>=N(journal)||!len||wcslen(dst)>235)return 0;
    Entry *e=&journal[done];
    wcscpy(e->file,dst);
    e->saved=GetFileAttributesW(dst)!=INVALID_FILE_ATTRIBUTES;
    if(e->saved&&!regular(dst))return 0;
    if(e->saved&&!replace)return 1;
    if(e->saved){
        wchar_t bn[68];swprintf(bn,N(bn),L"%02u-%ls",done,wcsrchr(dst,'\\')+1);
        if(!path(e->backup,backup,bn)||!CopyFileW(dst,e->backup,TRUE))return 0;
    }
    wchar_t tmp[MAX_PATH];swprintf(tmp,N(tmp),L"%ls.%08lx.tmp",dst,GetCurrentProcessId());
    HANDLE h=CreateFileW(tmp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE)return 0;
    DWORD sent=0;BOOL ok=WriteFile(h,buf,len,&sent,NULL)&&sent==len&&FlushFileBuffers(h);CloseHandle(h);
    if(ok)ok=MoveFileExW(tmp,dst,MOVEFILE_WRITE_THROUGH|(e->saved?MOVEFILE_REPLACE_EXISTING:0));
    if(!ok){DeleteFileW(tmp);return 0;}
    done++;return 1;
}
static int revert(void){
    int ok=1;
    while(done){
        Entry *e=&journal[--done];
        if(e->saved){if(!CopyFileW(e->backup,e->file,e->saved==2))ok=0;}
        else if(!DeleteFileW(e->file))ok=0;
    }
    return ok;
}
/* The obsolete native plugin is no longer loaded. Move it out of the scan
   directory and include that move in the same journal as the file updates. */
static wchar_t other[MAX_PATH],inherited[MAX_PATH];
static int move_previous(const wchar_t *folder,const wchar_t *leaf,const wchar_t *backup_name){
    if(!*folder)return 1;
    if(!path(file,folder,leaf))return 0;
    DWORD attr=GetFileAttributesW(file);
    if(attr==INVALID_FILE_ATTRIBUTES){
        DWORD error=GetLastError();
        return error==ERROR_FILE_NOT_FOUND||error==ERROR_PATH_NOT_FOUND;
    }
    if(!directory(folder)||!regular(file)||done>=N(journal))return 0;
    Entry *e=&journal[done];
    if(!path(e->backup,backup,backup_name))return 0;
    wcscpy(e->file,file);e->saved=2;
    if(!CopyFileW(file,e->backup,TRUE)||!DeleteFileW(file))return 0;
    done++;return 1;
}
static int move_legacy(const wchar_t *folder,const wchar_t *backup_name){
    return move_previous(folder,L"VodkaPlayers.dll",backup_name);
}
static int retire_old(void){
    wchar_t standard[MAX_PATH],scripts[MAX_PATH];
    return path(standard,dir,L"mods")&&move_legacy(standard,L"mods-VodkaPlayers.dll.bak")
        &&move_legacy(other,L"custom-VodkaPlayers.dll.bak")
        &&move_legacy(inherited,L"env-VodkaPlayers.dll.bak")
        &&path(scripts,dir,L"scripts")&&move_previous(scripts,L"vodka_players.luau",L"vodka_players.luau.bak");
}
static void mods_folder(const wchar_t *s,wchar_t *out){
    if(!s||!s[0]||s[1]!=':'||(s[2]!='\\'&&s[2]!='/')||wcschr(s+2,':'))return;
    wchar_t full[MAX_PATH];
    DWORD n=GetFullPathNameW(s,MAX_PATH,full,NULL);
    if(n>3&&n<MAX_PATH-20&&directory(full))wcscpy(out,full);
}
static void extra_dirs(int has_config){
    wchar_t tmp[MAX_PATH];
    DWORD n=GetEnvironmentVariableW(L"LARP_MODS_DIR",tmp,MAX_PATH);
    if(n&&n<MAX_PATH)mods_folder(tmp,inherited);
    char u8[4*MAX_PATH];
    if(has_config&&read_mods(original,u8,sizeof(u8))&&
        MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,u8,-1,tmp,MAX_PATH))
        mods_folder(tmp,other);
}
static int same_resource(unsigned idx);
static int install(int auto_cfg){
    wchar_t bn[64];SYSTEMTIME st;GetLocalTime(&st);
    swprintf(bn,N(bn),L"VP-backup-%04d%02d%02d-%02d%02d%02d-%lu",st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,GetCurrentProcessId());
    if(!path(backup,dir,bn)||!CreateDirectoryW(backup,NULL))return 0;
    if(runtime!=VP_CONTINUED&&!retire_old())return 0;
    for(unsigned i=0;i<N(items);i++){
        const Item *it=&items[i];
        if((keep_vise&&it->vise)||same_resource(i))continue;
        HRSRC res=FindResourceW(NULL,MAKEINTRESOURCEW(101+i),RT_RCDATA);
        if(!res)return 0;
        HGLOBAL data=LoadResource(NULL,res);const void *bytes=data?LockResource(data):NULL;
        if(!bytes||!path(file,dir,it->path)||!prepare_dirs(it->path)||
           !store_file(file,bytes,SizeofResource(NULL,res),wcscmp(it->path,L"vise.ini")!=0))return 0;
    }
    if(auto_cfg&&strcmp(original,edited)){
        wcscpy(file,config);
        static char current[sizeof(original)];
        HANDLE h=CreateFileW(config,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
        if(h==INVALID_HANDLE_VALUE)return 0;
        DWORD n=0;BOOL ok=ReadFile(h,current,sizeof(current),&n,NULL)&&n==strlen(original)&&!memcmp(original,current,n);
        CloseHandle(h);if(!ok)return 0;
        if(!store_file(config,edited,(DWORD)strlen(edited),1))return 0;
    }
    RegSetKeyValueW(HKEY_CURRENT_USER,L"Software\\VodkaPlayers",L"LastFolder",REG_SZ,dir,(DWORD)((wcslen(dir)+1)*sizeof(*dir)));
    RemoveDirectoryW(backup);
    return 1;
}
static int same_resource(unsigned idx){
    HRSRC res=FindResourceW(NULL,MAKEINTRESOURCEW(101+idx),RT_RCDATA);
    if(!res||!path(file,dir,items[idx].path)||!regular(file))return 0;
    HGLOBAL data=LoadResource(NULL,res);const BYTE *bytes=data?LockResource(data):NULL;
    DWORD size=SizeofResource(NULL,res);if(!bytes||!size)return 0;
    HANDLE h=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE)return 0;
    DWORD hi=0,lo=GetFileSize(h,&hi);int ok=hi==0&&lo==size;
    BYTE buf[8192];
    for(DWORD j=0;ok&&j<size;){
        DWORD count=size-j>sizeof(buf)?sizeof(buf):size-j,read=0;
        ok=ReadFile(h,buf,count,&read,NULL)&&read==count&&!memcmp(buf,bytes+j,count);
        j+=count;
    }
    CloseHandle(h);return ok;
}
static int start_launcher(void){
    wchar_t base[MAX_PATH],launch[MAX_PATH],command[2*MAX_PATH],check[MAX_PATH],local[MAX_PATH];
    for(int i=0;i<(runtime==VP_CONTINUED?1:4);i++){
        if(!i)wcscpy(base,dir);
        else if(present(L"launcher-config.json")||present(L"vodka-portable.txt"))return 0;
        else if(i==1){
            if(!read_reg(L"Software\\VODKA",L"InstallDir",base))continue;
        }else if(i==2){
            if(!read_reg(L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\VODKA",L"InstallLocation",base))continue;
        }else if(!local_folder(local)||!path(base,local,L"VODKA"))continue;
        if(!base[0]||base[1]!=':'||base[2]!='\\'||!directory(base)||
           !path(launch,base,launcher_name(runtime))||!regular(launch))continue;
        if(i&&((path(check,base,L"vodka-portable.txt")&&regular(check))||
               (path(check,base,L"launcher-config.json")&&regular(check))))continue;
        if(swprintf(command,N(command),L"\"%ls\"",launch)<0)return 0;
        STARTUPINFOW si={0};si.cb=sizeof(si);PROCESS_INFORMATION pi={0};
        if(!CreateProcessW(launch,command,NULL,NULL,FALSE,0,NULL,base,&si,&pi))return 0;
        CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return 1;
    }
    return 0;
}
static int wait_closed(void){
    while(busy()){
        if(tell(TX(busy),MB_RETRYCANCEL|MB_ICONWARNING)!=IDRETRY)return 0;
    }
    return 1;
}
static int setup(void){
    if(!wait_closed())return 0;
    int ok=getroot();if(!ok)return 0;
    if(ok<0){tell(TX(core),MB_ICONWARNING);return 1;}
    for(;;){
        load_language(dir);
        runtime=runtime_at(dir);
        if(!runtime){tell(TX(core),MB_ICONWARNING);return 1;}
        int autoconfig=read_config();
        if(autoconfig<0){tell(TX(legacyOnly),MB_ICONWARNING);return 1;}
        if(runtime==VP_CONTINUED&&!autoconfig){tell(TX(checkCore),MB_ICONWARNING);return 1;}
        int loader=present(L"xinput1_4.dll"),core=present(L"vise_core.dll");
        if(loader!=core){tell(TX(checkVise),MB_ICONWARNING);return 1;}
        keep_vise=loader&&core;
        other[0]=inherited[0]=0;if(runtime==VP_ORIGINAL)extra_dirs(autoconfig);
        swprintf(message,N(message),L"%ls\n%ls\n\n%ls\n\n%ls\n%ls%ls%ls%ls",
            keep_vise?TX(keepVise):TX(install),dir,keep_vise?TX(keepNote):TX(over),autoconfig?config:TX(manual),
            *other?L"\n":L"",other,*inherited?L"\n":L"",inherited);
        if(tell(message,MB_YESNO|MB_ICONQUESTION)!=IDYES)return 0;
        if(busy()){
            if(!wait_closed())return 0;
            continue;
        }
        if(runtime_at(dir)!=runtime||loader!=present(L"xinput1_4.dll")||core!=present(L"vise_core.dll")){
            tell(TX(checkCore),MB_ICONWARNING);return 1;
        }
        if(!install(autoconfig)){
            int restored=revert();
            swprintf(message,N(message),L"%ls\n%ls\n%ls\n%ls",TX(error),file,restored?TX(rollback):TX(incomplete),backup);
            tell(message,MB_ICONERROR);return 1;
        }
        swprintf(message,N(message),L"%ls\n%ls\n%ls%ls%ls\n\n%ls",
            TX(installed),autoconfig?L"":TX(manual),directory(backup)?TX(backup):L"",
            directory(backup)?L"\n":L"",directory(backup)?backup:L"",TX(run));
        if(tell(message,MB_YESNO|MB_ICONQUESTION)==IDYES&&!start_launcher())tell(TX(open),MB_ICONWARNING);
        return 0;
    }
}
int WINAPI WinMain(HINSTANCE i,HINSTANCE prev,LPSTR args,int show){
    (void)i;(void)prev;(void)args;(void)show;
    HRESULT hr=OleInitialize(NULL);load_language(NULL);int rc=setup();if(SUCCEEDED(hr))OleUninitialize();return rc;
}
