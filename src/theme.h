#ifndef VP_THEME
#define VP_THEME
#include <wchar.h>
#include <string.h>
typedef unsigned VPColor;
enum { BASE,PANEL,SURFACE,HOVER,EDGE,STRONG,FG,MUTED,ACCENT,ONACC,GOOD,CAUTION,NT };
static const wchar_t *const keys[NT]={L"bg",L"bg-elevated",L"surface",L"surface-hover",L"border",L"border-strong",L"fg",L"fg-muted",L"accent",L"accent-fg",L"ok",L"warn"};
static const wchar_t *const presets[]={L"ember",L"obsidian",L"paper",L"zinc",L"chalk",L"ink"};
/* Palette values correspond to the VODKA 0.7.5 presets, launcher/src/palette.ts. */
static const VPColor themes[6][NT]={
  {0x0c0b0au,0x141210u,0x1c1917u,0x26221fu,0x2a2522u,0x433b35u,0xf5f2eeu,0xa89f96u,0xf97316u,0x140900u,0x4ade80u,0xfbbf24u},
  {0x0c0c0cu,0x121212u,0x181818u,0x222222u,0x262626u,0x3e3e3eu,0xf2f2f2u,0xa3a3a3u,0xf5f5f5u,0x0c0c0cu,0x7fa68au,0xbfa06cu},
  {0xf7f6f3u,0xfdfdfcu,0xefede8u,0xe5e2dbu,0xdedbd4u,0xb5b0a6u,0x141413u,0x52504cu,0x141413u,0xfdfdfcu,0x3f6b4bu,0x7e5b20u},
  {0x18181bu,0x1f1f23u,0x27272cu,0x313138u,0x32323au,0x4d4d59u,0xf4f4f6u,0xa1a1aau,0xf4f4f6u,0x18181bu,0x7ea68du,0xc2a46eu},
  {0xe6e6e4u,0xf0f0eeu,0xdcdcd9u,0xd0d0ccu,0xc4c4c0u,0x92928du,0x171717u,0x4a4a48u,0x1a1a1au,0xf5f5f3u,0x386144u,0x755318u},
  {0x000000u,0x080808u,0x111111u,0x1d1d1du,0x2c2c2cu,0x686868u,0xffffffu,0xc2c2c2u,0xffffffu,0x000000u,0xffffffu,0xb8b8b8u}
};
static int color6(const wchar_t *s,VPColor *value){
    if(*s++!=L'#')return 0;
    VPColor v=0;
    for(int i=0;i<6;i++){
        unsigned ch=*s++;
        if(ch>='0'&&ch<='9')v=v*16+ch-'0';
        else if((ch|32)>='a'&&(ch|32)<='f')v=v*16+(ch|32)-'a'+10;
        else return 0;
    }
    if(*s&&*s!=L';')return 0;
    *value=v;return 1;
}
static void read_theme(const wchar_t *env, VPColor *out){
    if(!env)env=L"";
    int base=1;
    size_t n=wcscspn(env,L";");
    for(int i=0;i<6;i++)if(n==wcslen(presets[i])&&!wcsncmp(env,presets[i],n))base=i;
    memcpy(out,themes[base],sizeof(themes[0]));
    for(const wchar_t *s=env+n;*s;){
        ++s;
        for(int i=0;i<NT;i++){
            n=wcslen(keys[i]);
            if(!wcsncmp(s,keys[i],n)&&s[n]==L'=')color6(s+n+1,&out[i]);
        }
        s+=wcscspn(s,L";");
    }
}
#endif
