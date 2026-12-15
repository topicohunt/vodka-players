#include "guard.h"
static uint64_t stamp(FILETIME ft){return (uint64_t)ft.dwLowDateTime|((uint64_t)ft.dwHighDateTime<<32);}
static BOOL plain_attr(DWORD a,BOOL dir){
    return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_REPARSE_POINT)
        && ((a&FILE_ATTRIBUTE_DIRECTORY)!=0)==dir;
}
static BOOL ordinary(const wchar_t *file,BOOL dir){return plain_attr(GetFileAttributesW(file),dir);}
static BOOL smallfile(const wchar_t *file,void *buf,DWORD cap,DWORD *n,uint64_t *modified){
    HANDLE h=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                          NULL,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,NULL);
    if(h==INVALID_HANDLE_VALUE)return FALSE;
    BY_HANDLE_FILE_INFORMATION b;
    BOOL ok=GetFileInformationByHandle(h,&b) && plain_attr(b.dwFileAttributes,FALSE)
       && b.nFileSizeHigh==0 && b.nFileSizeLow>0 && b.nFileSizeLow<=cap
       && ReadFile(h,buf,cap,n,NULL)&&*n==b.nFileSizeLow;
    if(ok&&modified)*modified=stamp(b.ftLastWriteTime);
    CloseHandle(h);return ok;
}
static BOOL committed(const wchar_t *dir,const wchar_t *slot,uint64_t *out){
    static unsigned char buf[65536];
    unsigned char size[4];DWORD n=0;
    if(!join(path,dir,L"blobs")||!smallfile(path,size,4,&n,NULL)||n!=4)return FALSE;
    unsigned count=le32(size);
    if(!join(path,dir,L"manifest")||!smallfile(path,buf,sizeof(buf),&n,out)
        ||!manifest_ok(buf,n,slot,count))return FALSE;
    for(unsigned i=0;i<count;i++){
        wchar_t index[16];swprintf(index,LEN(index),L"%u",i);
        WIN32_FILE_ATTRIBUTE_DATA info;
        if(!join(path,dir,index)||!GetFileAttributesExW(path,GetFileExInfoStandard,&info)
            ||!plain_attr(info.dwFileAttributes,FALSE)||(!i&&!info.nFileSizeLow&&!info.nFileSizeHigh))return FALSE;
    }
    return TRUE;
}
/* saves / user / title / container / vN. A staging directory, an unreadable
   branch, a reparse point, or an incomplete story version all fail closed. */
static wchar_t branch[5][PATH_CAP];
static BOOL walk(int depth,const wchar_t *slot,uint64_t *latest,unsigned *budget){
    if(!join(path,branch[depth],L"*"))return FALSE;
    WIN32_FIND_DATAW f;
    HANDLE h=FindFirstFileW(path,&f);
    if(h==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_FILE_NOT_FOUND;
    BOOL ok=TRUE;
    do{
        const wchar_t *s=f.cFileName;
        if(!wcscmp(s,L".")||!wcscmp(s,L".."))continue;
        if(!*budget || (f.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)){ok=FALSE;break;}
        --*budget;
        size_t l=wcslen(s);
        if(l>=4 && !_wcsicmp(s+l-4,L".new")){ok=FALSE;break;}
        if(!(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))continue;
        if(!join(branch[depth+1],branch[depth],s)){ok=FALSE;break;}
        if(depth<3){
            if(!walk(depth+1,depth==2?s:NULL,latest,budget)){ok=FALSE;break;}
        }else if(slot && slot_name(slot)&&version_name(s)){
            uint64_t t=0;
            if(!committed(branch[4],slot,&t)){ok=FALSE;break;}
            if(t>*latest)*latest=t;
        }
    }while(FindNextFileW(h,&f));
    if(ok&&GetLastError()!=ERROR_NO_MORE_FILES)ok=FALSE;
    FindClose(h);return ok;
}
#include "session.h"
static HANDLE link_handle;
static Session *link_view;
static void clear_bridge(void){
    SetEnvironmentVariableW(VP_ENV,NULL);
    if(link_view){UnmapViewOfFile(link_view);link_view=NULL;}
    if(link_handle){CloseHandle(link_handle);link_handle=NULL;}
}
static BOOL init_bridge(int player){
    clear_bridge();
    SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};
    link_handle=CreateFileMappingW(INVALID_HANDLE_VALUE,&sa,PAGE_READWRITE,0,sizeof(Session),NULL);
    if(!link_handle)return FALSE;
    link_view=(Session*)MapViewOfFile(link_handle,FILE_MAP_WRITE,0,0,sizeof(Session));
    if(!link_view){clear_bridge();return FALSE;}
    Session *s=link_view;memset(s,0,sizeof(*s));s->version=VP_VERSION;s->owner=player;s->language=ui_lang;
    for(int id=1;id<=(int)book.count;id++)if(live_id(id)){
        if(s->count>=VP_COUNT){clear_bridge();return FALSE;}
        Profile *r=&s->list[s->count++];
        r->id=id;
        if(!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,book.row[id].label,-1,r->name,sizeof(r->name),NULL,NULL)){
            clear_bridge();return FALSE;
        }
    }
    wchar_t h[32];swprintf(h,LEN(h),L"%llu",(unsigned long long)(uintptr_t)link_handle);
    if(!SetEnvironmentVariableW(VP_ENV,h)){clear_bridge();return FALSE;}
    return TRUE;
}
static int ticket(void){return (int)InterlockedExchange(&link_view->request,0);}
static void denied(const char *why){
    vp_note(why);
    InterlockedExchange(&link_view->failed,1);
    fprintf(stderr,"VodkaPlayers: switch blocked (%s)\n",why);fflush(stderr);
}
int title_poll(PROCESS_INFORMATION *pi,Session *s,DWORD started);
int icon_poll(PROCESS_INFORMATION *pi,Session *s);
static void log_menu(void){
    switch(InterlockedExchange(&link_view->menu_stage,0)){
        case 1:vp_note("menu: profile list opened");break;
        case 2:vp_note("menu: confirmation requested");break;
        case 3:vp_note("menu: back to profiles");break;
        case 4:vp_note("menu: switch confirmed");break;
        case 5:vp_note("menu: closed");break;
        case 6:vp_note("menu: input passed to game");break;
        case 7:vp_note("menu: bottom rows ready");break;
        case 8:vp_note("menu: profile to Settings");break;
        case 9:vp_note("menu: Settings to profile");break;
    }
}
static int monitor(PROCESS_INFORMATION *pi,int p){
    DWORD started=GetTickCount();
    int watching=1,burst=0;
    while(WaitForSingleObject(pi->hProcess,burst?6:15)==WAIT_TIMEOUT){
        log_menu();
        if(watching)watching=title_poll(pi,link_view,started);
        burst=icon_poll(pi,link_view);
        int next=ticket();if(!live_id(next)||next==p)continue;
        vp_note("switch: request received");
        HWND w=GetForegroundWindow();
        if(!belongs(w,pi->dwProcessId)){denied("game not in foreground");continue;}
        if(!ready(next)){denied("target profile unavailable");continue;}
        if(!belongs(w,pi->dwProcessId)||GetForegroundWindow()!=w){denied("foreground changed");continue;}
        if(!PostMessageW(w,WM_CLOSE,0,0)){denied("close request failed");continue;}
        vp_note("switch: requested normal exit");
        if(WaitForSingleObject(pi->hProcess,30000)==WAIT_OBJECT_0){
            vp_note("switch: game exited");return next;
        }
        denied("close timeout");
    }
    return 0;
}
