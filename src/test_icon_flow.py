"""Simulate native focus, capture misses, close and reopen using the real publisher."""
from pathlib import Path
import tempfile,subprocess
code=r'''
#include <stdio.h>
#include <stdint.h>
#include <assert.h>
typedef unsigned DWORD;
typedef int LONG,HWND;
typedef struct {DWORD dwProcessId;} PROCESS_INFORMATION;
#include "session.h"
#include "icon_match.h"
static DWORD t=6000;static int pause_pressed,focused=1;
static int mode=1,calls;
#define GetTickCount() t
#define GetForegroundWindow() 1
#define scoped(w,p) focused
#define pause_key() pause_pressed
#define vp_note(s) ((void)0)
#define InterlockedExchange(ptr,v) __atomic_exchange_n(ptr,v,__ATOMIC_SEQ_CST)
static int inspect(HWND w,DWORD pid,int x,int y,int masking,int opening,IconStyle *out,Session *data){
    calls++;
    if(!mode)return 0;
    *out=(IconStyle){.x=85,.y=906,.cover=mode!=2&&mode!=5,.early=0,.duplicate=mode==3,.selected=mode==2||mode==3,.upper=(mode==2||mode==5)?0:mode==4?2:1};
    return 1;
}
'''
code+='static int icon_poll('+Path('icon_watch.c').read_text().split('int icon_poll(')[1]+r'''
int main(){
    PROCESS_INFORMATION pi={1};Session s={.hud_seen=1,.icon_hint=1};
    assert(icon_poll(&pi,&s)&&calls==1&&s.icon_stamp==t&&s.cover);
    for(int i=1;i<200;i++){
        mode=i%8==0?0:i%6==0?5:1; /* no native stripe for one frame */
        t+=16;icon_poll(&pi,&s);assert(s.cover&&!s.focus_stamp&&s.icon_stamp&&s.icon_x==85&&s.icon_y==906);
    }
    mode=2;t+=20;icon_poll(&pi,&s);assert(!s.cover&&s.focus_stamp==t);
    mode=5;t+=20;icon_poll(&pi,&s);assert(!s.focus_stamp);
    mode=1;t+=20;icon_poll(&pi,&s);assert(s.cover&&!s.focus_stamp);
    mode=0;t+=60;icon_poll(&pi,&s);assert(!s.icon_stamp);
    mode=1;s.icon_hint=1;t+=1;icon_poll(&pi,&s);assert(s.icon_stamp==t&&s.cover);
    mode=3;t+=20;icon_poll(&pi,&s);assert(s.cover&&s.repair);
    mode=1;t+=20;icon_poll(&pi,&s);assert(s.cover&&s.repair);
    mode=2;t+=20;icon_poll(&pi,&s);t+=20;icon_poll(&pi,&s);assert(!s.cover&&!s.repair);
    mode=4;t+=20;icon_poll(&pi,&s);assert(s.upper==2&&!s.focus_stamp);
    mode=1;t+=20;icon_poll(&pi,&s);assert(s.upper==1&&!s.focus_stamp);
    mode=2;t+=20;icon_poll(&pi,&s);assert(!s.upper&&s.focus_stamp);
    s.page_open=1;t+=20;icon_poll(&pi,&s);assert(!s.icon_stamp&&!s.focus_stamp);
    s.page_open=0;s.icon_hint=1;t+=20;mode=1;icon_poll(&pi,&s);assert(s.upper==1);
    puts("PASS: exact lower-row publication and release on a profile page without any corrective input");
    focused=0;t+=1;icon_poll(&pi,&s);assert(!s.icon_stamp);
    puts("PASS: first probe on open and return, 199 frames, focus gaps, no false highlight, close, window focus loss");
}
'''
with tempfile.TemporaryDirectory() as t:
    p=Path(t)/'check.c';p.write_text(code)
    subprocess.run(['gcc','-fsanitize=undefined','-I.',str(p),'-o',t+'/check'],check=True)
    subprocess.run([t+'/check'],check=True)
