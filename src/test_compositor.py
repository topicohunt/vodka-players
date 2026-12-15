"""Feed native text metrics back into the real HUD compositor. Only synthetic
draw buffers and numeric assertions. No source pixels or masks saved."""
import ctypes as C,sys,subprocess,tempfile
from pathlib import Path
src=r'''
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
typedef int32_t LONG;
typedef uint32_t DWORD;
#define InterlockedExchange(a,b) __atomic_exchange_n(a,b,__ATOMIC_SEQ_CST)
#define InterlockedCompareExchange(a,b,c) (*(a))
#include "switch_ui.h"
#include "icon_match.h"
#include "row_mask.h"
#include "icon_draw.h"
static Session cache;
static int lines,labels,squares;
static int counts[2],lo[2],hi[2],tone[2],scr[2],height;
static void fill(void *u,float x,float y,float w,float h,float r,float g,float b,float a,float radius){
    double z=1440./height;
    if(fabs(w*z-46)<1&&fabs(h*z-46)<1)squares++;
    for(int j=0;j<2;j++){
        float cy=(810+j*96)/z,cx=85/z;
        if(x<=cx&&cx<x+w&&y<=cy&&cy<y+h&&h>1&&radius==0)scr[j]=(int)(r*255+.5);
        if(h==1&&fabs(y-cy)*z<26&&x>=113/z&&a>.32){
            counts[j]++;
            if((int)y<lo[j])lo[j]=(int)y;
            if((int)y>hi[j])hi[j]=(int)y;
        }
    }
}
static void line(void*u,float x,float y,float i,float j,float r,float g,float b,float a,float t){
    lines++;tone[1]=(int)(r*255+.5f);
}
static void text(void*u,float x,float y,vise_str_view_t s,float sc,float r,float g,float b,float a,int align){labels++;}
static void measure(void *u,vise_str_view_t s,float sc,float *w,float *h){*w=110;*h=16;}
int check(const uint32_t *p,int w,int h,int *a){
    int origin=physical(PROBE_Y,h);
    Probe f={p+origin*w,w,physical(PROBE_BOTTOM,h)-origin,h,origin};
    IconStyle style={0};
    if(!locate_icon(&f,0,0,0,1,&style))return -1;
    memset(&cache,0,sizeof(cache));remember_rows(&cache,&f,&style);
    if(cache.mask_height!=h)return -2;
    cache.icon_x=85;cache.icon_y=906;cache.icon_stamp=10;
    for(int j=0;j<12;j++)cache.rail[j]=style.rail[j];
    a[0]=cache.caption[0].n;a[1]=cache.caption[1].n;
    height=h;
    vise_draw_api_v1 d={sizeof(d),NULL,(float)(h*16/9),h,fill,NULL,line,text,measure};
    for(int frame_index=0;frame_index<72;frame_index++){
        /* Observer may still be one frame behind. Both entry paths. */
        int on=frame_index%2==0;
        cache.upper=frame_index%2==0?1:0;cache.cover=cache.upper;
        cache.choice=(frame_index%4<2)?(on?TO_PROFILE:TO_SETTINGS):(on?AT_PROFILE:AT_SETTINGS);
        counts[0]=counts[1]=0;lo[0]=lo[1]=9999;hi[0]=hi[1]=0;
        lines=labels=squares=0;scr[0]=scr[1]=-1;
        show_swap(&d,&cache,11);
        if(labels||squares||lines!=6)return -3;
        if(on&&(scr[1]<180||tone[1]>100))return -4;
        if(!on&&(scr[1]>80||tone[1]<170))return -5;
        if(!counts[1])return -6;
        if(frame_index<2){
            if(!counts[0]||(on?scr[0]>80:scr[0]<180))return -7;
            a[2]=hi[0]-lo[0]+1;a[3]=hi[1]-lo[1]+1;
        }
    }
    cache.mask_height=-h;
    for(int sel=0;sel<=1;sel++){
        cache.upper=sel?1:0;cache.choice=sel?TO_PROFILE:TO_SETTINGS;
        lines=labels=squares=0;scr[0]=scr[1]=-1;
        show_swap(&d,&cache,11);
        if(labels!=2||squares||lines!=9)return -8;
        if(sel?(scr[1]<180||scr[0]>80):(scr[0]<180||scr[1]>80))return -9;
    }
    return 1;
}
'''
if len(sys.argv)<2:
    print('Optional: pass a neutral Esc screenshot with both lower captions visible')
else:
    from PIL import Image
    with tempfile.TemporaryDirectory() as d:
        p=Path(d)/'check.c';p.write_text(src)
        subprocess.run(['gcc','-fPIC','-O2','-shared','-I.',str(p),'-o',d+'/p.so','-lm'],check=True)
        lib=C.CDLL(d+'/p.so')
        im=Image.open(sys.argv[1]).convert('RGB')
        for h in [720,900,1080,1200,1440,1600,2160]:
            w=round(h*im.width/im.height)
            a=(C.c_int*4)()
            result=lib.check(im.resize((w,h)).tobytes('raw','BGRX'),w,h,a)
            assert result==1,(h,result,list(a))
            assert abs(a[2]-a[3])<=max(3,h//500),(h,list(a))
            print('PASS: height',h,'glyph heights',a[2],a[3],'72 alternating selections and fallback, no dark icon patch')
