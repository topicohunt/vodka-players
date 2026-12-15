#ifndef VP_LOGIC
#define VP_LOGIC
#include <wchar.h>
#include <stddef.h>
#include "catalog.h"
#define LEN(a) (sizeof(a)/sizeof((a)[0]))
static int spacech(wchar_t c){return c==L' '||c==L'\t';}
/* Windows gives argv[0] a special quoting grammar. Retain the entire
   original tail as-is, including quoted paths and the game's own args. */
static const wchar_t *argtail(const wchar_t *s){
    int q=0;
    while (*s && (q || !spacech(*s))) {
        if(*s==L'"')q=!q;
        ++s;
    }
    return s;
}
static int game_command(int argc, wchar_t **argv){
    if(argc<2 || wcscmp(argv[1],L"run"))return 0;
    for(int i=2;i<argc && wcscmp(argv[i],L"--");++i)
        if(!wcscmp(argv[i],L"--execute"))return 1;
    return 0;
}
static int slash(wchar_t c){return c==L'\\'||c==L'/';}
static int target_path(const wchar_t *root,int player,wchar_t *out,size_t cap){
    wchar_t suffix[32];
    swprintf(suffix,LEN(suffix),L"VodkaPlayer%d",player);
    if(!root || !out || (player<1 || player>MAX_ID))return 0;
    size_t n=wcslen(root);
    if(n<3 || n>=cap || !((root[1]==L':' && slash(root[2])) ||
                          (root[0]==L'\\' && root[1]==L'\\')))return 0;
    while(n>3 && slash(root[n-1]))n--;
    size_t i=n;
    while(i && !slash(root[i-1]))i--;
    if(n-i>11&&!_wcsnicmp(root+i,L"VodkaPlayer",11)){
        size_t k=i+11;while(k<n&&root[k]>=L'0'&&root[k]<=L'9')k++;
        if(k==n)return 0;
    }
    wmemcpy(out,root,n);
    if(player>1){
        if(!slash(out[n-1]))out[n++]=L'\\';
        if(n+wcslen(suffix)+1>cap)return 0;
        wcscpy(out+n,suffix);
    }else out[n]=0;
    return 1;
}
#endif
