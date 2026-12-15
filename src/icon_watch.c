#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <xinput.h>
#include <stdio.h>
#include "session.h"
#include "diagnostics.h"
#include "icon_match.h"
#include "row_mask.h"

static int scoped(HWND w,DWORD pid){
    DWORD owner=0;
    return w&&GetForegroundWindow()==w&&IsWindowVisible(w)&&!IsIconic(w)&&
        GetWindowThreadProcessId(w,&owner)&&owner==pid&&GetAncestor(w,GA_ROOT)==w;
}
/* Probe a small area on the left side of the game client. Use the same
   guarded visible-region fallback as the title picker. Never retain pixels. */
static int inspect(HWND w,DWORD pid,int x,int y,int masking,int opening,IconStyle *style,Session *s){
    RECT r;
    if(!GetClientRect(w,&r)||r.bottom<640||r.bottom>5000||r.right<r.bottom)return 0;
    int h=r.bottom,top=physical(PROBE_Y,h),width=physical(PROBE_RIGHT,h),height=physical(PROBE_BOTTOM,h)-top;
    POINT pt={0,top};if(!ClientToScreen(w,&pt))return 0;
    for(int row=0;row<3;row++)for(int col=0;col<4;col++){
        POINT q={pt.x+8+col*(width-16)/3,pt.y+8+row*(height-16)/2};
        HWND hit=WindowFromPoint(q);
        if(!hit||(hit!=w&&GetAncestor(hit,GA_ROOT)!=w))return 0;
    }
    BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    b.bmiHeader.biWidth=width;b.bmiHeader.biHeight=-height;
    b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;b.bmiHeader.biCompression=BI_RGB;
    HDC dst=CreateCompatibleDC(NULL);
    void *buf=NULL;HBITMAP bmp=CreateDIBSection(NULL,&b,DIB_RGB_COLORS,&buf,NULL,0);
    int matched=0;
    if(dst&&bmp&&buf){
        HGDIOBJ old=SelectObject(dst,bmp);
        for(int pass=0;old&&pass<2&&scoped(w,pid);pass++){
            HWND owner=pass?w:NULL;
            HDC src=GetDC(owner);if(!src)continue;
            int ok=BitBlt(dst,0,0,width,height,src,pass?0:pt.x,pass?top:pt.y,SRCCOPY|(pass?0:CAPTUREBLT));
            GdiFlush();ReleaseDC(owner,src);
            if(!ok||!scoped(w,pid))continue;
            Probe region={buf,width,height,h,top};
            matched=locate_icon(&region,x,y,masking,opening,style);
            if(!matched&&x)matched=locate_icon(&region,0,0,masking,opening,style);
            if(matched){remember_rows(s,&region,style);break;}
        }
        if(old)SelectObject(dst,old);
    }
    if(bmp)DeleteObject(bmp);
    if(dst)DeleteDC(dst);
    return matched;
}
static int pause_key(void){
    if(GetAsyncKeyState(VK_ESCAPE)<0)return 1;
    static DWORD missing[4];
    DWORD now=GetTickCount();XINPUT_STATE s;
    for(DWORD i=0;i<4;i++){
        if(missing[i]&&now-missing[i]<1200u)continue;
        if(XInputGetState(i,&s)!=ERROR_SUCCESS){missing[i]=now;continue;}
        missing[i]=0;
        if(s.Gamepad.wButtons&XINPUT_GAMEPAD_START)return 1;
    }
    return 0;
}
int icon_poll(PROCESS_INFORMATION *pi,Session *s){
    static DWORD pid,probe,fast;
    static DWORD good;
    static int entering;
    static int visible,x,y,logged,was_down,masking,reported;
    DWORD now=GetTickCount();
    if(pid!=pi->dwProcessId){
        entering=0;s->repair=0;s->upper=-1;s->choice=0;s->mask_height=0;pid=pi->dwProcessId;visible=x=y=logged=was_down=masking=reported=0;probe=now;fast=now-5000u;
    }
    if(!s->hud_seen){InterlockedExchange(&s->focus_stamp,0);return 0;}
    HWND w=GetForegroundWindow();
    if(!scoped(w,pid)||s->request||s->page_open){
        entering=0;s->repair=0;
        InterlockedExchange(&s->focus_stamp,0);
        InterlockedExchange(&s->icon_stamp,0);visible=x=y=masking=0;return 0;
    }
    int key=pause_key();
    int triggered=InterlockedExchange(&s->icon_hint,0)||(key&&!was_down);
    if(triggered){fast=now;entering=0;s->repair=0;}
    was_down=key;
    if(!visible&&now-fast>4500u)return 0;
    int burst=now-fast<1300u;
    if(!triggered&&now-probe<(burst?6u:visible?12u:60u))return burst;
    probe=now;
    IconStyle style={0};
    if(!inspect(w,pid,x,y,masking,burst,&style,s)){

        InterlockedExchange(&s->focus_stamp,0);
        if(visible&&now-good<48u&&!triggered)return 1;
        entering=0;
        InterlockedExchange(&s->icon_stamp,0);
        if(visible)fast=now;
        visible=x=y=masking=0;s->repair=0;
        return burst;
    }
    int last_only=!style.cover&&style.selected&&!style.early;
    if(!last_only)InterlockedExchange(&s->focus_stamp,0);
    if(!scoped(w,pid)||s->page_open||s->request){
        InterlockedExchange(&s->icon_stamp,0);InterlockedExchange(&s->focus_stamp,0);
        visible=x=y=masking=entering=0;s->repair=0;return 0;
    }
    /* Avoid a false bottom highlight on the single frame when the native
       selection passes through the space between two upper entries. */
    if(visible&&masking&&!style.cover&&!style.selected&&!entering){
        entering=1;return 1;
    }
    entering=0;good=now;x=style.x;y=style.y;
    /* Publish the last completed row continuously. No empty frame between
       two measurements of the same menu. */

    for(int i=0;i<12;i++)s->rail[i]=(LONG)style.rail[i];
    /* A covered duplicate disappears from the next probe. Keep only the
       correction latched until the native upper selection goes away. */
    s->repair=style.cover&&(style.duplicate||(visible&&s->repair));
    s->upper=style.early?-1:style.upper?style.upper:style.selected?0:-1;
    s->icon_x=x;s->icon_y=y;s->cover=style.cover;
    InterlockedExchange(&s->icon_stamp,(LONG)GetTickCount());
    if(last_only)InterlockedExchange(&s->focus_stamp,(LONG)good);
    if(!logged){
        char msg[100];snprintf(msg,sizeof(msg),"Esc: swap icon located at %d,%d (1440 reference)",style.x,style.y);
        vp_note(msg);logged=1;
    }
    if(!visible&&!(reported&8)){
        reported|=8;
        char msg[100];snprintf(msg,sizeof(msg),"Esc: first icon detection after %lu ms",GetTickCount()-fast);
        vp_note(msg);
    }
    if(s->mask_height&&!(reported&1)){
        reported|=1;vp_note(s->mask_height>0?"Esc: native captions":"Esc: system captions");
    }
    if(style.cover&&!(reported&2)){reported|=2;vp_note("Esc: upper selection");}
    if(masking&&!style.cover&&!(reported&4)){reported|=4;vp_note("Esc: player selected");}
    visible=1;masking=style.cover;
    return burst||style.upper==1||s->choice;
}
