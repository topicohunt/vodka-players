#ifndef VP_GLYPH
#define VP_GLYPH
/* Rasterize on the pixel grid of the actual HUD. The VISE texture atlas is
   only a fallback. Retain the antialiased coverage of each glyph at 1:1. */
#if (defined(_WIN32) && defined(VP_RENDERER)) || defined(VP_GLYPH_TEST)
typedef struct {uint16_t x,w,y,h;uint8_t alpha;} GlyphRun;
typedef struct {char text[272];int lang,width,height,px,limit,weight,n;GlyphRun *runs;} GlyphLine;
static GlyphLine glyph_cache[64];
static unsigned glyph_cursor;
static void drop_glyphs(void){
    for(int i=0;i<64;i++){free(glyph_cache[i].runs);glyph_cache[i]=(GlyphLine){0};}
    glyph_cursor=0;
}
/* Merge equal coverage spans vertically. All coordinates and all sizes
   stay integral. No interpolation of the bitmap at drawing time. */
static GlyphRun *pack_glyph(const uint32_t *pixels,int w,int h,int *count){
    *count=0;
    if(!pixels||w<1||w>4096||h<1||h>512)return NULL;
    int *above=calloc((size_t)w,sizeof(int));
    if(!above)return NULL;
    int n=0,capacity=1024;
    GlyphRun *runs=malloc(capacity*sizeof(*runs));
    if(!runs){free(above);return NULL;}
    for(int y=0;y<h;y++){
        const uint32_t *row=pixels+y*w;
        for(int x=0;x<w;){
            unsigned value=(row[x]>>8)&255;
            int start=x++;
            while(x<w&&((row[x]>>8)&255)==value)x++;
            if(!value)continue;
            int a=above[start]-1;
            if(a>=0&&runs[a].y+runs[a].h==y&&runs[a].w==x-start&&runs[a].alpha==value){
                runs[a].h++;continue;
            }
            if(n>=capacity){
                if(capacity>=131072){free(runs);free(above);return NULL;}
                capacity*=2;
                GlyphRun *tmp=realloc(runs,capacity*sizeof(*runs));
                if(!tmp){free(runs);free(above);return NULL;}
                runs=tmp;
            }
            runs[n]=(GlyphRun){(uint16_t)start,(uint16_t)(x-start),(uint16_t)y,1,(uint8_t)value};
            above[start]=++n;
        }
    }
    free(above);
    if(!n){free(runs);return NULL;}
    *count=n;return runs;
}
static GlyphLine *glyph_line(const char *text,int px,int limit,int weight){
    if(px<1||px>256||limit<8||limit>4096||strlen(text)>=272)return NULL;
    for(int i=0;i<64;i++){
        GlyphLine *a=&glyph_cache[i];
        if(a->runs&&a->lang==ui_lang&&a->px==px&&a->limit==limit&&a->weight==weight&&
           !strcmp(a->text,text))return a;
    }
    wchar_t t[272];int len=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text,-1,t,272);
    if(len<2)return NULL;
    const wchar_t *face=L"Segoe UI";int rtl=0;
    for(int i=0;i<len;i++){
        if(t[i]>=0x600&&t[i]<0x700)rtl=1;
        if(t[i]>=0x3000&&t[i]<=0x9fff)face=ui_lang==9?L"Yu Gothic UI":ui_lang==12?L"Microsoft JhengHei UI":L"Microsoft YaHei UI";
        if(t[i]>=0xac00&&t[i]<=0xd7af)face=L"Malgun Gothic";
    }
    HDC dc=CreateCompatibleDC(NULL);
    if(!dc)return NULL;
    UINT flags=DT_SINGLELINE|DT_NOPREFIX|(rtl?DT_RTLREADING:0);
    GlyphLine *result=NULL;
    int size=px,pad=2+px/16;
    for(int attempt=0;attempt<5&&size>=6;attempt++){
        HFONT font=CreateFontW(-size,0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,face);
        if(!font)break;
        HFONT oldfont=SelectObject(dc,font);
        if(!oldfont){DeleteObject(font);break;}
        RECT r={0,0,0,0};
        int ok=DrawTextW(dc,t,-1,&r,flags|DT_CALCRECT);
        int w=r.right+2*pad,h=r.bottom+2*pad;
        if(!ok||w<1||h<1||h>512||w>limit){
            SelectObject(dc,oldfont);DeleteObject(font);
            if(!ok||w<=limit||limit<=2*pad)break;
            int fit=size*(limit-2*pad)/(w-2*pad);
            size=fit<size?fit:size-1;
            continue;
        }
        BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        b.bmiHeader.biWidth=w;b.bmiHeader.biHeight=-h;
        b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
        void *buf=NULL;HBITMAP bitmap=CreateDIBSection(dc,&b,DIB_RGB_COLORS,&buf,NULL,0);
        if(bitmap&&buf){
            HBITMAP old=SelectObject(dc,bitmap);
            if(old){
                memset(buf,0,(size_t)w*h*4);
                SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,255,255));
                r=(RECT){pad,pad,w-pad,h-pad};
                if(DrawTextW(dc,t,-1,&r,flags|DT_NOCLIP)){
                    GdiFlush();
                    int n=0;
                    GlyphRun *runs=pack_glyph((const uint32_t*)buf,w,h,&n);
                    if(runs){
                        result=&glyph_cache[glyph_cursor++%64];free(result->runs);
                        *result=(GlyphLine){.lang=ui_lang,.width=w,.height=h,.px=px,
                            .limit=limit,.weight=weight,.n=n,.runs=runs};
                        strcpy(result->text,text);
                    }
                }
                SelectObject(dc,old);
            }
        }
        if(bitmap)DeleteObject(bitmap);
        SelectObject(dc,oldfont);DeleteObject(font);break;
    }
    DeleteDC(dc);
    return result;
}
static int draw_system(const vise_draw_api_v1 *d,const char *t,float x,float y,float maxw,float height,unsigned ink,int align){
    int px=(int)(height+.5f);
    int weight=height>=d->viewport_height*(38.f/1080.f)?FW_SEMIBOLD:FW_NORMAL;
    GlyphLine *a=glyph_line(t,px,(int)maxw,weight);
    if(!a)return 0;
    int left=(int)(x-(align*.5f)*a->width+.5f);
    int top=(int)(y+(height-a->height)*.5f+.5f);
    float red=((ink>>16)&255)/255.f,green=((ink>>8)&255)/255.f,blue=(ink&255)/255.f;
    for(int i=0;i<a->n;i++){
        const GlyphRun *r=&a->runs[i];
        d->draw_rect(d->ctx,(float)(left+r->x),(float)(top+r->y),r->w,r->h,
                     red,green,blue,r->alpha/255.f,0);
    }
    return 1;
}
#else
#define draw_system(...) 0
#define drop_glyphs() ((void)0)
#endif
#endif
