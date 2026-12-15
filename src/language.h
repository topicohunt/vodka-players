#ifndef VP_LANG
#define VP_LANG
#include "messages.h"
#include <string.h>
/* Index order is the order in i18n.txt. Only the launcher's top-level
   language is authoritative. launch.gameLanguage is independent. */
static int language_id(const char *s,int fallback){
    const char *tags[]={"ru","en","de","fr","es","pt","it","pl","tr","ja","ko","zh","zh","ar"};
    char buf[86];size_t n=0;
    for(;s[n]&&n<sizeof(buf)-1;n++){
        char c=s[n];buf[n]=c=='_'?'-':(c>='A'&&c<='Z'?c+32:c);
    }
    buf[n]=0;
    if(n<2||(n>2&&buf[2]!='-'))return fallback;
    for(int i=0;i<VP_LANGS;i++)if(!strncmp(tags[i],buf,2)){
        if(i==11&&!strstr(buf,"-hans")&&(strstr(buf,"-tw")||strstr(buf,"-hk")||strstr(buf,"-mo")||strstr(buf,"-hant")))return 12;
        return i;
    }
    return fallback;
}
static int read_language(const char *body,int fallback){
    const char *p=spaces(body+(!strncmp(body,"\xef\xbb\xbf",3)?3:0));
    const char *end=value_end(p,0);
    if(!end||*spaces(end))return fallback;
    const char *v=member(p,"\"language\"");
    if(!v||*v!='"')return fallback;
    end=strend(v);
    if(!end||end-v>84)return fallback;
    char tag[86]={0};memcpy(tag,v+1,(size_t)(end-v-2));return language_id(tag,fallback);
}
#ifdef _WIN32
#include <shlobj.h>
static int language_file(const wchar_t *path,int fallback){
    static char buf[1048577];DWORD n=0;
    HANDLE h=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,NULL);
    if(h==INVALID_HANDLE_VALUE)return -1;
    int ok=ReadFile(h,buf,sizeof(buf),&n,NULL)&&n<sizeof(buf);
    CloseHandle(h);
    if(!ok||memchr(buf,0,n))return fallback;
    buf[n]=0;return read_language(buf,fallback);
}
static void load_language(const wchar_t *dir){
    wchar_t file[1024],lang[LOCALE_NAME_MAX_LENGTH]={0};char tag[100]={0};
    if(LCIDToLocaleName(MAKELCID(GetUserDefaultUILanguage(),SORT_DEFAULT),lang,LOCALE_NAME_MAX_LENGTH,0))
        WideCharToMultiByte(CP_UTF8,0,lang,-1,tag,sizeof(tag),NULL,NULL);
    int fallback=language_id(tag,1),v=-1;
    ui_lang=fallback;
    if(dir&&*dir&&wcslen(dir)<969){
        swprintf(file,1024,L"%ls\\launcher-config.json",dir);
        v=language_file(file,fallback);
        swprintf(file,1024,L"%ls\\vodka-portable.txt",dir);
        if(v<0&&GetFileAttributesW(file)!=INVALID_FILE_ATTRIBUTES)return;
    }
    if(v<0)v=language_file(L"F:\\UserData\\larp-launcher\\launcher-config.json",fallback);
    if(v<0&&SUCCEEDED(SHGetFolderPathW(NULL,CSIDL_APPDATA,NULL,0,file))){
        wcscat(file,L"\\app.skuza.vodka\\launcher-config.json");
        v=language_file(file,fallback);
    }
    if(v>=0)ui_lang=v;
}
#endif
#endif
