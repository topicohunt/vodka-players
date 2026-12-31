/* Native VISE SDK entry. Uses only public pause / HUD callbacks. */
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <xinput.h>
#include <stdlib.h>
#include <wchar.h>
#define VP_RENDERER
#include "switch_ui.h"
#include "pad.h"
#include "icon_draw.h"
static const vise_host_api_v1 *api;
static vise_handle_t row,hud,tick,button_listener;
static Session *session;
static Menu menu;
static volatile LONG active,last_frame;
static DWORD opened,registration_time,mouse_after;
static int mouse_was_down,raw_blocked;
static DWORD last_action,last_routed;

static int foreground(void){
    DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
    return pid==GetCurrentProcessId();
}
static int key(int k){return (GetAsyncKeyState(k)&0x8000)!=0;}
#include "focus.h"
static unsigned controls(int *pad){
    unsigned v=0;
    if(key(VK_UP))v|=NAV_UP;
    if(key(VK_DOWN))v|=NAV_DOWN;
    if(key(VK_LEFT))v|=NAV_LEFT;
    if(key(VK_RIGHT))v|=NAV_RIGHT;
    if(key(VK_RETURN)||key(VK_SHIFT))v|=OK_KEY;
    if(key(VK_ESCAPE)||key(VK_BACK)||key('R'))v|=RETURN_KEY;
    if(v){*pad=0;return v;}
    v=pad_state();
    if(v)*pad=1;
    return v;
}
static volatile LONG mapped,stamp,accept;
static uint64_t pressed_hash;
/* Standard actions exposed by VISE ui_kit_game, pad 0. Only use the
   native API on the game tick. Never call it in the render callback. */
