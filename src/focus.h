#ifndef VP_FOCUS
#define VP_FOCUS
/* An old VISE row handle can remain focused after moving to a stock entry.
   The host's on_select contract requires 0 to pass an event back to the game.
   Never infer eligibility solely from the last drawable icon. */
static int inside_player(int x,int y,int h,int cx,int cy){
    if(h<640||h>5000||x<0||y<0||x>50000||y>5000)return 0;
    return x*1440>=(cx-43)*h&&x*1440<(cx+599)*h&&
        y*1440>=(cy-43)*h&&y*1440<(cy+43)*h;
}
static int permitted_focus(Session *s,DWORD now){
    LONG when=InterlockedCompareExchange(&s->focus_stamp,0,0);
    if(!when||now-(DWORD)when>100u||s->cover||!s->icon_stamp)return 0;
    if(s->icon_x<40||s->icon_x>131||s->icon_y<880||s->icon_y>932)return 0;
    return InterlockedCompareExchange(&s->focus_stamp,0,0)==when;
}
static int highlight_above(const uint32_t *p,int n,int origin,int h,int cy){
    if(!p||h<640||h>5000)return 0;
    for(int row=1;row<=6;row++){
        int hits=0;
        for(int j=-30;j<=30;j+=12){
            int k=((cy-96*row+j)*h+720)/1440-origin;
            if(k<0||k>=n)continue;
            uint32_t c=p[k];
            if(((c>>16)&255)>92&&((c>>8)&255)>92&&(c&255)>92)hits++;
        }
        if(hits>=4)return 1;
    }
    return 0;
}
#ifdef _WIN32
/* On an actual Accept only, test a one-pixel-wide margin outside our
   overlay. This catches Up followed by Enter between two launcher polls. */
static int live_other(int cx,int cy){
    HWND w=GetForegroundWindow();RECT r;
    if(!GetClientRect(w,&r)||r.bottom<640||r.bottom>5000)return 1;
    int h=r.bottom;
    if(key(VK_LBUTTON)){
        CURSORINFO ci={0};ci.cbSize=sizeof(ci);
        if(GetCursorInfo(&ci)&&(ci.flags&CURSOR_SHOWING)){
            POINT point=ci.ptScreenPos;
            if(!ScreenToClient(w,&point)||!inside_player(point.x,point.y,h,cx,cy))return 1;
        }
    }
    int start=(cy-620)*h/1440,rows=570*h/1440;
    POINT pt={((cx-32)*h+720)/1440,start};
    if(!ClientToScreen(w,&pt))return 1;
    HWND hit=WindowFromPoint(pt);
    if(!hit||(hit!=w&&GetAncestor(hit,GA_ROOT)!=w))return 1;
    HDC src=GetDC(NULL);if(!src)return 0;
    HDC dc=CreateCompatibleDC(src);
    BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    b.bmiHeader.biWidth=1;b.bmiHeader.biHeight=-rows;
    b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
    void *buf=NULL;HBITMAP bmp=CreateDIBSection(src,&b,DIB_RGB_COLORS,&buf,NULL,0);int result=0;
    if(dc&&bmp&&buf){
        HGDIOBJ old=SelectObject(dc,bmp);
        if(old&&BitBlt(dc,0,0,1,rows,src,pt.x,pt.y,SRCCOPY)){
            GdiFlush();result=highlight_above(buf,rows,start,h,cy);
        }
        if(old)SelectObject(dc,old);
    }
    if(bmp)DeleteObject(bmp);
    if(dc)DeleteDC(dc);
    ReleaseDC(NULL,src);
    return result;
}
#endif
#endif
