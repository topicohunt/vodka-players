"""Check the real menu draw calls, including the first opaque pass."""
from pathlib import Path
import tempfile,subprocess
code=r'''
#include <stdint.h>
#include <assert.h>
typedef int32_t LONG;
#include "switch_ui.h"
static int width,height,draws;
static void rect(void *ctx,float x,float y,float w,float h,float r,float g,float b,float a,float radius){
    assert(a==1 && w>0 && h>0);
    if(!draws++){
        assert(x==0 && y==0 && width==w && height==h && radius==0);
        assert((int)(r*255+.5)==32 && (int)(g*255+.5)==33 && (int)(b*255+.5)==44);
    }
}
static void line(void*u,float x,float y,float i,float j,float r,float g,float b,float a,float thick){
    assert(draws&&a==1&&thick>0);
}
static void text(void*u,float x,float y,vise_str_view_t s,float scale,float r,float g,float b,float a,int align){
    assert(draws&&a==1&&s.len&&scale>0);
}
static void measure(void *u,vise_str_view_t s,float scale,float *w,float *h){*w=5*s.len*scale;*h=16*scale;}
int main(void){
    int sizes[][2]={{1280,720},{1920,1080},{2560,1440},{3440,1440},{3840,2160},{5120,1440},{1365,767},{1024,768}};
    int count=0;
    for(ui_lang=0;ui_lang<VP_LANGS;ui_lang++)for(int k=0;k<8;k++)for(int pad=0;pad<=1;pad++){
        width=sizes[k][0];height=sizes[k][1];
        vise_draw_api_v1 d={sizeof(d),NULL,width,height,rect,NULL,line,text,measure};
        Menu m={.n=1,.pad=pad};
        strcpy(m.current,TX(firstName));
        for(int i=0;i<23;i++)strcpy(m.others[i].name,TX(secondName));
        for(int mode=0;mode<6;mode++){
            m.screen=mode<4?PICK+mode:PICK;
            m.n=mode==4?0:mode==5?23:1;
            m.selected=mode==5?16:0;
            draws=0;paint_menu(&m,&d);assert(draws>=2);count++;
        }
    }
    assert(count==1344);
    printf("PASS: %d opaque first-pass checks across 8 viewports, 14 locales, 2 inputs, 6 states\n",count);
}
'''
with tempfile.TemporaryDirectory() as t:
    p=Path(t)/'check.c'
    p.write_text(code)
    subprocess.run(['gcc','-O2','-Wall','-Werror','-Wno-unused-function','-fsanitize=undefined','-fno-sanitize-recover=all','-I.',str(p),'-o',t+'/check'],check=True)
    subprocess.run([t+'/check'],check=True)
