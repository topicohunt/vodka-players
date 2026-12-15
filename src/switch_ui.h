/* Shared game HUD and off-line renderer. The VISE pause command opens this UI. */
#include "vise.h"
#include <stdio.h>
#include <string.h>
#include "session.h"
#define VP_NARROW
#include "messages.h"
#include "glyph.h"
#include "pause_theme.h"
enum { PICK=1, QUESTION, SENT, FAILED };
#include "controls.h"
typedef struct {
    int screen,selected,yes,n,armed,pad;
    Profile others[VP_COUNT];
    char current[100];
} Menu;
static vise_str_view_t view(const char *s){return (vise_str_view_t){s,strlen(s)};}
static int prepare_menu(Menu *m,const Session *s){
    if(!s||s->version!=VP_VERSION||s->count<1||s->count>VP_COUNT)return 0;
    memset(m,0,sizeof(*m));
    for(int i=0;i<s->count;i++){
        const Profile *p=&s->list[i];
        if(p->id<1||p->id>128||!p->name[0]||!memchr(p->name,0,sizeof(p->name)))return 0;
        for(int j=0;j<i;j++)if(p->id==s->list[j].id)return 0;
        if(p->id==s->owner)strcpy(m->current,p->name);
        else m->others[m->n++]=*p;
    }
    m->screen=PICK;
    return m->current[0]!=0;
}
/* Returns -1 for cancellation, 0 to stay, or the chosen immutable player ID.
   Require a neutral input frame after each transition and directional move. */
