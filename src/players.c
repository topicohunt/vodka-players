/* VodkaPlayers — optional Windows front end for the unmodified VODKA runtime.
   No injection, no global settings, read-only check of story save metadata. */
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include "diagnostics.h"
#include <xinput.h>
#include "controls.h"
#include "pad.h"
#include <stdio.h>
#define VP_READ_ONLY
#include "configedit.h"
#include "language.h"
#include "logic.h"
#include "runtime.h"

#define PATH_CAP 32768
static wchar_t exe[PATH_CAP], work[PATH_CAP], data[PATH_CAP], selected[PATH_CAP], cmd[PATH_CAP], path[PATH_CAP];
static const wchar_t name[]=L"VODKA Players · topico";
static HINSTANCE mod;
static BOOL preview;
static void warn(const wchar_t *s){MessageBoxW(NULL,s,name,MB_ICONWARNING|MB_TOPMOST|MB_OK);}
static BOOL join(wchar_t *out,const wchar_t *a,const wchar_t *b){
    size_t n=wcslen(a);
    if(n+wcslen(b)+2>PATH_CAP)return FALSE;
    wcscpy(out,a);if(n && !slash(out[n-1]))out[n++]=L'\\';wcscpy(out+n,b);
    return TRUE;
}
static BOOL oldmod(const wchar_t *dir){
    if(!join(path,dir,L"VodkaPlayers.dll"))return TRUE;
    DWORD a=GetFileAttributesW(path);
    if(a!=INVALID_FILE_ATTRIBUTES)return TRUE;
    DWORD e=GetLastError();
    return e!=ERROR_FILE_NOT_FOUND && e!=ERROR_PATH_NOT_FOUND;
}
static BOOL setup(void){
    static wchar_t mods[PATH_CAP];
    DWORD n=GetEnvironmentVariableW(L"LARP_DATA_DIR",data,PATH_CAP);
    if(!n || n>=PATH_CAP || !target_path(data,1,selected,PATH_CAP)||
        GetEnvironmentVariableW(L"LARP_SAVE_PROFILE",mods,PATH_CAP)){
        warn(TX(data));
        return FALSE;
    }
    if(!join(mods,work,L"mods") || oldmod(mods) ||
       ((n=GetEnvironmentVariableW(L"LARP_MODS_DIR",mods,PATH_CAP)) && (n>=PATH_CAP||oldmod(mods)))){
        warn(TX(oldMod));return FALSE;
    }
    return TRUE;
}
/* Data directories can be created by the runtime. Never move a save, copy a
   save tree, or silently substitute the other player's data on error. */
