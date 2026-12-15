#ifndef VP_ICON_MATCH
#define VP_ICON_MATCH
#include <stdint.h>
/* Coordinates in units of 1/1440 of the client height. The probe reads
   only the left part of the pause list, never the saved games. */
typedef struct {const uint32_t *p;int width,height,full_h,origin;} Probe;
typedef struct {int x,y;uint32_t ink;int cover,early,upper,duplicate,selected;uint32_t rail[12];} IconStyle;
enum { PROBE_Y=264,PROBE_BOTTOM=970,PROBE_RIGHT=728 };
static int physical(int unit,int h){return (unit*h+720)/1440;}
static uint32_t pixel_at(const Probe *p,int x,int y){
    int i=physical(x,p->full_h),j=physical(y,p->full_h)-p->origin;
    if(i<0||j<0||i>=p->width||j>=p->height)return 0;
    return p->p[j*p->width+i]&0xffffffu;
}
static int intensity(uint32_t c){return (int)(((c>>16)+2*((c>>8)&255)+(c&255))>>2);}
static int diff(int a,int b){return a>b?a-b:b-a;}
static uint32_t surround(const Probe *p,int x,int y){
    int r=0,g=0,b=0;
    for(int j=-18;j<=18;j+=6){
        uint32_t c=pixel_at(p,x,y+j);
        r+=c>>16;g+=(c>>8)&255;b+=c&255;
    }
    return ((r+3)/7<<16)|((g+3)/7<<8)|((b+3)/7);
}
static int edge(const Probe *p,int x,int y,int bg){
    int v=intensity(pixel_at(p,x,y));
    return bg<115?v-bg:bg-v;
}
/* Three narrow tracks, with spaces in between. The two slider glyphs
   have different knob styles. Fit to the tracks shared by both. */
static int tracks(const Probe *p,int x,int y,int bg){
    int score=0,good=0;
    for(int i=-13;i<=13;i+=13){
        for(int j=-16;j<=16;j+=32){
            int d=edge(p,x+i,y+j,bg);score+=d;
            if(d>19)good++;
        }
    }
    if(good<4)return 0;
    for(int j=-16;j<=16;j+=32){
        if(edge(p,x-7,y+j,bg)>55||edge(p,x+7,y+j,bg)>55)return 0;
    }
    for(int i=-13;i<=13;i+=13)for(int j=-21;j<=21;j+=42)
        if(edge(p,x+i,y+j,bg)>55)return 0;
    return score;
}
static int text_run(const Probe *p,int x,int y,int bg,int length,int *ink){
    int cells=0,most=0;
    for(int dx=34;dx<34+length;dx+=20){
        int count=0;
        for(int i=0;i<20;i+=2)for(int j=-7;j<=9;j+=2){
            int d=edge(p,x+dx+i,y+j,bg);
            if(d>18)count++;
            if(d>most){most=d;*ink=(int)pixel_at(p,x+dx+i,y+j);}
        }
        if(count>=4)cells++;
    }
    return cells;
}
/* Look for the focus stripe in clear margins, away from glyphs and letters.
   The 96-unit pitch is fixed relative to the Settings anchor. A bright
   title, dot or icon alone must not count as a selected row. */
static int stripe(const Probe *p,int x,int y){
    int dark=intensity(surround(p,x-49,y)),hits=0;
    for(int dy=-29;dy<=29;dy+=58){
        for(int dx=-30;dx<=330;dx+=90){
            int c=intensity(pixel_at(p,x+dx,y+dy));
            if(c>54&&c>dark+22)hits++;
        }
    }
    return hits>=8;
}
static int top_rows(const Probe *p,int x,int y,int *tone,int *lit){
    int n=0,light=0;
    for(int i=1;i<=6;i++){
        int cy=y-96*i,ink=0;
        int bg=intensity(surround(p,x-30,cy));
        if(stripe(p,x,cy))light=light?-1:i; /* two upper stripes = transition */
        if(text_run(p,x,cy,bg,80,&ink)>=3){
            n++;
            if(bg<95&&intensity((uint32_t)ink)>intensity((uint32_t)*tone))*tone=ink;
        }
    }
    *lit=light;
    return n;
}
/* Resolve the anchor from untouched rows only. Even before Settings and
   the profile row appear, aligned icons, captions, gaps and the focus
   stripe can identify the pause list. No key alone can draw anything. */
