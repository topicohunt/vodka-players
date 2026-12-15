/* Portable SVG backend for reviewing the production screen layout on Linux. */
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <locale.h>
#include "theme.h"
static void rect(int x,int y,int w,int h,int r,VPColor color,int stroke){
    if(stroke)printf("<rect x='%d' y='%d' width='%d' height='%d' rx='%d' fill='%s' %s='#%06x' stroke-width='%d'/>\n",x,y,w,h,r,"none",stroke?"stroke":"style",color,stroke);
    if(!stroke)printf("<rect x='%d' y='%d' width='%d' height='%d' rx='%d' fill='#%06x'/>\n",x,y,w,h,r,color);
}
static void circ(int x,int y,int r,VPColor color,int s){
    printf("<circle cx='%d' cy='%d' r='%d' %s='#%06x' stroke-width='%d'/>\n",x,y,r,s?"fill='none' stroke":"fill",color,s);
}
static void line(int x,int y,int xx,int yy,VPColor col,int weight){
    printf("<path d='M%d %dL%d %d' stroke='#%06x' stroke-linecap='round' stroke-width='%d'/>\n",x,y,xx,yy,col,weight);
}
static void arc(int x,int y,int w,int h,int start,int sweep,VPColor color,int s){
    double a=start*M_PI/180,b=(start+sweep)*M_PI/180;
    printf("<path d='M%f %f A%d %d 0 0 1 %f %f' fill='none' stroke='#%06x' stroke-linecap='round' stroke-width='%d'/>\n",
    x+w*.5*(1+cos(a)),y+h*.5*(1+sin(a)),w/2,h/2,x+w*.5*(1+cos(b)),y+h*.5*(1+sin(b)),color,s);
}
static void triangle(int x,int y,VPColor col){printf("<path d='M%d %d l12 7 -12 7 Z' fill='#%06x'/>\n",x,y,col);}
static void txt(const wchar_t *s,int x,int y,int w,int size,int kind,VPColor col,int align){
    const char*style=kind==3?"font-style='italic'":"";
    printf("<text font-family='%s' %s x='%d' y='%.1f' font-weight='%d' font-size='%d' fill='#%06x' text-anchor='%s'>%ls</text>\n",
         kind>=2?"Montserrat":"Inter",style,x+align*w/2,y+size*.35,kind>=2?900:kind?700:500,size,col,align==2?"end":align==1?"middle":"start",s);
}
#define MOCK_UI 1
#define _wcsicmp wcscasecmp
#define _wcsnicmp wcsncasecmp
#include <stddef.h>
#include "catalog.h"
static int label_width(int id){return (int)wcslen(book.row[id].label)*13+4;}
#include "panel.h"
int main(int argc,char **argv){
    setlocale(LC_CTYPE,"C.UTF-8");
    palette(L"obsidian;bogus=#112233;fg-muted=#ABCDEF;ok=#GGGGGG");
    assert(c[MUTED]==0xabcdef&&c[GOOD]==0x7fa68a);
    palette(L"");assert(!memcmp(c,themes[1],sizeof(c)));
    defaults();assert(validate(&book));
    Catalog next;
    for(int lang=0;lang<VP_LANGS;lang++){
        ui_lang=lang;defaults();assert(validate(&book));
        assert(!wcscmp(book.row[1].label,TX(firstName))&&!wcscmp(book.row[2].label,TX(secondName)));
        ui_lang=(lang+1)%VP_LANGS;localize_defaults();
        assert(validate(&book)&&!wcscmp(book.row[1].label,TX(firstName))&&!wcscmp(book.row[2].label,TX(secondName)));
    }
    ui_lang=0;defaults();
    assert(!change(&next,RENAME,1,L"Гость"));book=next;
    ui_lang=1;localize_defaults();
    assert(!wcscmp(book.row[1].label,L"Гость")&&!wcscmp(book.row[2].label,L"Lucia"));
    assert(!change(&next,ADD,3,L"Люсия"));book=next;
    ui_lang=0;localize_defaults();
    assert(!wcscmp(book.row[2].label,L"Lucia")&&!wcscmp(book.row[3].label,L"Люсия"));
    /* Unmarked rows from an existing catalog must survive every language. */
    defaults();book.row[0].hidden=0;book.check=checksum(&book);
    Catalog old=book;
    for(int lang=0;lang<VP_LANGS;lang++){
        ui_lang=lang;localize_defaults();
        assert(!memcmp(&book,&old,sizeof(old)));
    }
    ui_lang=0;defaults();
    assert(!wcscmp(book.row[1].label,L"Джейсон")&&!wcscmp(book.row[2].label,L"Люсия"));
    assert(!change(&next,RENAME,1,L"Алекс"));book=next;
    assert(!change(&next,RENAME,1,L"Джейсон"));book=next;
    assert(!change(&next,RENAME,2,L"Люсия"));book=next;
    assert(change(&next,ADD,3,L"Джейсон"));
    assert(!change(&next,ADD,3,L"Гость"));book=next;
    assert(!change(&next,HIDE,2,L""));book=next;
    assert(nth(0,1)==3&&nth(1,0)==2&&index_of(3)==1);
    assert(!change(&next,RECOVER,2,L""));book=next;
    assert(nth(0,1)==2&&live_id(2));
    assert(!change(&next,ADD,4,L"Друг"));book=next;
    assert(!change(&next,HIDE,4,L""));book=next;
    next.row[1].label[1]='x';assert(!validate(&next));
    assert(!change(&next,HIDE,3,L""));book=next;
    if(argc>1)ui_lang=atoi(argv[1]);
    wcscpy(saveinfo[1],TX(none));
    wcscpy(saveinfo[2],TX(none));
    wcscpy(saveinfo[3],TX(none));wcscpy(saveinfo[4],TX(none));
    book.row[0].hidden=AUTO_FIRST|AUTO_SECOND;localize_defaults();
    for(int i=0;i<6;i++){
        palette(presets[i]);assert(!memcmp(c,themes[i],sizeof(c)));
        for(int z=1;z<=8;z++){
            archive=z==8;tab=archive?SETTINGS:z<=3?z:PLAY;dialog=z<=3||archive?0:z-3;edit_id=2;keyfocus=dialog==HIDE?CANCEL:0;
            wcscpy(draft,book.row[2].label);
            coords();
            for(int j=1;j<MAXID;j++)if(areas[j].w)assert(at(areas[j].x+3,areas[j].y+2)==j);
            if(z==PLAY){
                assert(!at(270,434));
                assert(at(402,299)==ROW+1&&at(830,350)==ROW+1&&at(754,508)==START);
                for(int j=REMOVE;j<START;j++)assert(!areas[j].w);
                for(int j=0;j<2;j++){Box b=areas[EDITNAME+j];assert(at(b.x+17,b.y+16)==EDITNAME+j);}
            }
            if(z==SETTINGS||archive)assert(areas[REMOVE].w&&!areas[EDITNAME].w);
            if(dialog==HIDE)assert(keyfocus==CANCEL&&areas[CONFIRM].w);
            char n[96];snprintf(n,sizeof(n),"%d-%d.svg",z,i);
            freopen(n,"w",stdout);
            printf("<svg xmlns='http://www.w3.org/2000/svg' width='%d' height='%d' viewBox='0 0 %d %d'>\n",W,H,W,H);
            player=i==0?2:1;
            for(int k=0;k<5;k++)files[k]=tab==CHECK?(k>2):1;
            assert(complete()==(tab!=CHECK));panel();puts("</svg>");fflush(stdout);
        }
    }
    assert(!change(&next,RECOVER,3,L""));book=next;
    tab=PLAY;dialog=archive=0;coords();assert(rowid(2)==3&&areas[EDITNAME+2].w&&!areas[REMOVE+2].w);
    assert(!change(&next,HIDE,1,L""));book=next;
    assert(!change(&next,HIDE,3,L""));book=next;
    assert(change(&next,HIDE,2,L""));assert(nth(0,0)==2);
}
