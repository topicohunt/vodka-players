"""Lossless HUD glyph coverage, raster sizes and cache. No installed Windows fonts required."""
from pathlib import Path
import tempfile,subprocess
src=r'''
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <wchar.h>
#include <assert.h>
#include "vise.h"
typedef unsigned UINT;
typedef void *HDC,*HFONT,*HBITMAP;
typedef struct {int left,top,right,bottom;} RECT;
typedef struct {int biSize,biWidth,biHeight,biPlanes,biBitCount;} BITMAPINFOHEADER;
typedef struct {BITMAPINFOHEADER bmiHeader;} BITMAPINFO;
enum {CP_UTF8,MB_ERR_INVALID_CHARS,DT_SINGLELINE=1,DT_NOPREFIX=2,DT_RTLREADING=4,
      DT_CALCRECT=8,DT_NOCLIP=16,FW_NORMAL=400,FW_SEMIBOLD=600};
static int ui_lang,render_px,draws,objects,chosen_weight,fail;
static int made_width,made_height,origin_x,origin_y,expect_x,expect_y,rects;
static uint32_t *buffer;
static int MultiByteToWideChar(int a,int b,const char *s,int c,wchar_t*t,int n){
    int i=0;
    for(;s[i]&&i+1<n;i++)t[i]=s[i];
    t[i]=0;return i+1;
}
static void* alloc_gdi(int size){objects++;return calloc(size,1);}
static void free_gdi(void*obj){objects--;free(obj);}
#define CreateCompatibleDC(n) alloc_gdi(1)
#define DeleteDC(p) free_gdi(p)
#define DeleteObject(p) free_gdi(p)
#define CreateFontW(size,b,c,d,wt,...) (render_px=-(size),chosen_weight=(wt),alloc_gdi(1))
#define SelectObject(dc,what) ((void*)1)
#define SetBkMode(a,b) ((void)0)
#define SetTextColor(a,b) ((void)0)
#define GdiFlush() ((void)0)
static HBITMAP alloc_dib(BITMAPINFO *b,void **out){
    made_width=b->bmiHeader.biWidth;made_height=-b->bmiHeader.biHeight;
    if(fail)return NULL;
    *out=buffer=alloc_gdi(made_width*made_height*4);return buffer;
}
#define CreateDIBSection(dc,b,c,d,e,f) alloc_dib(b,d)
static uint8_t sample(int x,int y){
    if(x<2||y<2||x>=made_width-2||y>=made_height-2)return 0;
    if(x<6)return 255;
    return (uint8_t)((x+23*(y/4))&255);
}
static int DrawTextW(HDC dc,const wchar_t *s,int len,RECT *r,UINT flags){
    if(flags&DT_CALCRECT){r->bottom=render_px+5;r->right=render_px*8;return r->bottom;}
    draws++;
    for(int y=0;y<made_height;y++)for(int x=0;x<made_width;x++)
        buffer[made_width*y+x]=sample(x,y)*0x10101u;
    return 1;
}
#define VP_GLYPH_TEST
#include "glyph.h"
static uint8_t output[512][4096];
static void fill(void *u,float x,float y,float w,float h,float r,float g,float b,float a,float radius){
    assert((int)x==x&&(int)y==y&&(int)w==w&&(int)h==h);
    assert(r==1&&g==1&&b==1&&radius==0);
    rects++;
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        int dx=(int)x-origin_x+i,dy=(int)y-origin_y+j;
        assert(dx>=0&&dx<made_width&&dy>=0&&dy<made_height);
        assert(!output[dy][dx]);
        output[dy][dx]=(uint8_t)(a*255+.5f);
        assert(output[dy][dx]==sample(dx,dy));
    }
}
int main(void){
    vise_draw_api_v1 d={.draw_rect=fill};
    int heights[]={720,900,1080,1200,1440,1600,2160};
    for(int i=0;i<7;i++){
        d.viewport_height=heights[i];
        float px=d.viewport_height*29.f/1080;
        int n=(int)(px+.5f),pad=2+n/16,expectedWidth=n*8+2*pad,expectedHeight=n+5+2*pad;
        assert(!glyph_line("",n,700,400));
        for(int align=0;align<3;align++){
            memset(output,0,sizeof(output));rects=0;
            origin_x=(int)(1000.36f-align*.5f*expectedWidth+.5f);
            origin_y=(int)(200.22f+(px-expectedHeight)*.5f+.5f);
            assert(draw_system(&d,"Сменить профиль",1000.36f,200.22f,700,px,0xffffff,align));
            assert(!objects&&render_px==n&&draws==i+1&&chosen_weight==400);
            assert(made_width==expectedWidth&&made_height==expectedHeight);
            int ink=0;
            for(int y=0;y<expectedHeight;y++)for(int x=0;x<expectedWidth;x++){
                assert(output[y][x]==sample(x,y));ink+=output[y][x]!=0;
            }
            assert(rects<ink);
        }
    }
    GlyphLine *a=glyph_line("wide",60,246,600);
    assert(a&&render_px<=30&&a->width<=246&&chosen_weight==600&&!objects);
    assert(a==glyph_line("wide",60,246,600));
    assert(a!=glyph_line("wide",60,247,600));
    assert(a!=glyph_line("wide",60,246,400));
    ui_lang=1;assert(a!=glyph_line("wide",60,246,600));
    fail=1;assert(!glyph_line("Allocation error",19,350,400)&&!objects);fail=0;
    for(int j=0;j<90;j++){char label[32];snprintf(label,32,"Name %d",j);assert(glyph_line(label,18,200,400));}
    drop_glyphs();drop_glyphs();assert(!objects);
    puts("PASS: seven HUD sizes, integer pixel grid, exact 8-bit opacity round trip, 3 alignments, fit before rasterization, cache, eviction, failed allocations");
}
'''
with tempfile.TemporaryDirectory() as t:
    p=Path(t)/'check.c';p.write_text(src)
    subprocess.run(['gcc','-fsanitize=undefined','-I.',str(p),'-o',t+'/check'],check=True)
    subprocess.run([t+'/check'],check=True)
