#ifndef VP_GUARD
#define VP_GUARD
#include <stdint.h>
#include <string.h>
#include <wchar.h>
static int slot_name(const wchar_t *s){
    if(wcslen(s)!=25 || wcsncmp(s,L"SARC",4)||s[8]!=L'~')return 0;
    for(int i=4;i<8;i++)if(s[i]<L'0'||s[i]>L'9')return 0;
    uint64_t hash=0xcbf29ce484222325ULL, found=0;
    for(int i=0;i<8;i++)hash=(hash^(unsigned)s[i])*0x100000001b3ULL;
    for(int i=9;i<25;i++){
        wchar_t c=s[i];
        if(!(c>=L'0'&&c<=L'9') && !(c>=L'a'&&c<=L'f') && !(c>=L'A'&&c<=L'F'))return 0;
        found=(found<<4)+(c<=L'9'?c-L'0':(c|32)-L'a'+10);
    }
    return hash==found;
}
static int version_name(const wchar_t *s){
    if(s[0]!=L'v'||s[1]<L'1'||s[1]>L'9')return 0;
    for(s+=2;*s;s++)if(*s<L'0'||*s>L'9')return 0;
    return 1;
}
static unsigned le32(const unsigned char *p){
    return (unsigned)p[0]|((unsigned)p[1]<<8)|((unsigned)p[2]<<16)|((unsigned)p[3]<<24);
}
/* VODKA 0.7.1: little-endian lengths (title, display, then blob names). */
static int manifest_ok(const unsigned char *buf,size_t len,const wchar_t *slot,unsigned count){
    if(count==0||count>256||!slot_name(slot))return 0;
    size_t i=0;
    for(unsigned j=0;j<count+2;j++){
        if(len-i<4)return 0;
        unsigned n=le32(buf+i);i+=4;
        if(n>len-i)return 0;
        if(!j){
            if(n!=8)return 0;
            for(unsigned k=0;k<8;k++)if((unsigned)slot[k]!=buf[i+k])return 0;
        }else if(j>=2 && !n)return 0;
        i+=n;
    }
    return i==len;
}
#endif