static void read_actions(DWORD now){
    static const uint32_t actions[6][3]={
        {0x911CB09E,0x0DC15ADD,0x6319DB71},{0x4403F97F,0xB1DA5574,0x05CA7C52},
        {0xAD7FCC5B,0x1AF81D9E,0xA65EBAB4},{0x65F9EC5B,0x82A9B758,0xDEB34313},
        {0x43DBF61F,0x37933367,0xC7B5340A},{0x308588E6,0x22A3B800,0x156F7119}
    };
    if(!api->resolve_native_name||!api->invoke_native)return;
    if(!pressed_hash&&api->resolve_native_name(api->ctx,view("PAD::IS_CONTROL_PRESSED"),&pressed_hash)!=VISE_OK)return;
    unsigned bits=0;
    for(int i=0;i<6;i++)for(int j=0;j<3;j++){
        vise_native_ctx_v1 call={.size=sizeof(call),.arg_count=2,.args={0,actions[i][j]}};
        if(api->invoke_native(api->ctx,pressed_hash,&call)==VISE_OK&&call.return_count&&call.returns[0]){
            bits|=1u<<i;break;
        }
    }
    InterlockedExchange(&mapped,(LONG)bits);
    InterlockedExchange(&stamp,(LONG)now);
}
static int open_page(vise_handle_t entry);
#include "pair.h"
static void close_page(void){
    if(InterlockedCompareExchange(&active,3,2)!=2)return;
    InterlockedExchange(&session->menu_stage,5);
    {
        if(session->choice)unroute();
        else api->return_to_pause_entry(api->ctx,row);
        InterlockedExchange(&session->page_open,0);
        InterlockedExchange(&session->icon_hint,1);
    }
    InterlockedExchange(&active,0);
}
static int open_page(vise_handle_t entry){
    if(InterlockedCompareExchange(&active,1,0)!=0)return 1;
    if(!prepare_menu(&menu,session)||(!session->choice&&api->set_pause_page_active(api->ctx,entry,1)!=VISE_OK)){
        InterlockedExchange(&active,0);return 0;
    }
    InterlockedExchange(&mapped,0);InterlockedExchange(&accept,0);
    controls(&menu.pad);
    opened=GetTickCount();mouse_after=opened;mouse_was_down=1;InterlockedExchange(&last_frame,(LONG)opened);
    last_action=last_routed=opened;raw_blocked=0;
    InterlockedExchange(&session->page_open,1);
    InterlockedExchange(&session->menu_stage,1);
    InterlockedExchange(&session->failed,0);
    InterlockedExchange(&active,2);return 1;
}
static int32_t VISE_CALL choose(void *u,vise_handle_t entry){
    (void)u;
    if(!session||!foreground()||entry.id!=row.id)return 0;
    if(InterlockedCompareExchange(&active,0,0))return 1;
    /* After yielding an Accept on Settings, VISE can route the very
       same event to a stale custom-row handle. Pass that copy through
       even if the display still has the preceding frame's stripe. */
    if(GetTickCount()-(DWORD)released_pair<70u||
       !permitted_focus(session,GetTickCount())||
       live_other(session->icon_x,session->icon_y)||!foreground()||
       !permitted_focus(session,GetTickCount())){
        InterlockedExchange(&session->menu_stage,6);
        return 0;
    }
    InterlockedExchange(&session->focus_stamp,0);
    InterlockedExchange(&session->paused,1);
    return open_page(entry);
}
static int32_t VISE_CALL command(void *u,vise_handle_t entry,const vise_pause_command_v1 *event){
    (void)u;(void)entry;
    LONG state=InterlockedCompareExchange(&active,0,0);
    if(!state&&session)return pair_command(entry,event);
    if(state==2&&event&&event->size>=sizeof(*event)&&event->kind==VISE_PAUSE_CMD_ACCEPT)
        InterlockedExchange(&accept,(LONG)GetTickCount());
    return state!=0;
}
static void VISE_CALL pause_tap(void *u,uint32_t vk,int32_t pressed,uint32_t mods){
    (void)u;
    if(!pressed&&(vk==VK_UP||vk==VK_DOWN||vk=='W'||vk=='S'))
        InterlockedExchange(&latched_dir,0);
    if(session&&pressed&&!mods&&vk==VK_ESCAPE&&foreground())
        InterlockedExchange(&session->icon_hint,1);
}
static void VISE_CALL frame(void *u,const vise_draw_api_v1 *d){
    (void)u;
    if(!d||d->size<sizeof(*d)||
        !d->draw_rect||!d->draw_line||!d->measure_text||!d->draw_text||d->viewport_width<1||d->viewport_height<1)return;
    if(!session->hud_seen)InterlockedExchange(&session->hud_seen,1);
    LONG state=InterlockedCompareExchange(&active,0,0);
    if(state==1){pause_surface(d);return;}
    if(state==0){
        /* Paused games can suspend script ticks. The HUD still receives
           frames. Only take the SDK page token, never invoke game natives
           from the rendering thread. */
        DWORD time=GetTickCount();
        route_tick(time);
        if(row.id&&session->icon_stamp&&foreground())show_swap(d,session,time);
        return;
    }
    if(state!=2)return;
    DWORD now=GetTickCount();
    InterlockedExchange(&last_frame,(LONG)now);
    DWORD confirm=(DWORD)InterlockedExchange(&accept,0);
    if(!foreground()){menu.armed=0;menu.yes=0;mouse_was_down=1;paint_menu(&menu,d);return;}
    if(InterlockedExchange(&session->failed,0))menu.screen=FAILED;
    unsigned keys=controls(&menu.pad);
    unsigned game=now-(DWORD)InterlockedCompareExchange(&stamp,0,0)<120?
        (unsigned)InterlockedCompareExchange(&mapped,0,0):0;
    /* One press can reach us through keyboard/XInput, a mapped action and
       a later VISE Accept. Treat delayed copies as the same interaction.
       A suppressed held button must be released before it can fire again. */
    const unsigned primary=OK_KEY|RETURN_KEY;
    unsigned raw=keys;
    if(!(raw&primary))raw_blocked=0;
    if(raw&primary){
        if(now-last_routed<130)raw_blocked=1;
        if(raw_blocked)keys=0;
        last_action=now;
    }else if(!raw){
        if(confirm&&now-confirm<160)game=OK_KEY;
        if(game&primary){
            if(now-last_action<240 || (game&primary)==primary)game=0;
            else last_routed=now;
            last_action=now;
        }
        keys=game;
    }
    int mouse=key(VK_LBUTTON);
    if(mouse&&!mouse_was_down&&!raw&&now-mouse_after>350){
        POINT pt;RECT r;HWND win=GetForegroundWindow();CURSORINFO ci={0};ci.cbSize=sizeof(ci);
        if(GetCursorInfo(&ci)&&(ci.flags&CURSOR_SHOWING)&&GetCursorPos(&pt)&&ScreenToClient(win,&pt)&&
           GetClientRect(win,&r)&&r.right>0&&r.bottom>0){
            menu.pad=0;
            unsigned picked=click(&menu,pt.x,pt.y,(float)r.right,(float)r.bottom);
            if(picked){keys=picked;last_action=now;}
        }
    }
    mouse_was_down=mouse;
    int previous=menu.screen;
    int next=now-opened<200?0:navigate(&menu,keys);
    if(previous!=menu.screen){
        mouse_after=now;
        InterlockedExchange(&session->menu_stage,menu.screen==QUESTION?2:menu.screen==PICK?3:4);
    }
    if(next<0){close_page();return;}
    if(next>0&&InterlockedCompareExchange(&session->request,next,0)!=0)menu.screen=FAILED;
    paint_menu(&menu,d);
}
static void register_row(void){
    const vise_pause_entry_desc_v1 d={sizeof(d),0,view(TX(change)),choose,command,NULL};
    vise_status_t result=api->register_pause_entry(api->ctx,&d,&row);
    if(result==VISE_OK)api->log(api->ctx,VISE_LOG_INFO,view("VodkaPlayers: pause entry registered"));
    else if(!registration_time)api->log(api->ctx,VISE_LOG_WARN,view("VodkaPlayers: pause entry unavailable, retrying"));
    registration_time=GetTickCount();
}
static void VISE_CALL update(void *u,double dt){
    (void)u;(void)dt;
    DWORD now=GetTickCount();
    if(!row.id&&now-registration_time>2000)register_row();
    if(InterlockedCompareExchange(&active,0,0)==2&&foreground())read_actions(now);
    DWORD age=now-(DWORD)InterlockedCompareExchange(&last_frame,0,0);
    if(InterlockedCompareExchange(&active,0,0)==2&&age>4000&&age<0x80000000u)
        close_page();
}
VISE_PLUGIN_ENTRY(const vise_host_api_v1 *host,vise_plugin_info_v1 *info){
    if(!vise_host_compatible(host))return VISE_ERR_ABI_MISMATCH;
    if(!info||!host->register_pause_entry||!host->register_hud||!host->set_pause_page_active||
       !host->return_to_pause_entry||!host->register_tick)return VISE_ERR_NOT_SUPPORTED;
    *info=(vise_plugin_info_v1){sizeof(*info),VISE_ABI_MAJOR,VISE_ABI_MINOR,view("VodkaPlayers"),view("1.1.0-rc.1"),view("topico")};
    wchar_t value[32]={0};
    DWORD n=GetEnvironmentVariableW(VP_ENV,value,32);
    if(!n||n>=32)return VISE_OK;
    HANDLE h=(HANDLE)(uintptr_t)wcstoull(value,NULL,10);
    session=(Session*)MapViewOfFile(h,FILE_MAP_WRITE,0,0,sizeof(Session));
    if(!session||!prepare_menu(&menu,session)){
        if(session)UnmapViewOfFile(session);
        session=NULL;return VISE_ERR_UNAVAILABLE;
    }
    ui_lang=(unsigned)session->language<VP_LANGS?session->language:1;
    api=host;pressed_hash=0;latched_dir=0;released_pair=GetTickCount()-80;session->choice=AUTO_ROW;
    vise_status_t result=api->register_hud(api->ctx,frame,NULL,&hud);
    if(result==VISE_OK)result=api->register_tick(api->ctx,update,NULL,&tick);
    if(result!=VISE_OK){
        if(hud.id)api->unregister_hud(api->ctx,hud);
        UnmapViewOfFile(session);session=NULL;api=NULL;return result;
    }
    if(api->register_key&&api->unregister_key)
        api->register_key(api->ctx,pause_tap,NULL,&button_listener);
    register_row();
    return VISE_OK;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1 *host){
    if(!api||host!=api)return;
    if(button_listener.id)api->unregister_key(api->ctx,button_listener);
    if(tick.id)api->unregister_tick(api->ctx,tick);
    if(hud.id)api->unregister_hud(api->ctx,hud);
    close_page();
    unroute();
    drop_glyphs();
    if(row.id)api->unregister_pause_entry(api->ctx,row);
    if(session)UnmapViewOfFile(session);
    session=NULL;api=NULL;
}