static BOOL prepare(int p){
    if(!live_id(p)||!target_path(data,p,selected,PATH_CAP))return FALSE;
    if(p==1){
        DWORD attr=GetFileAttributesW(selected);
        if(attr==INVALID_FILE_ATTRIBUTES || !(attr&FILE_ATTRIBUTE_DIRECTORY))return FALSE;
    }
    if(p>1){
        DWORD a=GetFileAttributesW(selected);
        if(a==INVALID_FILE_ATTRIBUTES){
            if(!CreateDirectoryW(selected,NULL))return FALSE;
            a=GetFileAttributesW(selected);
        }
        if(a==INVALID_FILE_ATTRIBUTES||!(a&FILE_ATTRIBUTE_DIRECTORY)||(a&FILE_ATTRIBUTE_REPARSE_POINT))return FALSE;
        const wchar_t *sub[]={L"7952987A",L"7952987A\\saves",L"7952987A\\storage",L"7952987A\\settings.ini"};
        for(unsigned i=0;i<LEN(sub);i++){
            if(!join(path,selected,sub[i]))return FALSE;
            a=GetFileAttributesW(path);
            if(a!=INVALID_FILE_ATTRIBUTES && (a&FILE_ATTRIBUTE_REPARSE_POINT))return FALSE;
        }
    }
    return TRUE;
}
static wchar_t original_keys[PATH_CAP],second_keys[PATH_CAP];
/* Seed each additional player's settings once, without ever replacing a file. */
static BOOL seed(const wchar_t *src,const wchar_t *dest){
    DWORD a=GetFileAttributesW(dest);
    if(a!=INVALID_FILE_ATTRIBUTES)return !(a&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));
    if(GetLastError()!=ERROR_FILE_NOT_FOUND)return FALSE;
    if(!*src)return TRUE;
    a=GetFileAttributesW(src);
    if(a==INVALID_FILE_ATTRIBUTES){
        DWORD err=GetLastError();return err==ERROR_FILE_NOT_FOUND||err==ERROR_PATH_NOT_FOUND;
    }
    if(a&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))return FALSE;
    return CopyFileW(src,dest,TRUE);
}
static BOOL ready(int p){
    static wchar_t folder[PATH_CAP],src[PATH_CAP],dst[PATH_CAP];
    if(!prepare(p))return FALSE;
    if(p>1){
        if(!join(folder,selected,L"7952987A"))return FALSE;
        if(!CreateDirectoryW(folder,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS)return FALSE;
        if(!join(src,data,L"7952987A\\settings.ini")||!join(dst,folder,L"settings.ini")
           ||!seed(src,dst)||!join(second_keys,selected,L"bindings.ini")||!seed(original_keys,second_keys))
           return FALSE;
    }
    return TRUE;
}
static BOOL apply(int p){
    if(!ready(p))return FALSE;
    const wchar_t *keys=p>1?second_keys:original_keys;
    if(*keys){
        if(!SetEnvironmentVariableW(L"LARP_MNK_BINDINGS",keys))return FALSE;
    }else SetEnvironmentVariableW(L"LARP_MNK_BINDINGS",NULL);
    return SetEnvironmentVariableW(L"LARP_DATA_DIR",selected);
}
static BOOL start_core(PROCESS_INFORMATION *pi,HANDLE job){
    const wchar_t *args=argtail(GetCommandLineW());
    if(wcslen(exe)+wcslen(args)+3>LEN(cmd))return FALSE;
    wcscpy(cmd,L"\"");wcscat(cmd,exe);wcscat(cmd,L"\"");wcscat(cmd,args);
    STARTUPINFOEXW si={0};
    si.StartupInfo.cb=job?sizeof(si):sizeof(STARTUPINFOW);
    si.StartupInfo.dwFlags=STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput=GetStdHandle(STD_INPUT_HANDLE);
    si.StartupInfo.hStdOutput=GetStdHandle(STD_OUTPUT_HANDLE);
    si.StartupInfo.hStdError=GetStdHandle(STD_ERROR_HANDLE);
    DWORD flags=CREATE_NO_WINDOW;
    BOOL ok=FALSE;
    if(job){
        SIZE_T bytes=0;
        InitializeProcThreadAttributeList(NULL,1,0,&bytes);
        si.lpAttributeList=HeapAlloc(GetProcessHeap(),0,bytes);
        if(!si.lpAttributeList)return FALSE;
        if(!InitializeProcThreadAttributeList(si.lpAttributeList,1,0,&bytes)){
            HeapFree(GetProcessHeap(),0,si.lpAttributeList);return FALSE;
        }
        if(!UpdateProcThreadAttribute(si.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_JOB_LIST,
                                     &job,sizeof(job),NULL,NULL))goto done;
        flags|=EXTENDED_STARTUPINFO_PRESENT;
    }
    ok=CreateProcessW(exe,cmd,NULL,NULL,TRUE,flags,NULL,work,&si.StartupInfo,pi);
done:
    if(si.lpAttributeList){
        DeleteProcThreadAttributeList(si.lpAttributeList);
        HeapFree(GetProcessHeap(),0,si.lpAttributeList);
    }
    return ok;
}
static BOOL belongs(HWND window,DWORD pid){
    DWORD current=0;
    return window && IsWindowVisible(window) && GetWindowThreadProcessId(window,&current)
        && current==pid && GetAncestor(window,GA_ROOT)==window && !IsIconic(window);
}
#define direrror TX(data)
#include "bridge.h"
#include "persist.h"
#include "picker.h"
static DWORD job_count(HANDLE job){
    JOBOBJECT_BASIC_ACCOUNTING_INFORMATION a={0};
    return QueryInformationJobObject(job,JobObjectBasicAccountingInformation,&a,sizeof(a),NULL)?
           a.ActiveProcesses:MAXDWORD;
}
static int launch(int p){
    HANDLE job=NULL;
    DWORD result=1;
    if(p){
        job=CreateJobObjectW(NULL,NULL);
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};
        lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if(!job || !SetInformationJobObject(job,JobObjectExtendedLimitInformation,&lim,sizeof(lim))){
            if(job)CloseHandle(job);
            warn(TX(seeLog));return 1;
        }
    }
    for(;;){
        PROCESS_INFORMATION pi={0};result=1;
        if(p&&!apply(p)){warn(direrror);break;}
        BOOL bridge=p&&init_bridge(p);
        if(p)vp_note(bridge?"profile session ready":"profile session unavailable");
        if(p&&!bridge)fprintf(stderr,"VodkaPlayers: in-game switching disabled. Check plugins/VodkaPlayers.asi.\n");
        if(p){fprintf(stderr,"VodkaPlayers: player %d, starting game\n",p);fflush(stderr);}
        if(!start_core(&pi,job)){
            DWORD err=GetLastError();
            fprintf(stderr,"VodkaPlayers: could not start the selected core (%lu)\n",err);
            if(p)warn(TX(seeLog));
            break;
        }
        if(p){remember_profile(p);vp_note("game process created");}
        CloseHandle(pi.hThread);
        int next=bridge?monitor(&pi,p):0;
        WaitForSingleObject(pi.hProcess,INFINITE);
        GetExitCodeProcess(pi.hProcess,&result);CloseHandle(pi.hProcess);
        if(!job)break;
        /* A title can start a successor on its own. Don't launch a duplicate. */
        DWORD live=job_count(job);
        /* Job accounting may lag the signalled process handle briefly. */
        for(int i=0;next && live && live!=MAXDWORD && i<15;i++){
            Sleep(100);live=job_count(job);
        }
        if(live){
            vp_note("another process remains in game job");
            next=0;
            while(live && live!=MAXDWORD){Sleep(400);live=job_count(job);}
        }
        if(next && result!=0)warn(TX(failed));
        if(!next || result!=0)break;
        p=next;
    }
    if(p)clear_bridge();
    if(job)CloseHandle(job);
    return (int)result;
}
int WINAPI WinMain(HINSTANCE h,HINSTANCE prev,LPSTR args,int show){
    (void)prev;(void)args;(void)show;
    mod=h;
    int argc=0;wchar_t **argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    if(!argv)return 1;
    BOOL play=game_command(argc,argv);
    preview=(argc==1);LocalFree(argv);
    DWORD n=GetModuleFileNameW(NULL,work,PATH_CAP);
    if(!n||n>=PATH_CAP)return 1;
    wchar_t *leaf=wcsrchr(work,L'\\');
    if(!leaf||core_leaf(leaf+1))return 1;
    *leaf=0;load_language(work);*leaf=L'\\';leaf[1]=0;
    if(preview){defaults();ask();return 0;}
    Runtime rt=runtime_for(join(exe,work,VP_CORE)&&ordinary(exe,FALSE),
                           join(path,work,VP_FORK_CORE)&&ordinary(path,FALSE));
    if(!rt||!join(exe,work,core_name(rt))){
        if(play)warn(TX(core));
        return 1;
    }
    if(!play)return launch(0);
    if(!setup())return 1;
    /* VODKA normally creates this folder before launch. */
    if(GetFileAttributesW(data)==INVALID_FILE_ATTRIBUTES && !CreateDirectoryW(data,NULL)){
        warn(direrror);return 1;
    }
    n=GetEnvironmentVariableW(L"LARP_MNK_BINDINGS",original_keys,PATH_CAP);
    if(n>=PATH_CAP){warn(direrror);return 1;}
    HANDLE lock=CreateMutexW(NULL,FALSE,L"Local\\VodkaPlayers.02.Session");
    if(!lock || GetLastError()==ERROR_ALREADY_EXISTS){
        if(lock)CloseHandle(lock);
        warn(TX(busy));return 1;
    }
    if(!read_book()){warn(TX(badList));CloseHandle(lock);return 1;}
    int p=ask();
    if(p)vp_begin_log();
    int rc=p?launch(p):0;
    if(p)vp_note(rc?"game returned error":"session ended");
    CloseHandle(lock);
    return rc;
}
