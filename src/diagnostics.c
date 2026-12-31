#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <stdio.h>
#include "diagnostics.h"
static DWORD t0;
static unsigned lines;
static wchar_t logname[MAX_PATH];
int vp_log_path(wchar_t *out,DWORD capacity){
    wchar_t dir[MAX_PATH];
    if(FAILED(SHGetFolderPathW(NULL,CSIDL_LOCAL_APPDATA,NULL,0,dir))||wcslen(dir)+40>=capacity||
       wcslen(dir)+40>=MAX_PATH)return 0;
    wcscat(dir,L"\\VodkaPlayers");
    if(!CreateDirectoryW(dir,NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return 0;
    DWORD a=GetFileAttributesW(dir);
    if(a==INVALID_FILE_ATTRIBUTES||!(a&FILE_ATTRIBUTE_DIRECTORY)||(a&FILE_ATTRIBUTE_REPARSE_POINT))return 0;
    wcscpy(out,dir);wcscat(out,L"\\launch.log");
    a=GetFileAttributesW(out);
    return a==INVALID_FILE_ATTRIBUTES||!(a&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));
}
void vp_note(const char *s){
    fprintf(stderr,"VodkaPlayers 1.1-rc.1: %s\n",s);fflush(stderr);
    if(!*logname||lines>=240)return;
    HANDLE h=CreateFileW(logname,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_FLAG_OPEN_REPARSE_POINT,NULL);
    if(h==INVALID_HANDLE_VALUE)return;
    char line[340];int n=snprintf(line,sizeof(line),"%8lu ms   %s\r\n",GetTickCount()-t0,s);
    DWORD written=0;
    if(n>0&&n<(int)sizeof(line))WriteFile(h,line,(DWORD)n,&written,NULL);
    CloseHandle(h);lines++;
}
void vp_begin_log(void){
    t0=GetTickCount();lines=0;
    if(!vp_log_path(logname,MAX_PATH))return;
    wchar_t old[MAX_PATH];wcscpy(old,logname);wcscat(old,L".prev");
    MoveFileExW(logname,old,MOVEFILE_REPLACE_EXISTING);
    vp_note("VodkaPlayers 1.1-rc.1 / start");
}