static int upper_list(const Probe *p,int x,int y){
    int valid=0;
    for(int i=2;i<=6;i++){
        int cy=y-i*96,ink=0,marks=0;
        int bg=intensity(surround(p,x-30,cy));
        if(text_run(p,x,cy,bg,80,&ink)<2)continue;
        if(diff(intensity(pixel_at(p,x+35,cy-30)),bg)>33||
           diff(intensity(pixel_at(p,x+35,cy+30)),bg)>33)continue;
        for(int a=-16;a<=16;a+=3)for(int b=-16;b<=16;b+=3)
            if(edge(p,x+a,cy+b,bg)>20)marks++;
        if(marks>=5)valid++;
    }
    return valid;
}
/* Read the narrow gaps above and below the bar. No pixel from the
   overlaid row participates in the next background estimate. */
static uint32_t panel_tint(const Probe *p,int x,int y){
    int r=0,g=0,b=0;
    for(int i=-18;i<=18;i+=6){
        uint32_t c=pixel_at(p,x+i,y);
        r+=c>>16;g+=(c>>8)&255;b+=c&255;
    }
    return ((r+3)/7<<16)|((g+3)/7<<8)|((b+3)/7);
}
static int locate_icon(const Probe *p,int previous_x,int previous_y,int masking,int opening,IconStyle *out){
    if(!p||!p->p||p->full_h<640||p->full_h>5000)return 0;
    int x0=0,y0=0,best=0;
    int minx=previous_x?previous_x-4:43,maxx=previous_x?previous_x+4:128;
    int miny=previous_y?previous_y-96-4:789,maxy=previous_y?previous_y-96+4:832;
    for(int x=minx;x<=maxx;x++){
        int bg=intensity(pixel_at(p,x,776));
        if(bg>96&&bg<151)continue;
        for(int y=miny;y<=maxy;y++){
            if(edge(p,x,y-16,bg)<17)continue;
            int k=tracks(p,x,y,bg);
            if(k>best){best=k;x0=x;y0=y;}
        }
    }
    int header_ink=0;
    int header=best>=122&&text_run(p,x0,y0,intensity(surround(p,x0+24,y0)),160,&header_ink)>=2;
    if(!header){
        if(!opening&&!previous_x)return 0;
        x0=previous_x?previous_x:85;y0=previous_y?previous_y-96:810;
        if(upper_list(p,x0,y0+96)<4)return 0;
    }
    int x=previous_x?previous_x:(diff(x0,85)<=6?85:x0);
    int y=previous_y?previous_y:(diff(y0,810)<=5?906:y0+96);
    int other=0,tone=0,ink=0;
    int rows=top_rows(p,x,y,&tone,&other);
    if(rows<3||(!header&&!other&&!previous_x))return 0;
    int bg=intensity(surround(p,x-30,y));
    int letters=text_run(p,x,y,bg,260,&ink);
    int selected=stripe(p,x,y);
    int lower=0;
    if(!previous_x&&!opening&&!selected){
        for(int i=-2;!lower&&i<=2;i++)for(int j=-2;j<=2;j++)
            if(tracks(p,x+i,y+j,bg)>122)lower=1;
        if(!lower||letters<2)return 0;
    }
    int early=opening&&(!header||letters<2);
    /* Focus is determined from the six untouched native entries. Never
       interpret a previously drawn custom highlight as the current focus. */
    int normal=other!=0;
    if(!normal&&!selected&&!previous_x)return 0;
    if(!normal&&!selected&&masking&&!letters&&!opening)return 0;
    uint32_t fg=(normal||!selected)?0xe9e9ee:0x22232e;
    if(normal&&intensity((uint32_t)tone)<128&&tone>0)fg=(uint32_t)tone;
    IconStyle style={.x=x,.y=y,.ink=fg,.cover=normal,.early=early,
                     .upper=other,.duplicate=selected&&normal,.selected=selected};
    for(int j=0;j<2;j++)for(int i=0;i<6;i++){
        uint32_t rgb=panel_tint(p,x+12+108*i,y+(j?48:-48));
        if(intensity(rgb)>110)return 0;
        style.rail[j*6+i]=rgb;
    }
    *out=style;return 1;
}
#endif
