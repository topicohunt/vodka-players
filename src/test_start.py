"""Run production title polling and input handling on a mock clock."""
from pathlib import Path
import tempfile,subprocess
s=Path('title.c').read_text()
c=r'''
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "title_match.h"
typedef int LONG,HWND;typedef unsigned DWORD,WORD;
#include "session.h"
typedef struct {DWORD dwProcessId;int hProcess;} PROCESS_INFORMATION;
enum {VK_SHIFT=1,VK_CONTROL,VK_MENU,VK_LWIN,VK_RWIN,VK_ESCAPE,VK_RETURN,VK_LBUTTON,VK_RBUTTON,
      VK_LSHIFT,MAPVK_VK_TO_VSC,KEYEVENTF_KEYUP,WAIT_TIMEOUT,INPUT_KEYBOARD};
#include "controls.h"
typedef struct {int type;struct {WORD wVk,wScan;int dwFlags;}ki;}INPUT;
static DWORD tm,pressed_at;static int reads,vanish;static int key,pad,focus,matched,press,release,drop;
static PROCESS_INFORMATION pi;
static Session session;
static int down(int k){return k==key;}
static int pad_state(void){return pad;}
static int focused(HWND w,DWORD pid){return focus&&w==100&&pid==pi.dwProcessId;}
static int account_screen(HWND w,DWORD pid){reads++;return focused(w,pid)&&matched&&(!vanish||reads==1);}
#define MapVirtualKeyW(a,b) 42
#define GetForegroundWindow() 100
#define GetTickCount() tm
#define Sleep(x) (tm+=(x))
static int SendInput(int n,INPUT*p,int len){
    assert(n==1&&len==sizeof(*p)&&p->ki.wVk==VK_LSHIFT);
    if(p->ki.dwFlags&KEYEVENTF_KEYUP)release++;
    else {assert(focus&&matched);press++;pressed_at=tm;if(drop)focus=0;}
    return 1;
}
static void note(const char *s){}
'''
c+=s[s.index('static int user_active('):]
c+=r'''
static void run(void){title_poll(&pi,&session,0);tm+=210;}
static void reset(void){
    pi.dwProcessId++;tm=300;focus=matched=1;
    reads=vanish=key=pad=press=release=drop=0;
    memset(&session,0,sizeof(session));
}
int main(void){
    assert(!is_picker(NULL,857));reset();
    run();assert(pressed_at==300&&press==1&&reads==2);
    for(int i=0;i<20;i++)run();
    assert(press==1&&release==1);
    reset();tm=601000;run();assert(!press&&!reads);
    reset();matched=0;for(int i=0;i<8;i++)run();
    assert(!press);key=VK_SHIFT;run();key=0;matched=1;
    for(int i=0;i<7;i++)run();
    assert(press==1&&release==1);
    reset();focus=0;for(int i=0;i<10;i++)run();
    assert(!press&&!release);
    reset();drop=1;for(int i=0;i<6;i++)run();
    assert(press==1&&release==1&&!focus);
    reset();vanish=1;run();assert(!press&&reads==2);
    reset();key=VK_SHIFT;run();key=0;for(int i=0;i<8;i++)run();
    assert(!press);
    reset();matched=0;run();key='F';run();key='Y';run();pad=OK_KEY;run();
    assert(!session.request&&!press);
    reset();pad=OK_KEY;run();pad=0;run();assert(!press);
    reset();session.paused=1;assert(!title_poll(&pi,&session,0));
    puts("PASS: title auto only, one Shift, manual release and cancellation, no extra chooser");
}
'''
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'title.c';p.write_text(c)
    subprocess.run(['gcc','-Wall','-Werror','-fsanitize=undefined','-I.',str(p),'-o',d+'/title'],check=True)
    subprocess.run([d+'/title'],check=True)