static int navigate(Menu *m,unsigned keys){
    if(!keys){m->armed=1;return 0;}
    if(!m->armed)return 0;
    m->armed=0;
    if(m->screen==SENT)return 0;
    if(m->screen==QUESTION&&(keys&RETURN_KEY)){
        m->screen=PICK;m->yes=0;return 0;
    }
    if(keys&RETURN_KEY)return -1;
    if(m->screen==FAILED)return (keys&OK_KEY)?-1:0;
    if(m->screen==PICK){
        if(!m->n)return 0;
        if(keys&NAV_UP)m->selected=(m->selected+m->n-1)%m->n;
        else if(keys&NAV_DOWN)m->selected=(m->selected+1)%m->n;
        else if(keys==OK_KEY){m->yes=0;m->screen=QUESTION;}
    }else if(m->screen==QUESTION){
        if(keys&(NAV_UP|NAV_LEFT))m->yes=0;
        else if(keys&(NAV_DOWN|NAV_RIGHT))m->yes=1;
        else if(keys==OK_KEY){
            if(!m->yes){m->screen=PICK;return 0;}
            m->screen=SENT;
            return m->others[m->selected].id;
        }
    }
    return 0;
}
enum { PER_PAGE=8, WIDTH=570, ROW_Y=248, STEP=72, NO_Y=516, ROW_H=64, MENU_EM=27 };
static float scale_for(float w,float h){return h/1080.f<w/980.f?h/1080.f:w/980.f;}
static unsigned click(Menu *m,float x,float y,float width,float height){
    float z=scale_for(width,height);
    if(!m->armed||z<=0||m->screen==SENT)return 0;
    x/=z;y=(y-height/2)/z+540;
    if(y>=984&&y<1050&&x>width/z-180)return RETURN_KEY;
    if(x<34||x>=WIDTH-34)return 0;
    if(m->screen==PICK){
        int first=(m->selected/PER_PAGE)*PER_PAGE;
        for(int i=first;i<m->n&&i<first+PER_PAGE;i++){
            int top=ROW_Y+(i-first)*STEP;
            if(y>=top&&y<top+ROW_H){m->selected=i;return OK_KEY;}
        }
        if(m->n>PER_PAGE&&y>=896&&y<962){
            int pages=(m->n+PER_PAGE-1)/PER_PAGE;
            if(x<130||x>WIDTH-130)m->selected=((first/PER_PAGE+pages+(x<130?-1:1))%pages)*PER_PAGE;
        }
    }
    if(m->screen==QUESTION){
        for(int i=0;i<2;i++)if(y>=NO_Y+i*STEP&&y<NO_Y+i*STEP+ROW_H){m->yes=i;return OK_KEY;}
    }
    return 0;
}
typedef struct {const vise_draw_api_v1 *d;float x,y,s,base;} Canvas;
static void divider(Canvas p,int y){
    opaque_rect(p.d,p.x+36*p.s,p.y+y*p.s,(WIDTH-72)*p.s,p.s,ESC_RULE);
}
static void label(Canvas p,int x,int y,int maxw,float size,unsigned color,int center,const char *s){
    const vise_draw_api_v1 *d=p.d;
    if(draw_system(d,s,p.x+x*p.s,p.y+y*p.s,maxw*p.s,size*p.s,color,center))return;
    float scale=size*p.s/p.base,w=0,h=0;
    d->measure_text(d->ctx,view(s),scale,&w,&h);
    if(w>maxw*p.s)scale*=maxw*p.s/w;
    d->draw_text(d->ctx,p.x+x*p.s,p.y+y*p.s,view(s),scale,
        ((color>>16)&255)/255.f,((color>>8)&255)/255.f,(color&255)/255.f,1,center);
}
static void stroke(Canvas p,int x,int y,int x2,int y2,unsigned c,float t){
    p.d->draw_line(p.d->ctx,p.x+x*p.s,p.y+y*p.s,p.x+x2*p.s,p.y+y2*p.s,
         ((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,1,t*p.s);
}
static void arrow(Canvas p,int x,int y,int dir,int len,unsigned color){
    stroke(p,x,y,x-dir*len,y,color,2.6f);
    stroke(p,x+dir,y,x-dir*7,y-7,color,2.6f);
    stroke(p,x+dir,y,x-dir*7,y+7,color,2.6f);
}
static void option(Canvas p,int y,int on,const char *name,int more){
    unsigned color=on?ESC_DARK:ESC_TEXT;
    if(on)focus_bar(p.d,p.x+34*p.s,p.y+y*p.s,(WIDTH-68)*p.s,ROW_H*p.s);
    label(p,58,y+18,410,MENU_EM,color,0,name);
    if(on&&more){
        stroke(p,495,y+22,505,y+32,0xffffff,3);
        stroke(p,505,y+31,495,y+42,0xffffff,3);
    }
}
static void hint(Canvas p,int x,const char *name,const char *button,int pad){
    int width=pad?34:73;
    label(p,x-width-14,1000,177,22,0xffffff,2,name);
    p.d->draw_rect(p.d->ctx,p.x+(x-width)*p.s,p.y+996*p.s,width*p.s,34*p.s,1,1,1,1,(pad?17:5)*p.s);
    label(p,x-width/2,1001,width-8,20,ESC_PANEL,1,button);
}
static void paint_menu(const Menu *m,const vise_draw_api_v1 *d){
    float w=d->viewport_width,h=d->viewport_height,base=0,tmp=0;
    d->measure_text(d->ctx,view("Аа"),1,&tmp,&base);
    if(base<1)base=16;
    float z=scale_for(w,h);
    Canvas p={d,0,(h-1080*z)/2,z,base};
    pause_surface(d);
    opaque_rect(d,0,p.y+973*z,w,h-(p.y+973*z),ESC_FOOT);
    /* A low-contrast outline of the swap symbol in the empty right field. */
    if(w/z>1220){
        int cx=(int)(WIDTH+(w/z-WIDTH)/2),cy=486;
        const int shape[][2]={{-225,-54},{118,-54},{45,19},{94,68},{251,-89},
                              {94,-246},{45,-197},{118,-124},{-225,-124},{-225,-54}};
        for(int dir=-1;dir<=1;dir+=2)for(int i=1;i<10;i++)
            stroke(p,cx+shape[i-1][0]*dir,cy+(shape[i-1][1]-22)*dir,
                   cx+shape[i][0]*dir,cy+(shape[i][1]-22)*dir,ESC_MOTIF,3);
    }
    arrow(p,78,76,1,26,ESC_ACCENT);
    arrow(p,52,87,-1,26,ESC_ACCENT);
    label(p,97,68,437,MENU_EM,0xffffff,0,TX(change));
    divider(p,138);
    if(m->screen==PICK){
        label(p,58,188,224,MENU_EM,ESC_TEXT,0,m->current);
        stroke(p,295,202,302,209,ESC_ACCENT,3);
        stroke(p,301,209,315,193,ESC_ACCENT,3);
        label(p,327,190,201,23,ESC_MUTED,0,TX(active));
        int start=(m->selected/PER_PAGE)*PER_PAGE;
        for(int i=start;i<m->n&&i<start+PER_PAGE;i++)
            option(p,ROW_Y+(i-start)*STEP,m->selected==i,m->others[i].name,1);
        if(!m->n)label(p,58,270,459,MENU_EM,ESC_MUTED,0,TX(nextTime));
        if(m->n>PER_PAGE){
            char pages[32];snprintf(pages,sizeof(pages),"%d / %d",m->selected/PER_PAGE+1,(m->n+PER_PAGE-1)/PER_PAGE);
            arrow(p,62,929,-1,30,0xffffff);arrow(p,508,929,1,30,0xffffff);
            label(p,WIDTH/2,914,250,27,0xffffff,1,pages);
        }
    }else if(m->screen==QUESTION){
        char name[256];
        snprintf(name,sizeof(name),TX(to),m->others[m->selected].name);
        label(p,38,175,WIDTH-76,MENU_EM,0xffffff,0,name);
        label(p,38,233,WIDTH-76,MENU_EM,ESC_TEXT,0,TX(restart));
        label(p,38,282,WIDTH-76,MENU_EM,ESC_TEXT,0,TX(loss));
        label(p,38,318,WIDTH-76,MENU_EM,ESC_TEXT,0,TX(lossEnd));
        label(p,38,368,WIDTH-76,MENU_EM,ESC_TEXT,0,TX(home));
        divider(p,428);
        label(p,38,458,WIDTH-76,MENU_EM,0xffffff,0,TX(continue));
        option(p,NO_Y,!m->yes,TX(no),0);
        option(p,NO_Y+STEP,m->yes,TX(yes),0);
    }else{
        int sent=m->screen==SENT;
        label(p,42,184,488,MENU_EM,0xffffff,0,sent?TX(restarting):TX(failed));
        label(p,42,249,488,26,ESC_TEXT,0,sent?TX(loading):TX(seeLog));
    }
    if(m->screen!=SENT){
        int edge=(int)(w/z)-54;
        hint(p,edge,TX(back),m->pad?"B":"Esc",m->pad);
        if(m->screen==QUESTION||(m->screen==PICK&&m->n))
            hint(p,edge-(m->pad?165:205),TX(select),m->pad?"A":"Enter",m->pad);
    }
}
