#ifndef VP_CATALOG
#define VP_CATALOG
#include <stdint.h>
#include "messages.h"
#include <wchar.h>
#include <string.h>
#define MAX_ID 128
#define ACTIVE 24
#define NAMELEN 24
typedef struct {uint32_t count; struct {uint32_t hidden;wchar_t label[NAMELEN+1];} row[MAX_ID+1]; uint32_t check;} Catalog;
static Catalog book;
static uint32_t checksum(const Catalog *b){
    uint32_t n=2166136261u;
    for(size_t i=0;i<offsetof(Catalog,check);i++)n=(n^((const unsigned char*)b)[i])*16777619u;
    return n;
}
static int same_label(const wchar_t *a,const wchar_t *b){
#ifdef _WIN32
    return CompareStringOrdinal(a,-1,b,-1,TRUE)==CSTR_EQUAL;
#else
    return !_wcsicmp(a,b);
#endif
}
/* Slot zero is reserved, never a playable profile. Its two flag bits
   identify untouched defaults without changing the catalog layout. Older
   files have zero here, so all of their labels are treated as user data. */
enum { AUTO_FIRST=1, AUTO_SECOND=2 };
static void localize_defaults(void){
    for(int id=1;id<=2;id++){
        if(!(book.row[0].hidden & (1u<<(id-1))))continue;
        const wchar_t *name=id==1?TX(firstName):TX(secondName);
        int used=0;
        for(int i=1;i<=(int)book.count;i++){
            if(i!=id&&!book.row[i].hidden&&same_label(book.row[i].label,name)){used=1;break;}
        }
        if(!used)wcscpy(book.row[id].label,name);
    }
    book.check=checksum(&book);
}
static void defaults(void){
    memset(&book,0,sizeof(book));book.count=2;
    book.row[0].hidden=AUTO_FIRST|AUTO_SECOND;
    localize_defaults();
}
static int valid_name(const wchar_t *s){
    if(!s||!*s||!wmemchr(s,0,NAMELEN+1))return 0;
    int printable=0;
    for(;*s;s++){
        unsigned ch=*s;
        if(ch<32||ch==127||ch=='~'||(ch>=0xd800&&ch<=0xdfff)||
           (ch>=0x200b&&ch<=0x200f)||(ch>=0x2028&&ch<=0x202e)||(ch>=0x2060&&ch<=0x206f))return 0;
        if(ch>32&&ch!=160&&ch!=0x3000)printable=1;
    }
    return printable;
}
static int validate(const Catalog *b){
    if(b->count<2||b->count>MAX_ID||b->check!=checksum(b))return 0;
    int live=0;
    for(unsigned i=1;i<=b->count;i++){
        if(b->row[i].hidden>1||!valid_name(b->row[i].label))return 0;
        live+=!b->row[i].hidden;
    }
    return live>0&&live<=ACTIVE;
}
static int nth(int archived,int index){
    for(int id=1;id<=(int)book.count;id++)
        if((int)book.row[id].hidden==archived&&index--==0)return id;
    return 0;
}
static int total(int archived){
    int n=0;
    for(int i=1;i<=(int)book.count;i++)n+=((int)book.row[i].hidden==archived);
    return n;
}
static int index_of(int id){
    if(id<=0||id>(int)book.count)return -1;
    int k=0;
    for(int i=1;i<id;i++)k+=book.row[id].hidden==book.row[i].hidden;
    return k;
}
static int live_id(int id){return id>0&&id<=(int)book.count&&!book.row[id].hidden;}
enum {ADD=1, RENAME, HIDE, RECOVER};
static const wchar_t *change(Catalog *out,int op,int id,const wchar_t *s){
    *out=book;
    if((op==ADD||op==RECOVER)&&total(0)>=ACTIVE)return TX(full);
    if(op==ADD){
        if(id<= (int)book.count||id>MAX_ID)return TX(full);
        out->count=id;
        for(int i=book.count+1;i<id;i++){
            out->row[i].hidden=1;
            swprintf(out->row[i].label,NAMELEN+1,L"#%d",i);
        }
    }else if(id<1||id>(int)book.count||((op==RECOVER)!=!!book.row[id].hidden))return TX(data);
    if(op==HIDE&&total(0)<=1)return TX(only);
    if(op==ADD||op==RENAME){
        if(!valid_name(s))return TX(badName);
        if(op==RENAME&&id<=2)out->row[0].hidden&=~(1u<<(id-1));
        wcscpy(out->row[id].label,s);
    }
    out->row[id].hidden=(op==HIDE);
    if(op!=HIDE)for(int i=1;i<=(int)book.count;i++)
        if(i!=id&&live_id(i)&&same_label(book.row[i].label,out->row[id].label))
            return TX(taken);
    out->check=checksum(out);return NULL;
}
#endif
