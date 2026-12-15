/* Windows foreground title-screen support. No injection or input hooks.
   Only the window of the child process launched by this manager is eligible. */
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <xinput.h>
#include <stdlib.h>
#include <stdio.h>
#include "session.h"
#include "controls.h"
#include "pad.h"
#include "title_match.h"
static int down(int k){return GetAsyncKeyState(k)<0;}
static int focused(HWND w,DWORD pid){
    DWORD owner=0;
    return w&&GetForegroundWindow()==w&&GetWindowThreadProcessId(w,&owner)&&
        owner==pid&&IsWindowVisible(w)&&!IsIconic(w)&&GetAncestor(w,GA_ROOT)==w;
}
#include "diagnostics.h"
#define note vp_note
static DWORD last_report;
static int prev_source=-1;
static int on_game(HWND w,POINT pt){
    HWND hit=WindowFromPoint(pt);
    return hit&&(hit==w||GetAncestor(hit,GA_ROOT)==w);
}
/* Sample only the foreground game's prompt area. Some DX12 surfaces expose
   black via their window DC, so also try that same visible screen rectangle.
   No image buffers are written to the log or retained between checks. */
static int account_screen(HWND w,DWORD pid){
    RECT r;
    if(!focused(w,pid)||!GetClientRect(w,&r)||r.bottom<400||r.bottom>9000||r.right<r.bottom)return 0;
    int width=strip_width(r.bottom),height=strip_height(r.bottom);
    int x=r.right-width,y=r.bottom-height;
    POINT pt={x,y};if(!ClientToScreen(w,&pt))return 0;
    BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    b.bmiHeader.biWidth=width;b.bmiHeader.biHeight=-height;
    b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;b.bmiHeader.biCompression=BI_RGB;
    HDC dst=CreateCompatibleDC(NULL);
    void *buf=NULL;HBITMAP bmp=CreateDIBSection(NULL,&b,DIB_RGB_COLORS,&buf,NULL,0);
    int source=0,lit[2]={-1,-1},high[2]={-1,-1};
    if(dst&&bmp&&buf){
        HGDIOBJ old=SelectObject(dst,bmp);
        for(int pass=0;old&&pass<2&&focused(w,pid);pass++){
            if(pass){
                int visible=1;
                for(int j=0;j<=2;j++)for(int i=0;i<=4;i++){
                    POINT test={pt.x+4+(width-9)*i/4,pt.y+4+(height-9)*j/2};
                    if(!on_game(w,test))visible=0;
                }
                if(!visible)break;
            }
            HWND owner=pass?NULL:w;
            HDC src=GetDC(owner);if(!src)continue;
            int ok=BitBlt(dst,0,0,width,height,src,pass?pt.x:x,pass?pt.y:y,SRCCOPY|(pass?CAPTUREBLT:0));
            GdiFlush();ReleaseDC(owner,src);
            if(!ok||!focused(w,pid))continue;
            const uint32_t *pixels=buf;
            lit[pass]=high[pass]=0;
            for(int j=0;j<width*height;j++){
                int green=(pixels[j]>>8)&255;
                if(green>high[pass])high[pass]=green;
                if(green>=135)lit[pass]++;
            }
            if(is_picker(pixels,r.bottom)){source=pass+1;break;}
        }
        if(old)SelectObject(dst,old);
    }
    if(bmp)DeleteObject(bmp);
    if(dst)DeleteDC(dst);
    DWORD now=GetTickCount();
    if(prev_source!=source||now-last_report>=10000){
        char msg[196];snprintf(msg,sizeof(msg),"prompt %ldx%ld source=%d (0=none 1=window 2=visible) peak=%d/%d bright=%d/%d",r.right,r.bottom,source,high[0],high[1],lit[0],lit[1]);
        note(msg);prev_source=source;last_report=now;
    }
    return source!=0;
}
static int user_active(void){
    return down(VK_SHIFT)||down(VK_CONTROL)||down(VK_MENU)||down(VK_LWIN)||down(VK_RWIN)||
        down(VK_RETURN)||down(VK_ESCAPE)||down(VK_LBUTTON)||down(VK_RBUTTON)||pad_state()!=0;
}
static int continue_once(HWND w,PROCESS_INFORMATION *pi){
    /* Never schedule a press on a timer alone. Recheck the visible prompt,
       ownership and physical input immediately before the short press. */
    if(!account_screen(w,pi->dwProcessId)||user_active()||!focused(w,pi->dwProcessId)){note("last prompt check cancelled");return 0;}
    INPUT input={0};input.type=INPUT_KEYBOARD;input.ki.wVk=VK_LSHIFT;
    input.ki.wScan=(WORD)MapVirtualKeyW(VK_LSHIFT,MAPVK_VK_TO_VSC);
    if(!SendInput(1,&input,sizeof(input))){note("Shift unavailable, continue manually");return 1;}
    for(int i=0;i<18&&focused(w,pi->dwProcessId);i++)Sleep(10);
    input.ki.dwFlags=KEYEVENTF_KEYUP;
    if(!SendInput(1,&input,sizeof(input))){
        Sleep(5);
        if(!SendInput(1,&input,sizeof(input)))note("Shift release failed");
    }
    note("account screen matched, Shift sent once");return 1;
}
int title_poll(PROCESS_INFORMATION *pi,Session *s,DWORD started){
    static DWORD pid,began,probe;
    static int done;
    if(pid!=pi->dwProcessId||began!=started){
        pid=pi->dwProcessId;began=started;probe=started-28;
        done=0;note("automatic title skip");
    }
    DWORD now=GetTickCount();
    if(s->paused||done||now-started>600000u)return 0;
    HWND w=GetForegroundWindow();
    if(!focused(w,pid)||now-probe<28)return 1;
    probe=now;
    int match=account_screen(w,pid);
    if(match&&(down(VK_SHIFT)||down(VK_RETURN)||(pad_state()&OK_KEY))){done=1;return 0;}
    if(match&&!user_active()&&continue_once(w,pi)){done=1;return 0;}
    return 1;
}
