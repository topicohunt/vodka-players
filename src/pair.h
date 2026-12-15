#ifndef VP_PAIR
#define VP_PAIR
/* Keep the engine parked on the row it actually reached. One routed
   command moves between the two labels BEFORE normal focus traversal.
   Neither a corrective direction nor an Accept is ever synthesized. */
static volatile LONG latched_dir;
static volatile LONG released_pair;
static int pair_fresh(DWORD now){
    DWORD when=(DWORD)InterlockedCompareExchange(&session->icon_stamp,0,0);
    return when&&now-when<110u&&!session->page_open&&!session->request&&
        session->icon_x>=40&&session->icon_x<=131&&session->icon_y>=880&&
        session->icon_y<=932&&session->upper>=0&&session->upper<=1;
}
static unsigned pair_keys(void){
    if(key(VK_ESCAPE)||key(VK_BACK)||key(VK_RETURN)||key(VK_LBUTTON))return 0;
    unsigned dir=0;
    if(key(VK_UP)||key('W'))dir|=NAV_UP;
    if(key(VK_DOWN)||key('S'))dir|=NAV_DOWN;
    if(!dir)dir=pad_state();
    return dir==NAV_UP||dir==NAV_DOWN?dir:0;
}
static void unroute(void){
    if(InterlockedExchange(&session->choice,AUTO_ROW))
        api->set_pause_page_active(api->ctx,row,0);
    InterlockedExchange(&latched_dir,0);
}
static void route_tick(DWORD now){
    if(!session||!row.id)return;
    if(!pair_fresh(now)||!foreground()){
        if(session->choice)unroute();
        return;
    }
    unsigned held=pair_keys();
    if(!held)InterlockedExchange(&latched_dir,0);
    if(session->choice||now-(DWORD)released_pair<70u)return;
    int anchor=session->upper==1?AT_SETTINGS:AT_PROFILE;
    if(anchor==AT_PROFILE&&!permitted_focus(session,now))return;
    if(api->set_pause_page_active(api->ctx,row,1)==VISE_OK){
        InterlockedExchange(&session->choice,anchor);
        InterlockedExchange(&session->menu_stage,7);
        /* Don't interpret the action that brought us here twice. */
        InterlockedExchange(&latched_dir,held==NAV_DOWN?NAV_DOWN:0);
    }
}
static int pair_command(vise_handle_t entry,const vise_pause_command_v1 *event){
    int choice=(int)InterlockedCompareExchange(&session->choice,0,0);
    if(!choice||entry.id!=row.id||!event||event->size<sizeof(*event))return 0;
    DWORD now=GetTickCount();
    if(!foreground()||!pair_fresh(now)){
        unroute();return 0;
    }
    int profile=choice==TO_PROFILE||choice==AT_PROFILE;
    if(event->kind==VISE_PAUSE_CMD_ACCEPT){
        /* Returning zero lets the original game handle Settings and any
           stock action. A newer stock highlight always wins. */
        if(!profile||live_other(session->icon_x,session->icon_y)||!foreground()){
            unroute();released_pair=now;return 0;
        }
        InterlockedExchange(&session->focus_stamp,0);
        InterlockedExchange(&session->paused,1);
        if(open_page(entry))return 1;
        unroute();return 0;
    }
    if(key(VK_ESCAPE)||key(VK_BACK)||key(VK_LBUTTON)){
        unroute();released_pair=now;return 0;
    }
    unsigned dir=pair_keys();
    if(!dir){InterlockedExchange(&latched_dir,0);return 0;}
    if(dir==(unsigned)InterlockedExchange(&latched_dir,(LONG)dir))return 1;
    if(dir==NAV_UP&&!profile){
        /* The second distinct Up belongs to the engine: Photo Studio. */
        unroute();released_pair=now;return 0;
    }
    if(dir==NAV_UP){
        InterlockedExchange(&session->choice,choice==TO_PROFILE?AT_SETTINGS:TO_SETTINGS);
        InterlockedExchange(&session->menu_stage,8);
    }else if(!profile){
        InterlockedExchange(&session->choice,choice==TO_SETTINGS?AT_PROFILE:TO_PROFILE);
        InterlockedExchange(&session->menu_stage,9);
    }
    return 1;
}
#endif
