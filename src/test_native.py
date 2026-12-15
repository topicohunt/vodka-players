"""Simulate the documented plugin lifecycle. No game or input driver required."""
from pathlib import Path
import tempfile,subprocess
here=Path(__file__).resolve().parent
s=(here/'pause.c').read_text()
s=s[s.index('#include <stdlib.h>'):]
shim=r'''
#include <stdint.h>
#include <wchar.h>
#include <assert.h>
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef uint16_t WORD;
typedef void *HANDLE,*HWND;
typedef struct {int x,y;} POINT;
typedef struct {int right,bottom;} RECT;
typedef struct {DWORD cbSize,flags;} CURSORINFO;
typedef struct {struct {WORD wButtons;short sThumbLX,sThumbLY;} Gamepad;} XINPUT_STATE;
enum {VK_UP=1,VK_DOWN,VK_LEFT,VK_RIGHT,VK_RETURN,VK_ESCAPE,VK_BACK,VK_LBUTTON,VK_SHIFT,CURSOR_SHOWING,FILE_MAP_WRITE};
enum {XINPUT_GAMEPAD_DPAD_UP=1,XINPUT_GAMEPAD_DPAD_DOWN=2,XINPUT_GAMEPAD_DPAD_LEFT=4,XINPUT_GAMEPAD_DPAD_RIGHT=8,XINPUT_GAMEPAD_A=16,XINPUT_GAMEPAD_B=32,ERROR_SUCCESS=0};
#define GetWindowThreadProcessId(h,pid) (*(pid)=42)
#define GetCurrentProcessId() 42
#define GetForegroundWindow() ((void*)1)
#define GetCursorInfo(c) 0
#define GetCursorPos(p) 0
#define ScreenToClient(w,p) 0
#define GetClientRect(w,p) 0
static DWORD clockms=500;static int held,padbutton;
#define GetTickCount() clockms
#define GetAsyncKeyState(k) ((k)==held?0x8000:0)
static int XInputGetState(int i,XINPUT_STATE *state){*state=(XINPUT_STATE){0};state->Gamepad.wButtons=padbutton;return 0;}
#define InterlockedExchange(a,b) __atomic_exchange_n(a,b,__ATOMIC_SEQ_CST)
static LONG InterlockedCompareExchange(volatile LONG*p,LONG n,LONG e){LONG prev=*p;if(prev==e)*p=n;return prev;}
#define GetEnvironmentVariableW(e,v,n) (wcscpy(v,L"1"),1)
#define UnmapViewOfFile(p) ((void)0)
static void *mapping;
static uint32_t margin[1440];
static int live_other(int cx,int cy);
#define MapViewOfFile(h,a,b,c,s) ((h)?mapping:NULL)
'''
driver=r'''
static int activepage,closed,paints;
static int live_other(int cx,int cy){return highlight_above(margin,1440,0,1440,cy);}
static void focus_player(Session *s){
    s->icon_x=85;s->icon_y=906;s->cover=0;s->icon_stamp=s->focus_stamp=clockms;
}
static uint64_t mapped_action;
static vise_status_t resolve(void *u,vise_str_view_t s,uint64_t *h){
    assert(!strcmp(s.data,"PAD::IS_CONTROL_PRESSED"));*h=88;
    return VISE_OK;
}
static vise_status_t invoke(void *u,uint64_t h,vise_native_ctx_v1 *c){
    assert(c->size==sizeof(*c));c->return_count=1;
    assert(h==88&&c->arg_count==2&&c->args[0]==0);c->returns[0]=c->args[1]==mapped_action;
    return VISE_OK;
}
static vise_pause_entry_desc_v1 descriptor;
static vise_status_t register_entry(void *a,const vise_pause_entry_desc_v1 *d,vise_handle_t*h){
    assert(!strcmp(d->label.data,TX(change)));descriptor=*d;h->id=7;return VISE_OK;
}
static vise_status_t activate(void*a,vise_handle_t h,int32_t state){assert(h.id==7);activepage=state;return VISE_OK;}
static vise_status_t leave(void*a,vise_handle_t h){assert(h.id==7);closed++;activepage=0;return VISE_OK;}
static vise_status_t regtick(void*a,vise_tick_fn f,void*u,vise_handle_t*h){assert(f==update);h->id=1;return VISE_OK;}
static vise_status_t reghud(void*a,vise_hud_fn f,void*u,vise_handle_t*h){assert(f==frame);h->id=2;return VISE_OK;}
static vise_status_t drop(void*a,vise_handle_t h){return VISE_OK;}
static void logger(void*a,vise_log_level_t level,vise_str_view_t msg){}
static int rectangles,segments;
static void rect(void*a,float b,float c,float d,float e,float f,float g,float h,float i,float j){rectangles++;}
static void line(void*a,float b,float c,float d,float e,float f,float g,float h,float i,float j){segments++;}
static void text(void*a,float b,float c,vise_str_view_t msg,float e,float f,float g,float h,float i,int j){paints++;}
static void measure(void*a,vise_str_view_t msg,float e,float*w,float*h){*w=20;*h=16;}
static void paint(int k,int pad){
    clockms+=250;held=k;padbutton=pad;
    vise_draw_api_v1 d={sizeof(d),NULL,1920,1080,rect,NULL,line,text,measure};
    frame(NULL,&d);
}
int main(void){
    Session data={.version=VP_VERSION,.count=2,.owner=2,.list={{1,"Джейсон"},{2,"Люсия"}}};mapping=&data;
    vise_host_api_v1 host={.size=sizeof(host),.abi_major=1,.abi_minor=7,.log=logger,
        .resolve_native_name=resolve,.invoke_native=invoke,.register_hud=reghud,.register_tick=regtick,.register_pause_entry=register_entry,
        .set_pause_page_active=activate,.return_to_pause_entry=leave,.unregister_tick=drop,
        .unregister_hud=drop,.unregister_pause_entry=drop};
    vise_plugin_info_v1 info={0};
    assert(vise_plugin_init(&host,&info)==VISE_OK);
    pause_tap(NULL,VK_ESCAPE,1,0);assert(data.icon_hint==1);data.icon_hint=0;
    pause_tap(NULL,'F',1,0);pause_tap(NULL,'Y',1,0);assert(!active&&!data.request);
    data.icon_stamp=clockms+250;data.icon_x=85;data.icon_y=906;
    paint(0,0);assert(rectangles==150&&segments==6&&paints==1&&!active);
    paint(0,0);assert(rectangles==150&&segments==6);
    data.icon_stamp=clockms+250;data.icon_y=810;
    paint(0,0);assert(rectangles==150&&segments==6);
    data.cover=1;data.upper=4;data.icon_stamp=clockms+250;data.icon_y=906;
    paint(0,0);assert(rectangles==150&&segments==6&&paints==1);
    data.repair=1;data.icon_stamp=clockms+250;
    paint(0,0);assert(rectangles==186&&segments==12&&paints==2);
    data.cover=0;data.upper=0;data.icon_stamp=clockms+250;
    paint(0,0);assert(rectangles==336&&segments==18&&paints==3);
    data.repair=0;
    puts("PASS: focus composed as an entire row on selection, no separate icon background");
    data.icon_stamp=0;paints=0;
    puts("PASS: secondary bar replaced with one caption and arrows, native focus restored");
    puts("PASS: Esc arrows rendered on profile row, stale icon removed, Settings row protected");
    held=0;
    assert(!descriptor.on_select(NULL,row)&&!activepage&&!data.request);
    focus_player(&data);clockms+=101;
    assert(!descriptor.on_select(NULL,row)&&!activepage&&!data.request);
    for(int index=1;index<=6;index++){
        focus_player(&data);data.cover=1;
        assert(!descriptor.on_select(NULL,row)&&!activepage&&!data.request&&!active);
        /* A user went Up and pressed Enter before the launcher observed
           the move. The one-column live check must still reject it. */
        focus_player(&data);
        for(int y=906-96*index-42;y<=906-96*index+42;y++)margin[y]=0xe2e2e2;
        assert(!descriptor.on_select(NULL,row)&&!activepage&&!data.request&&!active);
        assert(data.menu_stage==6);
        assert(!inside_player(235,906-96*index,1440,85,906));
        memset(margin,0,sizeof(margin));
    }
    assert(inside_player(130,907,1440,85,906));
    assert(!inside_player(710,907,1440,85,906));
    puts("PASS: stale VISE selection passed through for all six stock entries, immediate Up + Enter, expired measurement and mouse bounds");
    focus_player(&data);assert(descriptor.on_select(NULL,row)&&activepage&&data.page_open);
    assert(descriptor.on_command(NULL,row,NULL)==1);
    paint(VK_RETURN,0);assert(menu.screen==PICK&&!strcmp(menu.current,"Люсия")&&paints);
    paint(0,0);paint(VK_RETURN,0);assert(menu.screen==QUESTION&&!menu.yes);
    clockms-=232;paint(0,0);
    vise_pause_command_v1 delayed={.size=sizeof(delayed),.kind=VISE_PAUSE_CMD_ACCEPT};
    assert(descriptor.on_command(NULL,row,&delayed));clockms-=222;paint(0,0);
    assert(activepage&&menu.screen==QUESTION&&data.menu_stage==2&&!menu.yes&&!closed&&!data.request);
    mapped_action=0x43DBF61F;update(NULL,0);clockms-=232;paint(0,0);
    assert(activepage&&menu.screen==QUESTION&&!menu.yes&&!closed&&!data.request);
    mapped_action=0;update(NULL,0);
    paint(0,0);paint(VK_RETURN,0);assert(!closed&&!data.request&&activepage&&menu.screen==PICK);
    paint(0,0);paint(VK_ESCAPE,0);assert(closed==1&&!data.request&&!activepage);
    focus_player(&data);assert(descriptor.on_select(NULL,row));paint(0,0);paint(0,XINPUT_GAMEPAD_B);assert(closed==2&&!data.request&&!data.page_open);
    focus_player(&data);assert(descriptor.on_select(NULL,row));paint(0,0);paint(0,XINPUT_GAMEPAD_A);
    paint(0,0);paint(0,XINPUT_GAMEPAD_DPAD_RIGHT);assert(menu.yes&&!data.request);
    paint(0,0);paint(0,XINPUT_GAMEPAD_A);assert(data.request==1&&menu.screen==SENT);
    data.request=0;paint(0,0);paint(0,XINPUT_GAMEPAD_A);assert(!data.request);
    data.failed=1;paint(0,0);assert(menu.screen==FAILED);paint(VK_ESCAPE,0);assert(closed==3);
    focus_player(&data);assert(descriptor.on_select(NULL,row));paint(0,0);
    vise_pause_command_v1 ev={.size=sizeof(ev),.kind=VISE_PAUSE_CMD_ACCEPT};
    assert(descriptor.on_command(NULL,row,&ev));clockms-=220;paint(0,0);
    assert(menu.screen==QUESTION&&!menu.yes);
    paint(0,0);mapped_action=0x65F9EC5B;update(NULL,0);clockms-=220;paint(0,0);
    assert(menu.yes&&!data.request);
    mapped_action=0;update(NULL,0);paint(0,0);
    mapped_action=0x22A3B800;update(NULL,0);clockms-=220;paint(0,0);
    assert(active&&menu.screen==PICK&&!data.request&&closed==3);
    mapped_action=0;update(NULL,0);paint(0,0);paint(VK_ESCAPE,0);
    assert(!active&&!data.request&&closed==4);
    focus_player(&data);assert(descriptor.on_select(NULL,row));paint(0,0);
    mapped_action=0x22A3B800;update(NULL,0);clockms-=220;paint(VK_RETURN,0);
    assert(menu.screen==QUESTION&&!menu.yes&&activepage);
    mapped_action=0;update(NULL,0);clockms-=232;paint(0,0);
    assert(descriptor.on_command(NULL,row,&delayed));clockms-=222;paint(0,0);
    assert(menu.screen==QUESTION&&!menu.yes&&!data.request);
    clockms-=208;paint(VK_DOWN,0);assert(menu.yes&&!data.request);
    clockms-=225;paint(0,0);clockms-=205;paint(VK_RETURN,0);
    assert(data.request==1&&menu.screen==SENT&&data.menu_stage==4);
    data.request=0;paint(VK_RETURN,0);assert(!data.request);
    data.failed=1;paint(0,0);paint(VK_ESCAPE,0);assert(closed==5);
    focus_player(&data);assert(descriptor.on_select(NULL,row));paint(0,0);
    assert(descriptor.on_command(NULL,row,&delayed));clockms-=220;paint(0,0);
    clockms-=235;paint(0,0);clockms-=234;paint(VK_RETURN,0);paint(VK_RETURN,0);
    assert(menu.screen==QUESTION&&!menu.yes&&!data.request);
    paint(0,0);paint(VK_ESCAPE,0);assert(activepage&&menu.screen==PICK);
    paint(0,0);paint(VK_ESCAPE,0);assert(!activepage);
    puts("PASS: duplicate Accept +46ms, stale mapped Back, reversed event order, held key, explicit Yes once, No and Back return to list");
    host.resolve_native_name=NULL;host.invoke_native=NULL;
    focus_player(&data);assert(descriptor.on_select(NULL,row));update(NULL,0);paint(0,0);paint(VK_SHIFT,0);
    assert(menu.screen==QUESTION&&!menu.yes);paint(VK_SHIFT,0);assert(menu.screen==QUESTION&&!data.request);
    paint(0,0);paint('R',0);assert(active&&menu.screen==PICK&&!data.request);paint(0,0);paint('R',0);assert(!active);
    vise_plugin_shutdown(&host);assert(!session);
    for(int i=0;i<VP_LANGS;i++){
        data.language=i;
        assert(vise_plugin_init(&host,&info)==VISE_OK);
        assert(ui_lang==i&&!strcmp(descriptor.label.data,TX(change)));
        vise_plugin_shutdown(&host);
    }
    puts("PASS: shared language reaches all 14 native VISE row registrations");
    puts("PASS: no title shortcuts, pad, routed Accept, mapped right/back, fallback keys");
    puts("PASS: native plugin registration, input capture, current profile, cancel, explicit Yes, single request, failed restart, shutdown");
}
'''
if __name__=='__main__':
    with tempfile.TemporaryDirectory() as d:
        p=Path(d)/'native.c';p.write_text(shim+s+driver)
        subprocess.run(['gcc','-fsanitize=undefined','-I',str(here),str(p),'-o',d+'/native'],check=True)
        subprocess.run([d+'/native'],check=True)
