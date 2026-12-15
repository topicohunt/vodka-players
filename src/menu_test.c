/* Exercise the native view and navigation without starting a game. */
#include <stdint.h>
#include <assert.h>
#include <stdlib.h>
typedef int32_t LONG;
#include "switch_ui.h"
typedef uint32_t DWORD;
#define InterlockedCompareExchange(a,b,c) (*(a))
#include "icon_draw.h"
static unsigned hexcolor(float r,float g,float b){
    return ((unsigned)(r*255+.5)<<16)|((unsigned)(g*255+.5)<<8)|(unsigned)(b*255+.5);
}
static void fill(void *u,float x,float y,float w,float h,float r,float g,float b,float a,float radius){
    printf("<rect x='%g' y='%g' width='%g' height='%g' fill='#%06x' opacity='%g' rx='%g'/>",x,y,w,h,hexcolor(r,g,b),a,radius);
}
static void line(void*u,float x,float y,float i,float j,float r,float g,float b,float a,float thick){
    printf("<path d='M%g %gL%g %g' stroke='#%06x' stroke-width='%g' fill='none'/>",x,y,i,j,hexcolor(r,g,b),thick);
}
static void measure(void *u,vise_str_view_t s,float scale,float *w,float *h){
    int n=0;for(size_t i=0;i<s.len;i++)if((s.data[i]&0xc0)!=0x80)n++;
    *w=scale*8.6f*n;*h=16.f*scale;
}
static void text(void*u,float x,float y,vise_str_view_t s,float scale,float r,float g,float b,float a,int align){
    float size=16*scale;
    printf("<text x='%g' y='%g' font-family='Inter' font-size='%g' font-weight='%d' text-anchor='%s' fill='#%06x'>%s</text>",x,y+.79*size,size,size>38?700:500,align==1?"middle":align==2?"end":"start",hexcolor(r,g,b),s.data);
}
static void export_ui(Menu *m,const char *name){
    vise_draw_api_v1 d={sizeof(d),NULL,1920,1080,fill,NULL,line,text,measure};
    assert(freopen(name,"w",stdout));
    printf("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 1920 1080' width='1440' height='810'>"
       "<rect width='1920' height='1080' fill='#ff00ff'/>");
    paint_menu(m,&d);puts("</svg>");fflush(stdout);
}
static void icon_example(int moved){
    assert(freopen(moved?"Back.svg":"Esc.svg","w",stdout));
    printf("<svg xmlns='http://www.w3.org/2000/svg' width='720' height='242' viewBox='0 748 720 242'>"
           "<rect x='0' y='748' width='720' height='242' fill='#20212c'/>"
           "<defs><linearGradient id='focus'><stop offset='0' stop-color='#dedee0'/><stop offset='.38' stop-color='#dedee0'/>"
           "<stop offset='1' stop-color='#464753'/></linearGradient></defs>"
           "<rect x='43' y='864' width='640' height='85' fill='url(#focus)'/>");
    if(moved)printf("<rect x='43' y='768' width='640' height='85' fill='url(#focus)'/>");
    printf("<g stroke='%s' stroke-width='3' fill='%s'>"
           "<path d='M72 793V828 M85 793V828 M98 793V828'/>"
           "<circle cx='72' cy='807' r='4.4'/><circle cx='85' cy='813' r='4.4'/><circle cx='98' cy='803' r='4.4'/></g>",moved?"#42424b":"#e0e0e5",moved?"#dedee0":"#20212c");
    vise_draw_api_v1 d={sizeof(d),NULL,3440,1440,fill,NULL,line,text,measure};
    Session v={.icon_stamp=1,.icon_x=85,.icon_y=906};
    v.upper=moved?1:0;v.cover=moved;v.choice=moved?AT_SETTINGS:AT_PROFILE;
    for(int i=0;i<12;i++)v.rail[i]=0x20212c;
    show_swap(&d,&v,3);
    float c=moved?.26f:.88f;
    text(NULL,118,793,view(TX(options)),2.06f,c,c,c+.02f,1,0);

    puts("</svg>");fflush(stdout);
}
static int hit(Menu *m,unsigned keys){assert(navigate(m,0)==0);return navigate(m,keys);}
int main(int argc,char **argv){
    if(argc>1)ui_lang=atoi(argv[1]);
    icon_example(0);icon_example(1);
    Session s={.version=VP_VERSION,.count=2,.owner=1,.list={{1,""},{2,""}}};
    strcpy(s.list[0].name,TX(firstName));strcpy(s.list[1].name,TX(secondName));
    Menu m;
    assert(prepare_menu(&m,&s)&&m.screen==PICK&&m.n==1&&!strcmp(m.current,TX(firstName)));
    assert(m.others[0].id==2&&!strcmp(m.others[0].name,TX(secondName)));
    assert(!navigate(&m,OK_KEY)&&m.screen==PICK);
    m.pad=1;export_ui(&m,"Players.svg");
    assert(!navigate(&m,0));
    assert(!click(&m,100,202,1920,1080));
    assert(hit(&m,OK_KEY)==0&&m.screen==QUESTION&&!m.yes);
    export_ui(&m,"Confirm.svg");
    assert(!navigate(&m,OK_KEY));assert(!hit(&m,OK_KEY)&&m.screen==PICK);
    assert(prepare_menu(&m,&s));assert(hit(&m,RETURN_KEY)==-1);
    assert(!hit(&m,OK_KEY));assert(!hit(&m,NAV_RIGHT));assert(m.yes);
    assert(hit(&m,OK_KEY)==2&&m.screen==SENT);assert(!hit(&m,OK_KEY));
    s.owner=2;assert(prepare_menu(&m,&s));assert(!strcmp(m.current,TX(secondName))&&m.others[0].id==1);
    assert(!navigate(&m,0));assert(!navigate(&m,click(&m,200,290,1920,1080))&&m.screen==QUESTION);
    assert(!navigate(&m,0));assert(navigate(&m,click(&m,400,NO_Y+STEP+28,1920,1080))==1);
    s.owner=1;s.count=1;assert(prepare_menu(&m,&s)&&!m.n&&m.screen==PICK);
    assert(hit(&m,OK_KEY)==0&&m.screen==PICK);
    s.count=24;
    for(int i=2;i<24;i++){s.list[i].id=i+1;snprintf(s.list[i].name,100,"Гость %d",i);}
    assert(prepare_menu(&m,&s)&&m.n==23);
    assert(!hit(&m,NAV_UP)&&m.selected==22);assert(!hit(&m,OK_KEY)&&m.screen==QUESTION);
    assert(!hit(&m,NAV_RIGHT));assert(hit(&m,OK_KEY)==24);
    assert(prepare_menu(&m,&s));assert(!navigate(&m,0));
    assert(!click(&m,490,930,3440,1080)&&m.selected==8);
    assert(!click(&m,490,930,3440,1080)&&m.selected==16);
    assert(!click(&m,60,930,3440,1080)&&m.selected==8);
    assert(!click(&m,700,290,3440,1080));
    assert(click(&m,100,145,1280,540)==OK_KEY&&m.others[m.selected].id==10);
    assert(click(&m,3360,1010,3440,1080)==RETURN_KEY);
    s.list[2].id=1;assert(!prepare_menu(&m,&s));
    return 0;
}
